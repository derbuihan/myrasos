# First Boot

この章では、QEMU `virt` 上で最小の kernel を起動して、
UART に文字が出るところまでを扱う。

最初に必要なのは次の 3 ファイル。

- `src/start.S`
- `linker.ld`
- `src/kernel.c`

この 3 つで、

- どこから実行を始めるか
- stack をどこに置くか
- C の関数にどう入るか
- 起動できたことをどう確認するか

を決める。

## `src/start.S`

bare metal では、`main()` の前に起動処理をしてくれるランタイムはない。
そのため、最初の入口は自分で書く必要がある。

このリポジトリでは `src/start.S` がその役割を持つ。

やっていることは次の 4 つ。

1. セカンダリコアを待機させる
2. `.bss` を 0 クリアする
3. stack pointer を設定する
4. `kernel_main()` を呼ぶ

特に重要なのは、`.bss` と stack の準備。
C のコードは、その 2 つが正しく用意されている前提で動く。

## `linker.ld`

`src/start.S` だけでは足りない。
コードやデータをメモリのどこに置くかを決める必要がある。

それを決めるのが `linker.ld`。

このファイルでは次を定義している。

- エントリポイント `_start`
- kernel の配置アドレス `0x40100000`
- `.text` `.rodata` `.data` `.bss` の並び
- `__bss_start`
- `__bss_end`
- `_stack_top`

`src/start.S` は `__bss_start` `__bss_end` `_stack_top` を参照しているので、
このファイルがないと boot の前提が成立しない。

## `src/kernel.c`

`src/start.S` から C に入れたとしても、
何も出力されなければ起動できたか判断しづらい。

そこで最初の確認用として UART を使う。

QEMU `virt` では PL011 UART が使えるので、
`src/kernel.c` ではその MMIO レジスタを直接触っている。

役割は単純で、

- `uart_init()` で UART を初期化する
- `uart_putc()` で 1 文字送る
- `uart_puts()` で文字列を送る
- `kernel_main()` でメッセージを出して待機する

というだけ。

## 3 ファイルの関係

起動の流れはこうなる。

1. `linker.ld` が配置とシンボルを決める
2. `_start` から `src/start.S` が実行される
3. `src/start.S` が `.bss` と stack を準備する
4. `src/start.S` が `kernel_main()` を呼ぶ
5. `src/kernel.c` が UART に文字を出す

## Build

この章では CMake は使わず、
クロスコンパイラを直接叩いて build する。

```bash
mkdir -p out/02_first_boot

aarch64-elf-gcc \
    -Wall \
    -Wextra \
    -ffreestanding \
    -fno-builtin \
    -fno-stack-protector \
    -fno-pic \
    -fno-pie \
    -g3 \
    -O0 \
    -mgeneral-regs-only \
    -march=armv8-a \
    -nostdlib \
    -T linker.ld \
    -Wl,--build-id=none \
    -Wl,--gc-sections \
    -Wl,-Map=out/02_first_boot/kernel.map \
    src/start.S \
    src/kernel.c \
    -o out/02_first_boot/kernel.elf
```

生成物は `out/02_first_boot/kernel.elf`。

## Run

QEMU は直接起動できる。

```bash
qemu-system-aarch64 \
    -cpu cortex-a72 \
    -machine virt-10.2,gic-version=2 \
    -kernel out/02_first_boot/kernel.elf \
    -serial stdio \
    -display none \
    -monitor none
```

## Expected Output

起動に成功すると、次の文字が出る。

```text
myrasos booted on qemu virt.
hello from kernel_main().
```

ここまで出れば、

- `_start` から実行が始まった
- `.bss` の初期化が通った
- stack 設定が通った
- `kernel_main()` に入れた
- UART 出力が動いた

ことを確認できる。
