# 考核分支协作指南

本分支为 `ysyx_25080230 / 李博涵` 的流片考核分支。主仓库管理自有源码，
仅 `rt-thread-am/`、`ysyxSoC/` 为顶层子模块；SoC 的嵌套依赖沿用官方结构。

- 修改前检查根仓库及相关子模块状态，保留用户已有改动。
- 未获用户明确授意，不得手动提交或推送。Makefile 自动触发的 tracer 提交应保留，不得绕过。
- `npc/rtl/` 为核心，`npc/sim/` 为独立核、SoC、Icarus 包装；`nemu/` 为软件模型。
  `riscv-runner/` 维护模型 ABI、执行与调试逻辑，并发布平台契约。
- 模型 C ABI 定义于 `riscv-runner/api/include/riscv_sim_api.h`。差分按退休指令对齐。
- `npc`、`ysyxsoc` 的契约由 runner 生成至 `api/generated/<平台>/`，消费者通过
  `scripts/platform.mk` 请求生产者同步，再读取产物；禁止手工改写生成文件。
- CI 使用固定 AM 架构 `riscv32e-npc` 和 `riscv32e-ysyxsoc`。各平台的构建目录必须隔离。
- `am-kernels/`、`nvboard/` 是官方下载依赖，不能纳入主仓库提交，也不能依赖对它们的本地修改。
- 修改两个子模块后运行 `python3 scripts/export-patches.py`，补丁总量须小于 1 MiB。

默认先用 cpu-tests 的 dummy 冒烟，再运行 RT-Thread：

```sh
export AM_HOME="$PWD/abstract-machine"
make -C am-kernels/tests/cpu-tests ARCH=riscv32e-npc ALL=dummy DUT=npc REF=nemu run
make -C am-kernels/tests/cpu-tests ARCH=riscv32e-ysyxsoc ALL=dummy DUT=soc REF=nemu run
python3 scripts/check-rtt.py --platform ysyxsoc --dut soc --ref nemu
```

核对 CPU 测试汇总的 PASS，不能只依据外层 Make 退出码。RT-Thread 检查完整命令输出和
提示符后，只中断本次 runner，保留外层 Make 完成追踪；130 本身不表示功能失败或通过。
RTL、总线、ABI、契约改动还须 `make -C npc check`，并对两套包装分别运行 lint。
I-cache 逻辑变更追加 `make -C npc formal-icache`，并核对 `npc/cachesim/` 中的规则。
四值与网表仿真必须使用同一份导出核及同一纯 HDL 测试平台。

产物、日志、波形放在对应 `build/` 下。交付说明记录实际命令、结果及未验证路径。
进入 AM 和 SoC 时同时遵守其更具体的 AGENTS.md；工作区的系统验证与追踪规则优先。
