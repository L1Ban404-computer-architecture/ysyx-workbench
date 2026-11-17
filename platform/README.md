# Platform configuration

This component owns target memory/MMIO layout, access permissions, reset PC and image loading.
It does not select ISA, compiler flags or simulator models.

`make menuconfig PLATFORM=core|soc` edits `configs/<platform>/.config`.
`make core_defconfig` / `make soc_defconfig` explicitly resets that profile;
ordinary generation preserves existing settings. Both profiles coexist.

Consumers set `PLATFORM_OUT` to their build directory and include `consumer.mk`.
GNU Make remakes the included configuration before compiling consumers. `platform.h`
and `platform.mk` are generated directly in that directory, with stable contents/timestamps.
They contain CONFIG_* definitions and a fingerprint of the platform layout.

Manual equivalent: `make generate PLATFORM=core OUT_DIR=/consumer/build/platform`.
Kconfig/fixdep are shared tools under `tools/`; `make fixdep` builds the latter.
`make clean` removes tool artifacts and retains the two user configurations.

NPC does not consume this component. Its fixed hardware definitions must describe the
same layout when used with an AM image or NEMU reference built for that platform.
