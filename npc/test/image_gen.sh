#!/bin/bash
set -e

if [ $# -ne 1 ]; then
    echo "Usage: $0 <input.s>"
    exit 1
fi

input_file="$1"

riscv64-unknown-elf-as --march=rv32i -mabi=ilp32 -o tmp.o "$input_file"
riscv64-unknown-elf-objcopy --change-section-vma .text=0x0 -O binary --only-section=.text tmp.o tmp.bin
echo "======Execution image======"
riscv64-unknown-elf-objdump -d tmp.o
