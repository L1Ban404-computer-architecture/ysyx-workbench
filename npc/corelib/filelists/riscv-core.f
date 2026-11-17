# 公共宏从所属子系统目录按 rtl 根路径引用。
+incdir+$RISCV_CORE_HOME/rtl

# 叶子模块由 Verilator 按模块名从目录中解析；新增或删除模块无需维护本文件。
-y $RISCV_CORE_HOME/rtl/common
-y $RISCV_CORE_HOME/rtl/core
-y $RISCV_CORE_HOME/rtl/core/pipeline
-y $RISCV_CORE_HOME/rtl/core/units
-y $RISCV_CORE_HOME/rtl/core/state
-y $RISCV_CORE_HOME/rtl/core/debug
-y $RISCV_CORE_HOME/rtl/icache
-y $RISCV_CORE_HOME/rtl/bus
-y $RISCV_CORE_HOME/rtl/peripheral

# package 和 interface 必须按依赖顺序显式编译；顶层没有上级实例触发目录查找。
$RISCV_CORE_HOME/rtl/bus/riscv_bus_pkg.sv
$RISCV_CORE_HOME/rtl/core/riscv_core_pkg.sv
$RISCV_CORE_HOME/rtl/core/debug/riscv_debug_pkg.sv
$RISCV_CORE_HOME/rtl/bus/riscv_bus_if.sv
$RISCV_CORE_HOME/rtl/core/riscv_core_if.sv
$RISCV_CORE_HOME/rtl/core/debug/riscv_debug_if.sv
$RISCV_CORE_HOME/rtl/icache/icache_pkg.sv
$RISCV_CORE_HOME/rtl/icache/icache_if.sv
$RISCV_CORE_HOME/rtl/icache/icache_replacement_policy.sv
$RISCV_CORE_HOME/rtl/icache/icache_array.sv
$RISCV_CORE_HOME/rtl/icache/icache_rsp.sv
$RISCV_CORE_HOME/rtl/icache/icache_miss.sv
$RISCV_CORE_HOME/rtl/icache/icache_performance_stats.sv
$RISCV_CORE_HOME/rtl/icache/icache.sv
$RISCV_CORE_HOME/rtl/top/riscv_core_sim.sv
