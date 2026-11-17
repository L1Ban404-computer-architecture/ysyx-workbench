// Copyright (c) 2026
// SPDX-License-Identifier: Apache-2.0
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
  localparam [31:0] RamBase = `CONFIG_MEMORY_RAM_BASE;
  localparam integer RamSize = `CONFIG_MEMORY_RAM_SIZE;
  localparam [31:0] ExitAddress = RamBase + RamSize - 4;
  localparam [31:0] UartBase = `CONFIG_DEVICE_UART16550_BASE;
  // Unwritten memory remains four-state X. Only loaded image words are normalized.
  reg [31:0] ram [0:RamSize/4-1];
  reg [7:0] uart [0:7];
  string image_path;
  integer fd, image_size, loaded, status;
  reg [31:0] raw_word;
  initial begin
    if (!$value$plusargs("image=%s", image_path)) $fatal(1, "missing +image=program.bin");
    fd = $fopen(image_path, "rb");
    if (!fd) $fatal(1, "cannot open image: %s", image_path);
    status = $fseek(fd, 0, 2);
    image_size = $ftell(fd);
    if (status != 0 || image_size <= 0 || image_size > RamSize - 4)
      $fatal(1, "invalid image size: %0d", image_size);
    status = $fseek(fd, 0, 0);
    loaded = $fread(ram, fd);
    $fclose(fd);
    if (status != 0 || loaded != image_size) $fatal(1, "incomplete image read");
    for (integer i = 0; i < (image_size+3)/4; i = i+1) begin
      raw_word = ram[i];
      ram[i] = {raw_word[7:0],raw_word[15:8],raw_word[23:16],raw_word[31:24]};
    end
    for (integer i = 0; i < 8; i = i+1) uart[i] = 0;
    $display("Loaded %s (%0d bytes) at %08x", image_path, loaded, RamBase);
  end

  function automatic [31:0] read_word(input reg [31:0] addr);
    reg [31:0] aligned;
    begin
      aligned = addr & 32'hfffffffc;
      if (aligned >= 32'h30000000 && aligned < 32'h30001000) begin
        // The submitted RTL and its netlist keep the same fixed SoC reset vector.
        case (aligned)
          32'h30000000: read_word = 32'h800002b7; // lui t0, 0x80000
          32'h30000004: read_word = 32'h00028067; // jalr zero, 0(t0)
          default: read_word = 32'h00000013;      // harmless ROM padding
        endcase
      end else if (aligned >= RamBase && aligned-RamBase < RamSize)
        read_word = ram[(aligned-RamBase)>>2];
      else if (aligned >= UartBase && aligned < UartBase+8) begin
        read_word = 0;
        for (integer lane = 0; lane < 4; lane = lane+1) begin
          case (aligned+lane-UartBase)
            0: read_word[8*lane+:8] = uart[3][7] ? uart[0] : 8'h00;
            2: read_word[8*lane+:8] = 8'h01;
            5: read_word[8*lane+:8] = 8'h60;
            default: read_word[8*lane+:8] = uart[aligned+lane-UartBase];
          endcase
        end
      end else begin
        read_word = 'x;
        $fatal(1, "unmapped read at %08x", addr);
      end
    end
  endfunction

  task automatic write_word(input reg [31:0] addr, data, input reg [3:0] strb);
    reg [31:0] byte_addr;
    begin
      if (addr == ExitAddress) begin
        if (strb !== 4'hf || (^data) === 1'bx) $fatal(1, "invalid exit status write");
        if (data !== 0) $fatal(1, "FAIL: exit code=%0d", data);
        $display("PASS: exit code=0");
        $finish;
      end
      for (integer lane = 0; lane < 4; lane = lane+1) begin
        if (strb[lane]) begin
          byte_addr = (addr & 32'hfffffffc)+lane;
          if (byte_addr >= RamBase && byte_addr-RamBase < RamSize)
            ram[(byte_addr-RamBase)>>2][8*lane+:8] = data[8*lane+:8];
          else if (byte_addr >= UartBase && byte_addr < UartBase+8) begin
            if (byte_addr == UartBase && !uart[3][7]) begin
              if ((^data[8*lane+:8]) === 1'bx) $fatal(1, "X/Z in UART output");
              $write("%c", data[8*lane+:8]);
              $fflush();
            end else uart[byte_addr-UartBase] = data[8*lane+:8];
          end else $fatal(1, "unmapped write at %08x", byte_addr);
        end
      end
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
