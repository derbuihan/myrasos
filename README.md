# myrasos (QEMU virt bare-metal minimal template)

This project builds a minimal AArch64 ELF kernel for QEMU `virt`.
The debug launch path pins QEMU `virt-10.2` to `gic-version=2` so interrupt work can target a stable GIC model.

## Files

- `src/start.S`: AArch64 entry point, core parking, `.bss` clear, stack setup
- `src/kernel.c`: Minimal kernel with PL011 UART output
- `linker.ld`: Link script (load address `0x40100000`)
- `toolchain-aarch64-elf.cmake`: CMake cross toolchain settings

## Build

```bash
cmake -S . -B cmake-build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build cmake-build-debug -j
```

Output:

- `cmake-build-debug/kernel.elf`

`toolchain-aarch64-elf.cmake` is selected automatically, so CLion can use its
default `cmake-build-debug` build directory without extra CMake options.

## Debug In CLion

QEMU debug startup is managed by a shared shell script run configuration.

Relevant targets and configurations:

- `kernel`: builds `cmake-build-debug/kernel.elf`
- `QEMU Run`: shared CLion Shell Script configuration that runs `scripts/qemu-debug.sh`
- `QEMU Debug Start`: shared CLion Shell Script configuration that runs `scripts/qemu-debug.sh -S`
- `LLDB Attach`: CLion native `Remote Debug` with bundled LLDB, attaching to `127.0.0.1:1234` and loading symbols from `cmake-build-debug/kernel.elf`

Flow in CLion:

1. Run `QEMU Run` for a normal boot, or `QEMU Debug Start` for a stopped-at-reset boot
2. If you used `QEMU Debug Start`, start `LLDB Attach` with `Debug`
3. Set breakpoints in the editor and use CLion's normal step controls

`QEMU Run` starts QEMU immediately.
`QEMU Debug Start` starts QEMU with `-S` when you want it to wait for the debugger.
`LLDB Attach` does not start QEMU for you. The two steps are intentionally separate.

## QEMU

Default debug command:

```bash
./scripts/qemu-debug.sh
```

This configures `cmake-build-debug`, builds `kernel`, starts QEMU with `-machine virt-10.2,gic-version=2 -cpu cortex-a72`, and exposes GDB on `127.0.0.1:1234`.

To stop QEMU at reset and wait for the debugger, pass `-S`:

```bash
./scripts/qemu-debug.sh -S
```
