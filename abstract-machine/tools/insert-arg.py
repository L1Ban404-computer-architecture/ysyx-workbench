#!/usr/bin/env python3
"""在 runner raw image 的唯一预留区中注入 UTF-8 mainargs。"""

import argparse
import pathlib


def main() -> int:
  parser = argparse.ArgumentParser()
  parser.add_argument("image", type=pathlib.Path)
  parser.add_argument("max_length", type=int)
  parser.add_argument("placeholder")
  parser.add_argument("replacement", nargs="?")
  source = parser.add_mutually_exclusive_group()
  source.add_argument("--mainargs")
  source.add_argument("--mainargs-file", type=pathlib.Path)
  args = parser.parse_args()

  if args.max_length <= 0:
    parser.error("max_length must be positive")

  placeholder = args.placeholder.encode("utf-8")
  if args.mainargs_file is not None:
    # Make 的 file 函数总会补一个换行；该换行不属于实际 mainargs。
    try:
      encoded = args.mainargs_file.read_bytes()
    except OSError as error:
      parser.error(str(error))
    if encoded.endswith(b"\n"):
      encoded = encoded[:-1]
    try:
      mainargs = encoded.decode("utf-8")
    except UnicodeDecodeError:
      parser.error("mainargs file is not valid UTF-8")
  else:
    mainargs = args.mainargs if args.mainargs is not None else args.replacement
    if mainargs is None:
      parser.error("a replacement argument is required")
    encoded = mainargs.encode("utf-8")
  if len(placeholder) >= args.max_length:
    parser.error("placeholder must occupy fewer bytes than max_length")
  if len(encoded) >= args.max_length:
    parser.error(
      f"mainargs must occupy fewer than {args.max_length} UTF-8 bytes "
      "so the image retains a trailing NUL"
    )

  try:
    data = args.image.read_bytes()
  except OSError as error:
    parser.error(str(error))
  if data.count(placeholder) != 1:
    parser.error("image must contain the mainargs placeholder exactly once")

  offset = data.index(placeholder)
  # 同时校验占位符后的零填充，防止替换覆盖相邻只读数据。
  reserved = data[offset:offset + args.max_length]
  expected = placeholder + bytes(args.max_length - len(placeholder))
  if len(reserved) != args.max_length or reserved != expected:
    parser.error("placeholder is not stored in a zero-padded max_length region")
  replacement = encoded + bytes(args.max_length - len(encoded))
  args.image.write_bytes(data[:offset] + replacement + data[offset + args.max_length:])
  print(f"mainargs={mainargs}")
  return 0


if __name__ == "__main__":
  raise SystemExit(main())
