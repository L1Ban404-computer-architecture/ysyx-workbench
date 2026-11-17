# 架构收敛分支协作指南

本分支使用 `ISA=riscv32e|riscv32`、`PLATFORM=core|soc`，默认 riscv32e/core。
本轮优先收敛职责，CI 适配与复杂全量测试留到后续。

- 修改前检查根仓库和相关子模块状态，保留已有改动。
- 未获明确授意不得手动提交或推送；Make 自动触发的 tracer 提交必须保留。
- platform 是平台配置唯一来源，仅描述内存/MMIO、权限、复位和镜像布局。
  core/soc 各有一份配置，消费者通过 platform/consumer.mk 在自己的 build 生成 C/Make 文件。
- AM 只构建镜像；abstract-machine/run.mk 是运行总入口，负责组件构建与运行追踪。
- riscv-runner 只生成独立引擎和公共 API，不引用其他目录或编译期平台配置。
  模型 ABI v15，运行时查询 ISA、平台 ID 和支持角色；差分按退休边界比较。
- npc/riscv-core 管 RTL 和独立工具，corelib/soclib 管两套 DUT 库；NPC 不依赖 platform。
  corelib 只有 RAM/UART；soclib 固定实际 SoC 布局，只有 runner API 是软件接口依赖。
- nemu 使用 platform 的当前配置，不另行维护 Kconfig。
- rt-thread-am、ysyxSoC 为顶层子模块；修改后运行 python3 scripts/export-patches.py，补丁总量小于 1 MiB。
- am-kernels、nvboard 保持官方下载依赖，不提交、不依赖本地源码修改。

本轮验证采用小程序构建、dummy 短程冒烟、必要的 RTL check/lint 和单个 Iverilog 测试。
不跑 RT-Thread 全流程、指令全集、STA/网表回归或大规模形式验证。
后续确需修改 I-cache 逻辑时，再追加 formal-icache 并核对离线分析规则。

产物及日志放在所属 build/。交付说明记录实际结果，不能沿用上一轮 CI 通过结论。
进入 AM、SoC 仍遵循更具体的 AGENTS.md，用户指定的本轮验证范围优先。
