#!/usr/bin/env python3
"""Configure, validate, and generate the riscv-runner platform contract."""

import argparse
import filecmp
import json
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path


OUTPUT_NAMES = (
    "rv_contract.h",
    "rv_contract.mk",
    "rv_contract_pkg.sv",
)
STALE_OUTPUT_NAMES = (
    "rv_contract.conf",
    "rv_contract_autoconf.h",
    "rv_contract_id.h",
    "rv_contract.svh",
    "rv_platform.svh",
)
MEMORY_PERMISSIONS = ("READABLE", "WRITABLE", "EXECUTABLE")
SET_RE = re.compile(r"^CONFIG_([A-Za-z0-9_]+)=(.*)$")
UNSET_RE = re.compile(r"^# CONFIG_([A-Za-z0-9_]+) is not set$")
DECIMAL_RE = re.compile(r"^-?[0-9]+$")
HEX_RE = re.compile(r"^0[xX][0-9a-fA-F]+$")


# Complete .config parsing -------------------------------------------------


def value_kind(value):
    if value in ("y", "n"):
        return "bool"
    if HEX_RE.fullmatch(value):
        return "hex"
    if DECIMAL_RE.fullmatch(value):
        return "int"
    if len(value) >= 2 and value.startswith('"') and value.endswith('"'):
        return "string"
    raise ValueError(f"unsupported Kconfig value: {value}")


def parse_config(path):
    values = []
    seen = set()
    for raw_line in Path(path).read_text(encoding="utf-8").splitlines():
        line = raw_line.strip()
        match = SET_RE.fullmatch(line)
        if match:
            name, value = match.groups()
        else:
            match = UNSET_RE.fullmatch(line)
            if not match:
                continue
            name, value = match.group(1), "n"
        if name in seen:
            raise ValueError(f"duplicate CONFIG_{name}")
        value_kind(value)
        seen.add(name)
        values.append((name, value))
    if not values:
        raise ValueError("configuration contains no CONFIG_ symbols")
    return values


def required(values, key):
    if key not in values:
        raise ValueError(f"missing CONFIG_{key}")
    return values[key]


def boolean(values, key):
    value = required(values, key)
    if value not in ("y", "n"):
        raise ValueError(f"CONFIG_{key} is not boolean: {value}")
    return value == "y"


def integer(values, key):
    value = required(values, key)
    if value_kind(value) not in ("hex", "int"):
        raise ValueError(f"CONFIG_{key} is not an integer: {value}")
    return int(value, 0)


def contains(base, size, address, length=1):
    return address >= base and length <= size and address - base <= size - length


def overlaps(first_base, first_size, second_base, second_size):
    return (
        first_base < second_base + second_size
        and second_base < first_base + first_size
    )


def component_names(values, prefix):
    return sorted(
        name[len(prefix):] for name in values if name.startswith(prefix)
    )


def reject_orphan_properties(values, component_type, components):
    property_prefix = f"{component_type}_"
    valid_prefixes = tuple(f"{property_prefix}{name}_" for name in components)
    for key in values:
        if key.startswith(property_prefix) and not key.startswith(valid_prefixes):
            raise ValueError(
                f"CONFIG_{key} has no matching CONFIG_HAS_{component_type}_*"
            )


# Platform validation ------------------------------------------------------


def validate_contract(config_values):
    values = dict(config_values)
    address_limit = 1 << 32
    ranges = []
    memory_ranges = []

    if "RV64" in values:
        raise ValueError("CONFIG_RV64 is unsupported; the runner ABI is RV32")
    rve = boolean(values, "RVE")
    expected_isa = '"riscv32e"' if rve else '"riscv32"'
    if required(values, "ISA") != expected_isa:
        raise ValueError(f"CONFIG_ISA must be {expected_isa}")
    if integer(values, "XLEN") != 32:
        raise ValueError("CONFIG_XLEN must be 32")
    expected_gprs = 16 if rve else 32
    if integer(values, "GPR_COUNT") != expected_gprs:
        raise ValueError(f"CONFIG_GPR_COUNT must be {expected_gprs}")

    memories = component_names(values, "HAS_MEMORY_")
    devices = component_names(values, "HAS_DEVICE_")
    reject_orphan_properties(values, "MEMORY", memories)
    reject_orphan_properties(values, "DEVICE", devices)

    for memory in memories:
        enabled = boolean(values, f"HAS_MEMORY_{memory}")
        if not enabled:
            continue
        prefix = f"MEMORY_{memory}_"
        base = integer(values, prefix + "BASE")
        size = integer(values, prefix + "SIZE")
        permissions = {
            permission: boolean(values, prefix + permission)
            for permission in MEMORY_PERMISSIONS
        }
        if not enabled:
            continue
        if (
            size <= 0
            or base < 0
            or base >= address_limit
            or size > address_limit - base
        ):
            raise ValueError(f"invalid {memory} memory window")
        ranges.append((base, base + size, f"memory {memory}"))
        memory_ranges.append((base, size, permissions))

    for device in devices:
        enabled = boolean(values, f"HAS_DEVICE_{device}")
        prefix = f"DEVICE_{device}_"
        base = integer(values, prefix + "BASE")
        size = integer(values, prefix + "SIZE")
        offsets = sorted(
            key for key in values
            if key.startswith(prefix) and key.endswith("_OFFSET")
        )
        parsed_offsets = [(key, integer(values, key)) for key in offsets]
        if not enabled:
            continue
        if (
            size <= 0
            or base < 0
            or base >= address_limit
            or size > address_limit - base
        ):
            raise ValueError(f"invalid {device} device window")
        ranges.append((base, base + size, f"device {device}"))
        for key, offset in parsed_offsets:
            if offset < 0 or offset >= size:
                raise ValueError(f"CONFIG_{key} is outside the {device} window")

    if boolean(values, "HAS_DEVICE_CLINT"):
        base = integer(values, "DEVICE_CLINT_BASE")
        size = integer(values, "DEVICE_CLINT_SIZE")
        mtime = integer(values, "DEVICE_CLINT_MTIME_OFFSET")
        frequency = integer(values, "DEVICE_CLINT_MTIME_FREQ_HZ")
        if not contains(0, size, mtime, 8):
            raise ValueError("CLINT mtime does not fit in the CLINT window")
        if (base + mtime) % 4 != 0:
            raise ValueError("CLINT mtime address must be 4-byte aligned")
        if frequency <= 0:
            raise ValueError("CLINT mtime frequency must be positive")

    if boolean(values, "HAS_DEVICE_VGA"):
        base = integer(values, "DEVICE_VGA_BASE")
        size = integer(values, "DEVICE_VGA_SIZE")
        framebuffer = integer(values, "DEVICE_VGA_FRAMEBUFFER_OFFSET")
        control = integer(values, "DEVICE_VGA_CONTROL_OFFSET")
        sync = integer(values, "DEVICE_VGA_SYNC_OFFSET")
        framebuffer_size = 640 * 480 * 4
        if not contains(0, size, framebuffer, framebuffer_size):
            raise ValueError("VGA framebuffer does not fit in the VGA window")
        if (base + framebuffer) % 4 != 0:
            raise ValueError("VGA framebuffer address must be 4-byte aligned")
        if not contains(0, size, control, 4) or not contains(0, size, sync, 4):
            raise ValueError("VGA control registers do not fit in the VGA window")
        if (base + control) % 4 != 0 or (base + sync) % 4 != 0:
            raise ValueError("VGA control registers must be 4-byte aligned")
        if sync != control + 4:
            raise ValueError("VGA sync register must immediately follow the control register")
        if overlaps(framebuffer, framebuffer_size, control, 8):
            raise ValueError("VGA control registers overlap the visible framebuffer")

    ranges.sort()
    for (_, end, name), (next_base, _, next_name) in zip(ranges, ranges[1:]):
        if end > next_base:
            raise ValueError(f"{name} overlaps {next_name} in the address map")

    reset_vector = integer(values, "RESET_VECTOR")
    if not any(
        permissions["EXECUTABLE"] and contains(base, size, reset_vector)
        for base, size, permissions in memory_ranges
    ):
        raise ValueError("reset vector is outside enabled executable memory")

    image_base = integer(values, "IMAGE_LOAD_BASE")
    image_size = integer(values, "IMAGE_MAX_SIZE")
    if (
        image_size <= 0
        or image_base < 0
        or image_base >= address_limit
        or image_size > address_limit - image_base
    ):
        raise ValueError("invalid raw image range")
    if not any(
        contains(base, size, image_base, image_size)
        for base, size, _ in memory_ranges
    ):
        raise ValueError("raw image range is outside enabled memory")


# Stable platform ID and language rendering -------------------------------


def canonical_value(value):
    kind = value_kind(value)
    if kind == "hex":
        return hex(int(value, 16))
    if kind == "int":
        return str(int(value, 10))
    return value


def platform_id(values):
    normalized = [
        (name, value_kind(value), canonical_value(value))
        for name, value in sorted(values)
        if name != "PLATFORM_ID"
    ]
    canonical = json.dumps(normalized, ensure_ascii=False, separators=(",", ":"))
    result = 0xCBF29CE484222325
    for byte in canonical.encode("utf-8"):
        result ^= byte
        result = (result * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return f"0x{result:016x}"


def contract_values(values):
    without_id = [(name, value) for name, value in values if name != "PLATFORM_ID"]
    return [*without_id, ("PLATFORM_ID", platform_id(without_id))]


def render_header(values):
    lines = [
        "/* Automatically generated from .config. DO NOT EDIT. */",
        "#ifndef RV_CONTRACT_H",
        "#define RV_CONTRACT_H",
        "",
    ]
    for name, value in values:
        rendered = "1" if value == "y" else "0" if value == "n" else value
        lines.append(f"#define CONFIG_{name} {rendered}")
    lines.extend(("", "#endif /* RV_CONTRACT_H */", ""))
    return "\n".join(lines)


def render_makefile(values):
    lines = ["# Automatically generated from .config. DO NOT EDIT."]
    for name, value in values:
        # Quotes do not suppress GNU Make expansion or comments.
        rendered = value.replace("$", "$$").replace("#", r"\#")
        lines.append(f"CONFIG_{name}={rendered}")
    lines.append("")
    return "\n".join(lines)


def render_sv_package(values):
    lines = [
        "// Automatically generated from .config. DO NOT EDIT.",
        "package rv_contract_pkg;",
        "",
    ]
    for name, value in values:
        kind = value_kind(value)
        if kind == "bool":
            bit = 1 if value == "y" else 0
            declaration = f"localparam bit RV_PLAT_{name} = 1'b{bit};"
        elif kind == "hex":
            number = int(value, 16)
            if number >= 1 << 64:
                raise ValueError(f"CONFIG_{name} does not fit in 64 bits")
            declaration = (
                f"localparam logic [63:0] RV_PLAT_{name} = "
                f"64'h{number:016x};"
            )
        elif kind == "int":
            signedness = "signed" if int(value, 10) < 0 else "unsigned"
            declaration = f"localparam int {signedness} RV_PLAT_{name} = {value};"
        else:
            declaration = f"localparam string RV_PLAT_{name} = {value};"
        lines.append(f"  {declaration}")
    lines.extend(("", "endpackage : rv_contract_pkg", ""))
    return "\n".join(lines)


def generate_contract(config, output_dir):
    values = contract_values(parse_config(config))
    output_dir = Path(output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    rendered = {
        "rv_contract.h": render_header(values),
        "rv_contract.mk": render_makefile(values),
        "rv_contract_pkg.sv": render_sv_package(values),
    }
    for name, content in rendered.items():
        (output_dir / name).write_text(content, encoding="utf-8")


# Staged Kconfig and publication pipeline ---------------------------------


def run(command, *, cwd, env):
    subprocess.run(command, cwd=cwd, env=env, check=True)


def publish_if_changed(source, destination):
    destination.parent.mkdir(parents=True, exist_ok=True)
    if destination.exists() and filecmp.cmp(source, destination, shallow=False):
        return False
    with tempfile.NamedTemporaryFile(
        prefix=f".{destination.name}.", dir=destination.parent, delete=False
    ) as temporary:
        temporary_path = Path(temporary.name)
    try:
        shutil.copyfile(source, temporary_path)
        os.replace(temporary_path, destination)
    finally:
        temporary_path.unlink(missing_ok=True)
    return True


def prepare_stage_config(args, mode, stage, env, kconfig):
    stage_config = stage / ".config"
    env["KCONFIG_CONFIG"] = str(stage_config)

    if mode == "config":
        defconfig = args.defconfig.resolve()
        if not defconfig.is_file():
            raise ValueError(f"config file does not exist: {defconfig}")
        run(
            [str(args.conf), "-s", f"--defconfig={defconfig}", str(kconfig)],
            cwd=stage,
            env=env,
        )
        return stage_config

    if args.config_file.is_file():
        shutil.copyfile(args.config_file, stage_config)
        run(
            [str(args.conf), "-s", "--olddefconfig", str(kconfig)],
            cwd=stage,
            env=env,
        )
    else:
        default = args.default_defconfig.resolve()
        if not default.is_file():
            raise ValueError(f"default config file does not exist: {default}")
        run(
            [str(args.conf), "-s", f"--defconfig={default}", str(kconfig)],
            cwd=stage,
            env=env,
        )

    if mode == "menuconfig":
        run([str(args.mconf), str(kconfig)], cwd=stage, env=env)
    return stage_config


def publish_pipeline(args, mode):
    runner_home = args.runner_home.resolve()
    args.config_file = args.config_file.resolve()
    args.generated_dir = args.generated_dir.resolve()
    args.conf = args.conf.resolve()
    if mode == "menuconfig":
        args.mconf = args.mconf.resolve()
    kconfig = runner_home / "Kconfig"
    args.config_file.parent.mkdir(parents=True, exist_ok=True)
    args.generated_dir.parent.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(
        prefix=".contract-stage-", dir=args.generated_dir.parent
    ) as temporary:
        stage = Path(temporary)
        env = os.environ.copy()
        env["srctree"] = str(runner_home)
        stage_config = prepare_stage_config(args, mode, stage, env, kconfig)
        values = parse_config(stage_config)
        validate_contract(values)
        stage_outputs = stage / "generated"
        generate_contract(stage_config, stage_outputs)

        changed = []
        for name in OUTPUT_NAMES:
            if publish_if_changed(stage_outputs / name, args.generated_dir / name):
                changed.append(name)
        if publish_if_changed(stage_config, args.config_file):
            changed.append(args.config_file.name)
        for name in STALE_OUTPUT_NAMES:
            (args.generated_dir / name).unlink(missing_ok=True)
        if (
            args.config_file == runner_home / ".config"
            and args.generated_dir == runner_home / "api" / "generated"
        ):
            # Older Kconfig flows wrote a second, ignored configuration tree.
            # It is not an input to the unified contract and only causes
            # ambiguity when searching for CONFIG_* definitions.
            shutil.rmtree(runner_home / "include" / "config", ignore_errors=True)
            shutil.rmtree(runner_home / "include" / "generated", ignore_errors=True)

    if changed:
        print("platform contract updated: " + ", ".join(changed))
    else:
        print("platform contract is up to date")


def add_pipeline_arguments(parser, *, defconfig=False, menuconfig=False):
    parser.add_argument("--runner-home", required=True, type=Path)
    parser.add_argument("--config-file", required=True, type=Path)
    parser.add_argument("--generated-dir", required=True, type=Path)
    parser.add_argument("--default-defconfig", required=True, type=Path)
    parser.add_argument("--conf", required=True, type=Path)
    if defconfig:
        parser.add_argument("--defconfig", required=True, type=Path)
    if menuconfig:
        parser.add_argument("--mconf", required=True, type=Path)


# Command-line interface ---------------------------------------------------


def main():
    parser = argparse.ArgumentParser()
    commands = parser.add_subparsers(dest="command", required=True)
    add_pipeline_arguments(commands.add_parser("sync"))
    add_pipeline_arguments(commands.add_parser("config"), defconfig=True)
    add_pipeline_arguments(commands.add_parser("menuconfig"), menuconfig=True)

    generate = commands.add_parser("generate")
    generate.add_argument("--config", required=True, type=Path)
    generate.add_argument("--output-dir", required=True, type=Path)
    validate = commands.add_parser("validate")
    validate.add_argument("--config", required=True, type=Path)
    args = parser.parse_args()

    try:
        if args.command in ("sync", "config", "menuconfig"):
            publish_pipeline(args, args.command)
        elif args.command == "generate":
            generate_contract(args.config, args.output_dir)
        else:
            validate_contract(parse_config(args.config))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"contract: {error}") from error


if __name__ == "__main__":
    main()
