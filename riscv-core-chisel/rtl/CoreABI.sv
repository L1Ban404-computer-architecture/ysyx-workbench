// SPDX-License-Identifier: Apache-2.0
// Compatibility declarations for the published CoreBus and core debug ports.
// Functional control types remain in Scala; this file contains no hardware logic.
package riscv_bus_pkg;
  typedef enum logic [1:0] {
    CORE_BUS_SIZE_BYTE, CORE_BUS_SIZE_HALF, CORE_BUS_SIZE_WORD, CORE_BUS_SIZE_DWORD
  } core_bus_size_e;
  localparam int unsigned ICACHE_AXI_ID = 0, MEM_AXI_ID = 1;
  localparam logic [1:0] AXI4_RESP_OKAY = 0, AXI4_BURST_INCR = 1, AXI4_BURST_WRAP = 2;
`ifndef SYNTHESIS
  typedef struct packed {logic req_valid, req_ready, rsp_valid, rsp_ready;} bus_debug_payload_t;
`endif
endpackage

package riscv_core_pkg;
  localparam int unsigned XLen = 32, ILen = 32, RegAddrW = 5;
  typedef logic [31:0] word_t;
  typedef logic [31:0] pc_t;
  typedef logic [31:0] instr_t;
  typedef logic [4:0] reg_addr_t;
  typedef enum logic [1:0] {MEM_SIZE_BYTE, MEM_SIZE_HALF, MEM_SIZE_WORD} mem_size_e;
  typedef struct packed {word_t mstatus, mtvec, mepc, mcause, mtval;} csr_state_payload_t;
endpackage

`ifndef SYNTHESIS
package riscv_debug_pkg;
  import riscv_core_pkg::*;
  localparam int unsigned PerfClassCount = 7;
  typedef enum logic [1:0] {RETIRE_MEM_NONE, RETIRE_MEM_READ, RETIRE_MEM_WRITE} retire_mem_op_e;
  typedef struct packed {pc_t pc; instr_t instr; logic [63:0] instid;} instruction_debug_payload_t;
  typedef struct packed {
    retire_mem_op_e mem_op;
    mem_size_e mem_size;
    word_t mem_addr, mem_data;
  } retire_mem_payload_t;
  typedef struct packed {logic valid; pc_t target_pc;} retire_redirect_payload_t;
  typedef struct packed {
    instruction_debug_payload_t meta;
    logic gpr_we;
    reg_addr_t gpr_waddr;
    word_t gpr_wdata;
    retire_mem_payload_t mem;
    retire_redirect_payload_t redirect;
    csr_state_payload_t csr;
  } retire_debug_payload_t;
  typedef struct packed {
    logic [63:0] instret_count, id_local_stall_cycle_count, ex_local_stall_cycle_count,
                 mem_local_stall_cycle_count, wb_local_stall_cycle_count;
  } class_performance_payload_t;
  typedef struct packed {
    logic [63:0] response_count, latency_cycle_sum,
                 request_stall_cycle_count, response_stall_cycle_count;
  } memory_performance_payload_t;
  typedef struct packed {
    logic [63:0] cycle_count, instret_count, redirect_count, if_local_stall_cycle_count;
    class_performance_payload_t [PerfClassCount-1:0] classes;
    memory_performance_payload_t imem, dmem;
  } performance_debug_payload_t;
endpackage
`endif

interface core_bus_if #(
  parameter int unsigned AddrWidth = 32,
  parameter int unsigned DataWidth = 32
);
  import riscv_bus_pkg::*;
  typedef struct packed {
    logic [AddrWidth-1:0] addr;
    logic write;
    core_bus_size_e size;
    logic [DataWidth-1:0] wdata;
  } req_payload_t;
  typedef struct packed {logic [DataWidth-1:0] rdata; logic error;} rsp_payload_t;
  logic req_valid, req_ready, rsp_valid, rsp_ready;
  req_payload_t req_payload;
  rsp_payload_t rsp_payload;
  wire req_fire = req_valid && req_ready;
  wire rsp_fire = rsp_valid && rsp_ready;
  modport master(output req_valid, req_payload, rsp_ready,
                 input req_ready, rsp_valid, rsp_payload, req_fire, rsp_fire);
  modport slave(input req_valid, req_payload, rsp_ready,
                output req_ready, rsp_valid, rsp_payload, input req_fire, rsp_fire);
  modport req_master(output req_payload, req_valid, input req_ready, req_fire);
  modport req_slave(input req_payload, req_valid, req_fire, output req_ready);
  modport rsp_source(input rsp_ready, rsp_fire, output rsp_payload, rsp_valid);
  modport monitor(input req_valid, req_ready, req_payload, rsp_valid, rsp_ready,
                  rsp_payload, req_fire, rsp_fire);
endinterface
