# riscv-runner

Build with `make`; the only product is `build/sim-runner`. This directory builds
independently of the workspace, platform configuration, AM and DUT implementations.
The public C ABI and insttrace format are under `api/include/`.

Run the executable with `--dut /model.so --image /program.bin`, optionally
`--ref /reference.so`, `--sdb`, `--insttrace`, `--mtrace`, `--log-dir` and trace filters.
`build/sim-runner --help` lists the command-line interface.
The executable dynamically loads the supplied paths; Make does not build or select models.
Workspace orchestration belongs to `abstract-machine/run.mk`.

ABI v15 uses `rv_sim_query_model(rv_sim_model_info_t *)` before model creation.
The query provides ABI version, platform layout ID, XLEN, GPR count and supported roles.
The engine supports RV32 with 16 or 32 GPRs, checks requested roles and DUT/REF agreement,
and uses model information for SDB, retirement validation and insttrace headers.
Older query symbols/libraries are rejected; rebuild all models when updating the API.

The executor compares retirement events, replays skip-difftest events through the REF,
and recognizes ebreak with a0=0 as PASS. Model initialization/execution errors fail;
SIGINT exits at a safe retirement boundary with status 130. Register/memory debug reads
remain optional model capabilities. No platform configuration is compiled into the engine.
