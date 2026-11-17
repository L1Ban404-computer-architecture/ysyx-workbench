`timescale 1ns/1ps
module tb;
  reg clock=0, reset=1;
  always #5 clock=~clock;
  wire i_req_valid, i_req_ready, i_rsp_ready, i_flush;
  wire d_req_valid, d_req_ready, d_rsp_ready, d_write;
  wire [31:0] i_addr, d_addr, d_wdata;
  wire [1:0] d_size;
  reg i_pending=0, d_rsp_valid=0;
  wire i_rsp_valid=i_pending && !i_flush;
  reg [31:0] i_rdata=0, d_rdata=0;
  reg i_error=0, d_error=0;
  wire retire_valid, gpr_we;
  wire [31:0] retire_instr, gpr_wdata;
  wire [4:0] gpr_waddr;
  core_test_top dut(.*);
  localparam [31:0] RamBase=32'h80000000, UartBase=32'h10000000;
  localparam integer RamSize=128*1024*1024;
  reg [31:0] ram[0:RamSize/4-1];
  reg [7:0] uart[0:7];
  reg [31:0] a0='x;
  string image, wave;
  integer fd, size, count, status, cycles=0, max_cycles=1000000;
  reg [31:0] raw;
  initial begin
    if (!$value$plusargs("image=%s",image)) $fatal(1,"missing image");
    fd=$fopen(image,"rb");
    if (!fd) $fatal(1,"cannot open image");
    status=$fseek(fd,0,2);size=$ftell(fd);
    if (status!=0 || size<=0 || size>RamSize) $fatal(1,"invalid image size");
    status=$fseek(fd,0,0);count=$fread(ram,fd);$fclose(fd);
    if (status!=0 || count!=size) $fatal(1,"incomplete image");
    for (integer n=0;n<(size+3)/4;n=n+1) begin
      raw=ram[n];ram[n]={raw[7:0],raw[15:8],raw[23:16],raw[31:24]};
    end
    for (integer n=0;n<8;n=n+1) uart[n]=0;
    if ($value$plusargs("max_cycles=%d",max_cycles)) begin end
    if (max_cycles<=0) $fatal(1,"invalid max_cycles");
    if ($value$plusargs("wave=%s",wave)) begin $dumpfile(wave);$dumpvars(0,tb);end
    repeat (10) @(posedge clock);
    reset<=0;
  end
  function automatic [31:0] read_word(input reg [31:0] address);
    reg [31:0] aligned;
    begin
      aligned=address & 32'hfffffffc;
      if (aligned>=RamBase && aligned-RamBase<RamSize)
        read_word=ram[(aligned-RamBase)>>2];
      else if (aligned>=UartBase && aligned<UartBase+8) begin
        read_word=0;
        for (integer n=0;n<4;n=n+1) begin
          case (aligned+n-UartBase)
            0: read_word[8*n+:8]=uart[3][7] ? uart[0] : 0;
            2: read_word[8*n+:8]=1;
            5: read_word[8*n+:8]=8'h60;
            default: read_word[8*n+:8]=uart[aligned+n-UartBase];
          endcase
        end
      end else $fatal(1,"unmapped read %08x",address);
    end
  endfunction
  task automatic write_data(input reg [31:0] address,data,input reg [1:0] width);
    reg [31:0] at;
    reg [7:0] byte_value;
    begin
      for (integer n=0;n<(1<<width);n=n+1) begin
        at=address+n;byte_value=data[8*(at&3)+:8];
        if (at>=RamBase && at-RamBase<RamSize)
          ram[(at-RamBase)>>2][8*(at&3)+:8]=byte_value;
        else if (at>=UartBase && at<UartBase+8) begin
          if (at==UartBase && !uart[3][7]) begin
            if ((^byte_value)===1'bx) $fatal(1,"unknown UART output");
            $write("%c",byte_value);$fflush();
          end else uart[at-UartBase]=byte_value;
        end else $fatal(1,"unmapped write %08x",at);
      end
    end
  endtask
  assign i_req_ready=!reset && (!i_pending || i_flush);
  assign d_req_ready=!reset && !d_rsp_valid;
  always @(posedge clock) begin
    if (reset) begin i_pending<=0;d_rsp_valid<=0;a0<='x;end
    else begin
      cycles<=cycles+1;
      if (cycles>=max_cycles) $fatal(1,"TIMEOUT");
      if ((^{i_req_valid,d_req_valid,i_rsp_ready,d_rsp_ready,retire_valid})===1'bx)
        $fatal(1,"unknown control signal");
      if (i_flush || (i_rsp_valid && i_rsp_ready)) i_pending<=0;
      if (i_req_valid && i_req_ready) begin
        if ((^i_addr)===1'bx || i_addr[1:0]!=0) $fatal(1,"invalid instruction address");
        i_rdata<=read_word(i_addr);i_pending<=1;
      end
      if (d_rsp_valid && d_rsp_ready) d_rsp_valid<=0;
      if (d_req_valid && d_req_ready) begin
        if ((^{d_addr,d_size,d_write})===1'bx || d_size>2 || (d_addr&((1<<d_size)-1))!=0)
          $fatal(1,"invalid data request");
        if (d_write) begin write_data(d_addr,d_wdata,d_size);d_rdata<=0;end
        else d_rdata<=read_word(d_addr);
        d_rsp_valid<=1;
      end
      if (retire_valid) begin
        if (gpr_we && gpr_waddr==10) a0<=gpr_wdata;
        if (retire_instr===32'h00100073) begin
          if (a0!==0) $fatal(1,"FAIL: a0=%08x",a0);
          $display("PASS: retired ebreak, a0=0");$finish;
        end
      end
    end
  end
endmodule
