# 独立核 Verilator 模型

此包装将 `npc/rtl/` 的 `riscv_core` Verilate 为 runner ABI v14 DUT，
在 C++ 中提供存储器、设备、退休调试信号和日志。默认 `PLATFORM=npc`，
程序从 `0x80000000` 的 128 MiB RAM 启动，产物为 `npc/build/npc/standalone/npc.so`。

从工作区根目录执行：

```sh
make -C npc PLATFORM=npc build
make -C npc PLATFORM=npc lint
make -C am-kernels/tests/cpu-tests ARCH=riscv32e-npc ALL=dummy DUT=npc REF=nemu run
```

平台地址和 ISA 由 runner 的 `api/generated/npc/rv_contract.{h,mk}` 提供，
共享构建入口自动请求同步契约。`WAVE=1` 启用 FST，路径由 runner 的实例日志前缀派生。
波形、对象和动态库均保存在 `npc/build/<平台>/standalone/`。

源码按 `api/core/rtl/bus/memory/device/utils` 分层。Model 管理 AddressSpace、Storage
和 DeviceManager；存储、设备不依赖 runner ABI 或 Verilator。UART 输入来自标准输入，
DUT 输出同时写终端与日志；REF 的设备行为通过 skip-difftest 回放，不重复访问宿主输入。

模型只支持 DUT role，创建 REF 返回 `ENOTSUP`，行为回放返回 `ENOSYS`。
PC/GPR 调试值由退休提交维护；普通存储器调试读取不会触发 MMIO。
内置 CLINT 仅提供只读 `mtime`，不合成异步中断。
模型销毁前打印 IPC，并将详细性能快照写入 `<output_path_prefix>-perf.log`。

`PLATFORM=ysyxsoc` 可复用 C++ 地址模型，但完整 SoC 集成验证使用 `npc/sim/soc/`。
接口与实现细节见 `docs/`；平台命令以工作区根 README 为准。
