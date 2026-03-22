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
- `QEMU Debug Start`: shared CLion Shell Script configuration that runs `scripts/qemu-debug.sh`
- `LLDB Attach`: CLion native `Remote Debug` with bundled LLDB, attaching to `127.0.0.1:1234` and loading symbols from `cmake-build-debug/kernel.elf`

Flow in CLion:

1. Run `QEMU Debug Start`
2. After QEMU is waiting, start `LLDB Attach` with `Debug`
3. Set breakpoints in the editor and use CLion's normal step controls

`QEMU Debug Start` starts QEMU with `-S`, so UART output does not appear until the debugger continues execution.
`LLDB Attach` does not start QEMU for you. The two steps are intentionally separate.

## QEMU

Default debug command:

```bash
./scripts/qemu-debug.sh
```

This configures `cmake-build-debug`, builds `kernel`, starts QEMU with `-machine virt-10.2,gic-version=2 -cpu cortex-a72`, and waits for a debugger on `127.0.0.1:1234`.
