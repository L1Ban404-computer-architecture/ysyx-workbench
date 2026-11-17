.DEFAULT_GOAL := build

# =============================================================================
# ysyx-soc 顶层构建入口
#
# 本文件只负责组合构建模块，不在这里定义具体编译规则。include 顺序同时
# 表达变量和规则的依赖方向：
#
#   1. config.mk    校验用户配置并定义公共工具、路径和编译选项；
#   2. verilator.mk 收集 RTL，配置并生成 Vtop；
#   3. nvboard.mk   追加板级源码、绑定代码和 SDL 依赖；
#   4. library.mk   在所有选项确定后计算指纹，编译 C++ 并链接 soc.so。
#
# 用户入口保持为 make build、make lint 和 make clean。最终共享库固定生成到
# build/soc.so，并始终包含 NVBoard 板级前端。
# =============================================================================
include mk/config.mk
include mk/verilator.mk
include mk/nvboard.mk
include mk/library.mk
