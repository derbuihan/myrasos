#!/bin/sh

set -eu

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(CDPATH= cd -- "$script_dir/.." && pwd)
build_dir="$project_dir/cmake-build-debug"

cmake -S "$project_dir" -B "$build_dir"
cmake --build "$build_dir" --target kernel

exec qemu-system-aarch64 \
    -cpu cortex-a72 \
    -machine virt-10.2,gic-version=2 \
    -kernel "$build_dir/kernel.elf" \
    -serial stdio \
    -display none \
    -monitor none \
    "$@" \
    -gdb tcp:127.0.0.1:1234
