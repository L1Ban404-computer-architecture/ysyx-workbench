#!/usr/bin/env python3
"""校验 AM 实际消费的 runner Make 契约字段，并生成稳定构建指纹。"""

import argparse
import hashlib
import pathlib
import sys


UINT64_LIMIT = 1 << 64
CONSUMED_KEYS = (
  "HAS_MEMORY_RAM", "MEMORY_RAM_BASE", "MEMORY_RAM_SIZE", "RVE", "ISA", "XLEN", "GPR_COUNT", "RESET_VECTOR",
  "IMAGE_LOAD_BASE", "IMAGE_MAX_SIZE", "HAS_MEMORY_FLASH",
  "MEMORY_FLASH_BASE", "MEMORY_FLASH_SIZE", "MEMORY_FLASH_READABLE",
  "MEMORY_FLASH_EXECUTABLE", "HAS_MEMORY_SRAM", "MEMORY_SRAM_BASE",
  "MEMORY_SRAM_SIZE", "MEMORY_SRAM_READABLE", "MEMORY_SRAM_WRITABLE",
  "MEMORY_SRAM_EXECUTABLE", "HAS_MEMORY_SDRAM", "MEMORY_SDRAM_BASE",
  "MEMORY_SDRAM_SIZE", "MEMORY_SDRAM_READABLE", "MEMORY_SDRAM_WRITABLE",
  "MEMORY_SDRAM_EXECUTABLE",
  "HAS_DEVICE_CLINT", "DEVICE_CLINT_BASE", "DEVICE_CLINT_SIZE",
  "DEVICE_CLINT_MTIME_OFFSET", "DEVICE_CLINT_MTIME_FREQ_HZ",
  "HAS_DEVICE_UART16550", "DEVICE_UART16550_BASE", "DEVICE_UART16550_SIZE",
  "DEVICE_UART16550_RBR_OFFSET", "DEVICE_UART16550_THR_OFFSET",
  "DEVICE_UART16550_DLL_OFFSET", "DEVICE_UART16550_DLM_OFFSET",
  "DEVICE_UART16550_FCR_OFFSET", "DEVICE_UART16550_LCR_OFFSET",
  "DEVICE_UART16550_LSR_OFFSET",
  "HAS_DEVICE_PS2", "DEVICE_PS2_BASE", "DEVICE_PS2_SIZE",
  "DEVICE_PS2_DATA_OFFSET", "DEVICE_PS2_STATUS_OFFSET",
  "HAS_DEVICE_VGA", "DEVICE_VGA_BASE", "DEVICE_VGA_SIZE",
  "DEVICE_VGA_FRAMEBUFFER_OFFSET", "DEVICE_VGA_CONTROL_OFFSET",
  "DEVICE_VGA_SYNC_OFFSET", "PLATFORM_ID",
)


def load_contract(path: pathlib.Path) -> dict[str, str]:
  """读取 CONFIG_* 赋值，不解释或改写 runner 的其他 Make 语义。"""
  values: dict[str, str] = {}
  for raw in path.read_text(encoding="utf-8").splitlines():
    line = raw.strip()
    if not line.startswith("CONFIG_") or "=" not in line:
      continue
    key, value = line.split("=", 1)
    values[key.removeprefix("CONFIG_")] = value.strip().strip('"')
  return values


def integer(values: dict[str, str], key: str) -> int:
  try:
    return int(values[key], 0)
  except KeyError as error:
    raise ValueError(f"missing CONFIG_{key}") from error
  except ValueError as error:
    raise ValueError(f"CONFIG_{key} is not an integer") from error


def enabled(values: dict[str, str], key: str) -> bool:
  if key not in values:
    raise ValueError(f"missing CONFIG_{key}")
  if values[key] not in {"y", "n"}:
    raise ValueError(f"CONFIG_{key} must be y or n")
  return values[key] == "y"


def checked_range(values: dict[str, str], base_key: str, size_key: str) -> tuple[int, int]:
  """返回半开区间，并拒绝空区间、负数和 64 位地址加法溢出。"""
  base = integer(values, base_key)
  size = integer(values, size_key)
  if base < 0 or size <= 0 or base >= UINT64_LIMIT or size > UINT64_LIMIT - base:
    raise ValueError(f"CONFIG_{base_key}/CONFIG_{size_key} do not form a valid 64-bit range")
  return base, base + size


def contains(outer: tuple[int, int], inner: tuple[int, int]) -> bool:
  return outer[0] <= inner[0] and inner[1] <= outer[1]


def checked_offset(values: dict[str, str], window: tuple[int, int],
                   key: str, width: int, label: str = "device window") -> int:
  offset = integer(values, key)
  size = window[1] - window[0]
  if offset < 0 or width <= 0 or offset > size or width > size - offset:
    raise ValueError(f"CONFIG_{key} lies outside the {label}")
  return offset


def validate(values: dict[str, str]) -> None:
  """检查启动、运行时 RAM 和 AM 实际消费的设备契约。"""
  if "RV64" in values:
    raise ValueError("CONFIG_RV64 is unsupported; the runner ABI is RV32")
  isa = values.get("ISA")
  isa_shape = {
    "riscv32": (32, 32, False),
    "riscv32e": (32, 16, True),
  }
  if isa not in isa_shape:
    raise ValueError(f"unsupported CONFIG_ISA={isa!r}")
  expected = isa_shape[isa]
  actual = (integer(values, "XLEN"), integer(values, "GPR_COUNT"),
            enabled(values, "RVE"))
  if actual != expected:
    raise ValueError(
      f"CONFIG_ISA={isa!r} requires XLEN={expected[0]}, GPR_COUNT={expected[1]}, "
      f"RVE={'y' if expected[2] else 'n'}"
    )

  if enabled(values, "HAS_MEMORY_RAM"):
    ram = checked_range(values, "MEMORY_RAM_BASE", "MEMORY_RAM_SIZE")
    image = checked_range(values, "IMAGE_LOAD_BASE", "IMAGE_MAX_SIZE")
    if not contains(ram, image) or integer(values, "RESET_VECTOR") != ram[0]:
      raise ValueError("standalone image/reset must be in RAM")
  else:
    if not enabled(values, "HAS_MEMORY_FLASH"):
      raise ValueError("CONFIG_HAS_MEMORY_FLASH must be enabled")
    if not enabled(values, "MEMORY_FLASH_READABLE") or not enabled(values, "MEMORY_FLASH_EXECUTABLE"):
      raise ValueError("Flash must be readable and executable")

    flash = checked_range(values, "MEMORY_FLASH_BASE", "MEMORY_FLASH_SIZE")
    image = checked_range(values, "IMAGE_LOAD_BASE", "IMAGE_MAX_SIZE")
    reset = integer(values, "RESET_VECTOR")
    if not contains(flash, image):
      raise ValueError("image range is not contained in Flash")
    reset_range = (reset, reset + 1) if 0 <= reset < UINT64_LIMIT else (-1, -1)
    if not contains(flash, reset_range):
      raise ValueError("reset vector is not contained in Flash")
    if not contains(image, reset_range):
      raise ValueError("reset vector is not contained in the loadable image")

    if not enabled(values, "HAS_MEMORY_SRAM"):
      raise ValueError("CONFIG_HAS_MEMORY_SRAM must be enabled")
    if (not enabled(values, "MEMORY_SRAM_READABLE") or
        not enabled(values, "MEMORY_SRAM_WRITABLE") or
        not enabled(values, "MEMORY_SRAM_EXECUTABLE")):
      raise ValueError("SRAM must be readable, writable, and executable")
    sram = checked_range(values, "MEMORY_SRAM_BASE", "MEMORY_SRAM_SIZE")
    if sram[1] % 16 != 0:
      raise ValueError("SRAM top must be 16-byte aligned for the runner stack")

    if not enabled(values, "HAS_MEMORY_SDRAM"):
      raise ValueError("CONFIG_HAS_MEMORY_SDRAM must be enabled")
    if (not enabled(values, "MEMORY_SDRAM_READABLE") or
        not enabled(values, "MEMORY_SDRAM_WRITABLE") or
        not enabled(values, "MEMORY_SDRAM_EXECUTABLE")):
      raise ValueError("SDRAM must be readable, writable, and executable")
    checked_range(values, "MEMORY_SDRAM_BASE", "MEMORY_SDRAM_SIZE")

  integer(values, "PLATFORM_ID")

  if enabled(values, "HAS_DEVICE_CLINT"):
    clint = checked_range(values, "DEVICE_CLINT_BASE", "DEVICE_CLINT_SIZE")
    mtime = checked_offset(
      values, clint, "DEVICE_CLINT_MTIME_OFFSET", 8, "CLINT window"
    )
    if (clint[0] + mtime) % 4 != 0:
      raise ValueError("CLINT mtime address must be 4-byte aligned")
    if integer(values, "DEVICE_CLINT_MTIME_FREQ_HZ") <= 0:
      raise ValueError("CLINT mtime frequency must be positive")

  if enabled(values, "HAS_DEVICE_UART16550"):
    uart = checked_range(values, "DEVICE_UART16550_BASE", "DEVICE_UART16550_SIZE")
    for key in (
      "DEVICE_UART16550_RBR_OFFSET", "DEVICE_UART16550_THR_OFFSET",
      "DEVICE_UART16550_DLL_OFFSET", "DEVICE_UART16550_DLM_OFFSET",
      "DEVICE_UART16550_FCR_OFFSET", "DEVICE_UART16550_LCR_OFFSET",
      "DEVICE_UART16550_LSR_OFFSET",
    ):
      checked_offset(values, uart, key, 1, "UART16550 window")

  if enabled(values, "HAS_DEVICE_PS2"):
    ps2 = checked_range(values, "DEVICE_PS2_BASE", "DEVICE_PS2_SIZE")
    checked_offset(values, ps2, "DEVICE_PS2_DATA_OFFSET", 4)
    checked_offset(values, ps2, "DEVICE_PS2_STATUS_OFFSET", 4)

  if enabled(values, "HAS_DEVICE_VGA"):
    vga = checked_range(values, "DEVICE_VGA_BASE", "DEVICE_VGA_SIZE")
    framebuffer = checked_offset(
      values, vga, "DEVICE_VGA_FRAMEBUFFER_OFFSET", 640 * 480 * 4
    )
    control = checked_offset(values, vga, "DEVICE_VGA_CONTROL_OFFSET", 4)
    sync = checked_offset(values, vga, "DEVICE_VGA_SYNC_OFFSET", 4)
    if (vga[0] + framebuffer) % 4 != 0:
      raise ValueError("VGA framebuffer address must be 4-byte aligned")
    if (vga[0] + control) % 4 != 0 or (vga[0] + sync) % 4 != 0:
      raise ValueError("VGA control registers must be 4-byte aligned")
    if sync != control + 4:
      raise ValueError("VGA sync register must immediately follow the control register")
    framebuffer_end = framebuffer + 640 * 480 * 4
    if framebuffer < sync + 4 and control < framebuffer_end:
      raise ValueError("VGA control registers overlap the visible framebuffer")


def fingerprint(values: dict[str, str]) -> str:
  # 固定字段顺序使相同内容始终得到相同摘要，不受源文件 mtime 影响。
  payload = "".join(f"{key}={values.get(key, '<missing>')}\n" for key in CONSUMED_KEYS)
  return hashlib.sha256(payload.encode("utf-8")).hexdigest()


def main() -> int:
  parser = argparse.ArgumentParser()
  parser.add_argument("contract", type=pathlib.Path, metavar="RV_CONTRACT_MK")
  parser.add_argument("--fingerprint", action="store_true")
  args = parser.parse_args()
  try:
    values = load_contract(args.contract)
    validate(values)
  except (OSError, ValueError) as error:
    print(error, file=sys.stderr)
    return 1
  if args.fingerprint:
    print(fingerprint(values))
  return 0


if __name__ == "__main__":
  raise SystemExit(main())
