# ysyxSoC runner model

This project Verilates the complete `ysyxSoCFull` design and packages it as a
runner ABI v14 DUT.  The RTL top keeps its original name, Verilator generates a
`Vtop` C++ model, and the final shared object is `build/soc.so`.

## Build

The build requires GNU Make, a GNU C++20 compiler, Verilator, SDL2 with its
image and TTF development libraries, the initialized `nvboard` submodule, and
the adjacent `riscv-core`, `riscv-runner`, and `ysyxSoC` trees.

```sh
make -C ../riscv-runner contract
make build
make lint
```

Every build includes the NVBoard frontend and uses `ysyxSoCFull` so its
`externalPins` are available to the generated pin binder.  Only one model can
be created successfully per process.  Reset affects RTL only, so restart the
runner for a complete board reset.  Closing the NVBoard window is reported to
the runner after the current retirement event.  Set `NVBOARD_HOME` at runtime
when the board resources are not at the path used during the build.
`make build WAVE=1` additionally enables per-instance FST waveforms.

The principal outputs are:

- `build/verilated/Vtop.h`
- `build/verilated/libVtop.a`
- `build/soc.so`

## Architecture

The adapter follows one dependency direction:

```text
runner C ABI -> Model -> VerilatorBackend -> RtlProbe
                                      `----> NvboardFrontend
```

- `src/api` contains only the stable runner C ABI.
- `src/model` owns architectural trace semantics, the Flash image, and shadow
  state.
- `src/verilator` owns `Vtop`, DPI binding, clock/reset, waves, and generated
  hierarchy access.
- `src/board` owns the NVBoard lifecycle, pin binding, event filtering, and
  process-wide single-instance guard.

The root Makefile only composes build fragments.  `mk/config.mk` defines common
flags, `mk/verilator.mk` builds RTL, `mk/nvboard.mk` adds the board and SDL
dependencies, and `mk/library.mk` fingerprints, compiles, and links the shared
object.

## Runner usage

Pass the library to the neighboring runner by path:

```sh
make -C ../riscv-runner run \
  IMAGE=/absolute/path/to/program.bin \
  RUNNER_DUT=/absolute/path/to/ysyx-soc/build/soc.so \
  REF=nemu
```

The library exports exactly the nine mandatory functions in `riscv_sim_api.h`.  It is a
DUT-only model: creating a REF returns `ENOTSUP`, behavior replay returns
`ENOSYS`, and `rv_sim_read_memory` returns `ENOSYS` for valid arguments.  The
last limitation means runner SDB memory examination is not supported;
`trace-mem` still observes memory operations carried by retirement traces.  PC
and GPR reads remain available from retirement-maintained shadow state.

After execution has started, `rv_sim_destroy` samples the live RTL performance
counters before releasing Verilator.  It prints only a model-labelled IPC line
to the terminal and writes IPC plus grouped pipeline and memory bottleneck metrics to
`<output_path_prefix>-perf.log`.  These counters and their text format are
model-private and are not part of the runner ABI.
`ready lat(cyc)`, `hit ready(cyc)`, and `miss ready(cyc)` measure request
acceptance to the first valid CoreBus response. Each response contributes once,
even while backpressured; averages divide by the number of response samples.
Requests cancelled before a response and requests still awaiting a response at
the snapshot do not contribute. A sampled response remains counted if later
cancelled, and an empty sample set prints `-`. Cache hit rate includes all
accepted requests classified by lookup, including wrong-path fetches.
Request/response stall percentages divide by total cycles; response stall
separately captures the wait for CPU acceptance. Local stalls divide by the
corresponding retired instruction count and may overlap.
The header's `redirect` count records resolved redirects sent to IF, including
EX branches/jumps and WB traps, MRET, and FENCE.I refetches. Simultaneous EX and
WB redirects count once after arbitration. Branches/jumps that do not emit a
redirect, such as a jump to the sequential PC+4, do not contribute.

Each retirement trace carries an opaque RTL-generated `instid`.  The same value
is visible as `debug_retire_instid` in waveforms, so runner summaries, SDB
stops, and memory/register traces can be matched to the exact WB commit.  The
runner does not require IDs to start at one or remain consecutive.

## Simulation boundary

The CPU, interconnect, SRAM, PSRAM, SDRAM controller, and MMIO devices remain
RTL.  Host C++ is deliberately limited to model lifecycle, retirement traces,
the runner ABI, and the Flash image required by the RTL `flash_read` DPI import.
The MROM DPI import deterministically returns zero.  There is no C++ device
model, storage mirror, or UART log; UART behavior stays entirely inside RTL.

The runner contract is checked at compile time against the fixed ysyxSoC ISA,
address map, permissions, and device register offsets.  Flash DPI data is bound
to the model currently being evaluated, so different instances do not share
images.

The current `sdram.v` behavior model does not implement backing storage and
leaves its data bus high-impedance.  Programs run through this library must not
depend on SDRAM contents until that RTL model is implemented.

`rv_sim_execute_instruction` clocks the SoC until one retirement event, emits
the complete architectural trace, and marks MMIO for skip-difftest.  Access
faults and EBREAK remain architectural traces; runner interprets EBREAK using
its retirement-maintained `a0`.  An NVBoard close request is reported as
`ECANCELED` on the call after the current retirement trace is committed.

## RV32E / RV32I

默认平台为 RV32E，兼容 RV32I。构建同时消费 runner 的 `rv_contract.h` 和
`rv_contract.mk`，由 `CONFIG_RVE` 给 RTL 传入 `RISCV_CORE_RVE`，并校验
`CONFIG_GPR_COUNT` 为 16 或 32。ISA 切换纳入构建指纹；外部 AXI 引脚与 C ABI
保持不变。使用 runner 的 defconfig/menuconfig 切换后，重新构建 SoC 与 AM 镜像。

使用 `make lint build` 检查并构建当前 ISA 的模型。差分运行通过 runner 加载
`soc.so` 和 `nemu.so`，并使用符合上述存储器支持边界的 AM 镜像。
