`ifndef SYNTHESIS
module performance_stats
  import riscv_debug_pkg::*;
(

  input logic clk_i,
  input logic rst_ni,

  core_debug_if.consumer debug,
  input pipeline_perf_classes_t classes_i,

  output performance_debug_payload_t performance_o
);

  logic if_id_stall;
  logic id_ex_stall;
  logic ex_mem_stall;
  logic mem_wb_stall;

  logic if_local_stall;
  logic id_local_stall;
  logic ex_local_stall;
  logic mem_local_stall;
  logic wb_local_stall;
  logic retire_fire;
  logic redirect;

  struct packed {
    logic [63:0] cycle_count;
    logic [63:0] instret_count;
    logic [63:0] redirect_count;
    logic [63:0] if_local_stall_cycle_count;
    class_performance_payload_t [PerfClassCount-1:0] classes;
  } stats_q;
  memory_performance_payload_t imem_stats, dmem_stats;

  memory_performance_stats u_imem_stats (
    .clk_i, .rst_ni,
    .flush_i(debug.fetch.imem_flush),
    .cycle_i(stats_q.cycle_count),
    .bus_i(debug.fetch.bus),
    .stats_o(imem_stats)
);
  memory_performance_stats u_dmem_stats (
    .clk_i, .rst_ni,
    .flush_i(1'b0),
    .cycle_i(stats_q.cycle_count),
    .bus_i(debug.memory.bus),
    .stats_o(dmem_stats)
);

  assign redirect = debug.execute.redirect || debug.writeback.redirect.valid;

  assign retire_fire = debug.writeback.valid && debug.writeback.ready;

  assign if_id_stall = debug.decode.valid && !debug.decode.ready && !redirect;
  assign id_ex_stall = debug.execute.valid && !debug.execute.ready && !debug.writeback.redirect.valid;
  assign ex_mem_stall = debug.memory.valid && !debug.memory.ready && !debug.writeback.redirect.valid;
  assign mem_wb_stall = debug.writeback.valid && !debug.writeback.ready &&
      !debug.writeback.redirect.valid;

  assign if_local_stall = debug.decode.ready && !debug.decode.valid && !redirect;

  assign id_local_stall = if_id_stall && !id_ex_stall;
  assign ex_local_stall = id_ex_stall && !ex_mem_stall;
  assign mem_local_stall = ex_mem_stall && !mem_wb_stall;
  assign wb_local_stall = mem_wb_stall;

  assign performance_o = '{
    cycle_count: stats_q.cycle_count,
    instret_count: stats_q.instret_count,
    redirect_count: stats_q.redirect_count,
    if_local_stall_cycle_count: stats_q.if_local_stall_cycle_count,
    classes: stats_q.classes,
    imem: imem_stats,
    dmem: dmem_stats
  };

  always_ff @(posedge clk_i) begin
    if (!rst_ni) begin
      stats_q <= '0;
    end else begin
      stats_q.cycle_count <= stats_q.cycle_count + 64'd1;

      if (retire_fire) begin
        stats_q.instret_count <= stats_q.instret_count + 64'd1;
        stats_q.classes[classes_i.wb_class].instret_count <=
            stats_q.classes[classes_i.wb_class].instret_count + 64'd1;
      end

      if (redirect)
        stats_q.redirect_count <= stats_q.redirect_count + 64'd1;

      if (if_local_stall)
        stats_q.if_local_stall_cycle_count <=
            stats_q.if_local_stall_cycle_count + 64'd1;
      if (id_local_stall)
        stats_q.classes[classes_i.id_class].id_local_stall_cycle_count <=
            stats_q.classes[classes_i.id_class].id_local_stall_cycle_count + 64'd1;
      if (ex_local_stall)
        stats_q.classes[classes_i.ex_class].ex_local_stall_cycle_count <=
            stats_q.classes[classes_i.ex_class].ex_local_stall_cycle_count + 64'd1;
      if (mem_local_stall)
        stats_q.classes[classes_i.mem_class].mem_local_stall_cycle_count <=
            stats_q.classes[classes_i.mem_class].mem_local_stall_cycle_count + 64'd1;
      if (wb_local_stall)
        stats_q.classes[classes_i.wb_class].wb_local_stall_cycle_count <=
            stats_q.classes[classes_i.wb_class].wb_local_stall_cycle_count + 64'd1;
    end
  end

endmodule
`endif
