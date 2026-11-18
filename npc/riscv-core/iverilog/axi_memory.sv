`timescale 1ns / 1ps

// 单笔读、单笔写在途。读支持 INCR / WRAP burst，写地址与写数据分别握手。
module axi_memory (
  input wire clock, reset,
  output wire awready,
  input wire awvalid,
  input wire [31:0] awaddr,
  input wire [3:0] awid,
  input wire [7:0] awlen,
  input wire [2:0] awsize,
  input wire [1:0] awburst,
  output wire wready,
  input wire wvalid,
  input wire [31:0] wdata,
  input wire [3:0] wstrb,
  input wire wlast, bready,
  output reg bvalid,
  output wire [1:0] bresp,
  output reg [3:0] bid,
  output wire arready,
  input wire arvalid,
  input wire [31:0] araddr,
  input wire [3:0] arid,
  input wire [7:0] arlen,
  input wire [2:0] arsize,
  input wire [1:0] arburst,
  input wire rready,
  output reg rvalid,
  output wire [1:0] rresp,
  output reg [31:0] rdata,
  output reg rlast,
  output reg [3:0] rid
);
  // 固定 NPC 布局，与 corelib 一致；不依赖 platform 或 runner。
  localparam [31:0] RamBase = 32'h80000000;
  localparam integer RamSize = 128 * 1024 * 1024;
  localparam [31:0] UartBase = 32'h10000000;
  localparam [31:0] BootBase = 32'h30000000;
  localparam integer GprCount = `RISCV_CORE_RVE ? 16 : 32;

  // 镜像之外的 RAM 保留 X；不强制初始化 DUT 内部状态。
  reg [31:0] ram [0:RamSize / 4 - 1];
  reg [7:0] uart [0:7];

  string image_path;
  integer fd, image_size, loaded, status;
  initial begin
    if (!$value$plusargs("image=%s", image_path)) $fatal(1, "missing +image=program.bin");
    fd = $fopen(image_path, "rb");
    if (!fd) $fatal(1, "cannot open image: %s", image_path);
    status = $fseek(fd, 0, 2);
    image_size = $ftell(fd);
    if (status != 0 || image_size <= 0 || image_size > RamSize)
      $fatal(1, "invalid image size: %0d", image_size);
    status = $fseek(fd, 0, 0);
    loaded = $fread(ram, fd);
    $fclose(fd);
    if (status != 0 || loaded != image_size) $fatal(1, "incomplete image read");
    // $fread 按高字节在前填入 packed word，转换为 RISC-V 小端序。
    for (integer i = 0; i < (image_size + 3) / 4; i = i + 1)
      ram[i] = {ram[i][7:0], ram[i][15:8], ram[i][23:16], ram[i][31:24]};
    $display("Loaded %s (%0d bytes) at %08x", image_path, loaded, RamBase);
    for (integer i = 0; i < 8; i = i + 1) uart[i] = 0;
  end

  function automatic [31:0] read_word(input reg [31:0] addr);
    reg [31:0] aligned;
    begin
      aligned = addr & 32'hfffffffc;
      if (aligned >= RamBase && aligned - RamBase < RamSize)
        read_word = ram[(aligned - RamBase) >> 2];
      else if (aligned >= BootBase && aligned - BootBase < 4096) begin
        // 提交顶层从 Flash 地址复位；两条 ROM 指令跳转到 NPC RAM。
        // 其余位置填 NOP，允许 I-cache 读取完整缓存行。
        case (aligned - BootBase)
          0: read_word = 32'h800002b7; // lui t0, 0x80000
          4: read_word = 32'h00028067; // jalr zero, 0(t0)
          default: read_word = 32'h00000013;
        endcase
      end else if (aligned >= UartBase && aligned < UartBase + 8) begin
        read_word = 0;
        for (integer lane = 0; lane < 4; lane = lane + 1) begin
          case (aligned + lane - UartBase)
            0: read_word[8*lane +: 8] = uart[3][7] ? uart[0] : 8'h00;
            2: read_word[8*lane +: 8] = 8'h01; // 无中断
            5: read_word[8*lane +: 8] = 8'h60; // THRE | TEMT，无输入字符
            default: read_word[8*lane +: 8] = uart[aligned + lane - UartBase];
          endcase
        end
      end else begin
        read_word = 'x;
        $fatal(1, "unmapped read at %08x", addr);
      end
    end
  endfunction

  // 当前 AM trap.S 依次保存 x1、x3..xN、mcause、mstatus、mepc。
  // 观察完整的保存序列后确认 EBREAK，避免把预取或普通数据写当作退出。
  reg [31:0] frame_base, saved_a0, saved_cause;
  integer frame_slot = 0;
  task automatic observe_trap(input reg [31:0] addr, data, input reg [3:0] strb);
    begin
      if (strb != 4'hf || addr != frame_base + 4*frame_slot || frame_slot == 0) begin
        frame_base = addr - 4;
        frame_slot = (strb == 4'hf) ? 3 : 0;
      end else begin
        if (frame_slot == 10) saved_a0 = data;
        if (frame_slot == GprCount) saved_cause = data;
        if (frame_slot == GprCount + 2) begin
          if (saved_cause === 32'd3) begin
            if ((^data) === 1'bx) $fatal(1, "X/Z in EBREAK mepc");
            if (read_word(data) !== 32'h00100073) $fatal(1, "invalid EBREAK at %08x", data);
            if (saved_a0 !== 32'b0) $fatal(1, "FAIL: a0=%08x, pc=%08x", saved_a0, data);
            $display("PASS: a0=0, pc=%08x", data);
            $finish;
          end
          frame_slot = 0;
        end else frame_slot = frame_slot + 1;
      end
    end
  endtask

  task automatic write_word(input reg [31:0] addr, data, input reg [3:0] strb);
    reg [31:0] byte_addr;
    begin
      for (integer lane = 0; lane < 4; lane = lane + 1) begin
        if (strb[lane]) begin
          byte_addr = (addr & 32'hfffffffc) + lane;
          if (byte_addr >= RamBase && byte_addr - RamBase < RamSize)
            ram[(byte_addr - RamBase) >> 2][8*lane +: 8] = data[8*lane +: 8];
          else if (byte_addr >= UartBase && byte_addr < UartBase + 8) begin
            if (byte_addr == UartBase && !uart[3][7]) begin
              if ((^data[8*lane +: 8]) === 1'bx) $fatal(1, "X/Z in UART output");
              $write("%c", data[8*lane +: 8]);
              $fflush();
            end else uart[byte_addr - UartBase] = data[8*lane +: 8];
          end else
            $fatal(1, "unmapped or read-only write at %08x", byte_addr);
        end
      end
      observe_trap(addr, data, strb);
    end
  endtask

  reg [31:0] read_addr, read_wrap_mask, write_addr;
  reg [7:0] read_left;
  reg [2:0] read_size;
  reg write_pending;
  wire [31:0] next_read_addr = (read_addr & ~read_wrap_mask) |
      ((read_addr + (1 << read_size)) & read_wrap_mask);
  assign arready = !reset && !rvalid;
  assign awready = !reset && !write_pending && !bvalid;
  assign wready = !reset && write_pending && !bvalid;
  assign rresp = 2'b00;
  assign bresp = 2'b00;

  always @(posedge clock) begin
    if (reset) begin
      rvalid <= 0;
      rlast <= 0;
      rdata <= 0;
      rid <= 0;
      bvalid <= 0;
      bid <= 0;
      write_pending <= 0;
      frame_slot = 0;
    end else begin
      if (arvalid && arready) begin
        if ((^{araddr, arid, arlen, arsize, arburst}) === 1'bx ||
            arsize > 2 || (arburst != 2'b01 && arburst != 2'b10) ||
            (arburst == 2'b10 && arlen != 1 && arlen != 3 && arlen != 7 && arlen != 15) ||
            (araddr & ((1 << arsize) - 1)) != 0)
          $fatal(1, "invalid AXI read: addr=%08x id=%h len=%h size=%h burst=%h",
                 araddr, arid, arlen, arsize, arburst);
        read_addr <= araddr;
        read_wrap_mask <= (arburst == 2'b10) ? ((arlen + 1) << arsize) - 1 : 32'hffffffff;
        read_left <= arlen;
        read_size <= arsize;
        rdata <= read_word(araddr);
        rid <= arid;
        rlast <= (arlen == 0);
        rvalid <= 1;
      end else if (rvalid && rready) begin
        if (rlast) begin
          rvalid <= 0;
          rlast <= 0;
        end else begin
          read_addr <= next_read_addr;
          read_left <= read_left - 1;
          rdata <= read_word(next_read_addr);
          rlast <= (read_left == 1);
        end
      end

      if (awvalid && awready) begin
        if ((^{awaddr, awid, awlen, awsize, awburst}) === 1'bx ||
            awlen != 0 || awsize > 2 || awburst != 2'b01 ||
            (awaddr & ((1 << awsize) - 1)) != 0)
          $fatal(1, "invalid AXI write request at %08x", awaddr);
        write_addr <= awaddr;
        bid <= awid;
        write_pending <= 1;
      end
      if (wvalid && wready) begin
        if ((^wstrb) === 1'bx || wlast !== 1'b1) $fatal(1, "invalid AXI write beat");
        write_word(write_addr, wdata, wstrb);
        write_pending <= 0;
        bvalid <= 1;
      end else if (bvalid && bready) bvalid <= 0;
    end
  end
endmodule
