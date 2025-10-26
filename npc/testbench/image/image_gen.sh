#!/bin/bash
set -e

if [ $# -ne 1 ]; then
    echo "Usage: $0 <input.s>"
    exit 1
fi

input_file="$1"

riscv64-unknown-elf-as -march=rv32i -mabi=ilp32 -o ./build/img.o "$input_file"
riscv64-unknown-elf-ld -Ttext=0x80000000 --oformat=elf32-littleriscv -o ./build/img.elf ./build/img.o
riscv64-unknown-elf-objcopy -O binary ./build/img.elf ./build/img.bin
echo "======Execution image======"
riscv64-unknown-elf-objdump -d ./build/img.o