# mini-soc：RTL Core 与 C++ SoC 平台模型

`mini-soc` 将 `RISCV_CORE_HOME` 中的 RV32E/RV32I `riscv_core` Verilate 为处理器模型，
并在 C++ 中实现 CoreBus、存储地址空间、外设、日志和 riscv-runner ABI。最终产物
为 runner 可直接加载的 `build/npc.so`。

平台地址图不在本项目中重复定义，唯一来源是
`../riscv-runner/api/generated/rv_contract.h` 和 `rv_contract.mk`。当前默认契约
包含 SRAM、MROM、Flash、PSRAM、SDRAM 和 UART16550、SPI、GPIO、PS/2、
VGA，与 ysyxSoC 的 runner 平台契约一致。

## 构建

```bash
source ~/.zsh/env.zsh
make -C ../riscv-runner contract
make build
make lint
```

VGA 或 PS/2 契约启用时需要 SDL2 开发包及 `sdl2-config`。正常的 VGA 构建
会创建宿主窗口。波形构建通过 `WAVE=1` 启用，固定生成 FST，文件名由 runner
下发的实例输出前缀派生。

C++ 源码按 `api/core/rtl/bus/memory/device/utils` 分层。组合根 Model 直接管理
AddressSpace、Storage 和 DeviceManager；底层存储和设备不依赖 runner ABI 或
Verilator。

## 运行 AM 程序

```bash
make -C ../riscv-runner run \
  IMAGE=/absolute/path/to/program.bin DUT=npc REF=nemu
```

runner 按 `create → load_image → reset` 建立实例。程序从契约指定的 Flash 复位
向量启动，AbstractMachine 启动代码再把 `.data` 复制到 PSRAM。UART 字符写入
`<output_path_prefix>.log`；DUT 实例同时输出到终端，DiffTest 的 MMIO 指令通过
`skip_difftest` 将已提交行为同步到 NEMU，不会重复设备副作用。

模型销毁前将实时性能快照写入 `<output_path_prefix>-perf.log`，终端只显示 IPC。
`ready lat(cyc)` 是请求接受到响应首次有效的平均服务延迟，按响应样本数计算；
尚未响应的请求和 flush 取消不参与，已采样响应不因后续取消而撤销，无样本显示
`-`。等待 CPU 接收的时间由 `rsp stall(%)` 单独表示。请求和响应阻塞百分比
均以总周期数为分母，局部 stall 以对应分类的退休数为分母且允许重叠。

VGA 使用 640×480 的 `0x00RRGGBB` 线性 framebuffer。软件向 SYNC 寄存器
写入非零值后，待提交画面会按约 60 Hz 刷新到 `mini-soc VGA` 窗口。
关闭窗口时当前退休指令仍正常提交，下一次执行调用向 runner 返回 `ECANCELED`。

宿主键盘事件在同一约 60 Hz 设备节拍中转换为原始 PS/2 Set-2 扫描码，并进入
16 字节 FIFO。DATA 每次读取弹出一个字节，STATUS 保留为零；按键释放包含 `F0`
前缀，方向键等扩展键还包含 `E0` 前缀。物理键盘焦点来自 VGA 窗口；仅启用
PS/2 时不会额外创建输入窗口。

## 设计边界

- mini-soc 是 DUT。RTL 没有架构状态写入端口，因此
  创建 REF 实例返回 `ENOTSUP`，`rv_sim_execute_behavior` 返回 `ENOSYS`。
- 支持 runner 的 RV32E/16-GPR 与 RV32I/32-GPR 契约，默认 RV32E；拒绝 RV64 和不一致的寄存器数量。
- 除 VGA 显示、PS/2 键盘和 SDL 退出事件外，外设仍是确定性最小模型；当前
  不提供真实 SPI 后端、RTC 或设备中断。宿主 CLINT 只实现只读 `mtime`，并在
  每条 DUT 指令退休后递增一次。
- PC/GPR 调试读取来自退休提交维护的影子架构状态；普通存储调试读取不会触发
  MMIO。

更多实现说明位于 `docs/`。

ISA 选择统一消费 runner 的 `CONFIG_RVE`，同时配置 RTL 与宿主代码；改变契约
会使模型和包装重新构建，不能单独通过核心 `RVE` 变量覆盖 SoC 模式。
验证流程见工作台根目录 README 的“构建与端到端验证”。
