# Build Run And Debug

`02_first_boot.md` では、
クロスコンパイラと QEMU を直接叩いて最小の build と run を行った。

この章では、その手順を毎回長く書かなくてよいように、

- CMake で build をまとめる
- script で debug 起動をまとめる

形にする。

## CMake を使う理由

`02` の build コマンドには、
コンパイルオプション、リンクオプション、linker script の指定が全部入っていた。

最初はそれで十分だが、
ファイルが増えてくると毎回そのコマンドを手で管理するのはつらい。

そこでこのリポジトリでは、build の設定を `CMakeLists.txt` に寄せる。

## `toolchain-aarch64-elf.cmake`

まずクロスコンパイラの指定を切り出している。

このファイルでは次を決めている。

- `aarch64-elf-gcc`
- `aarch64-elf-ar`
- `aarch64-elf-objcopy`
- `aarch64-elf-objdump`
- `aarch64-elf-ranlib`

つまり、
「このプロジェクトは AArch64 bare-metal 向けの GNU toolchain で build する」
という前提をここに置いている。

## `CMakeLists.txt`

`CMakeLists.txt` は build 全体の設定を持つ。

このリポジトリでは主に次をやっている。

- `toolchain-aarch64-elf.cmake` を使う
- `kernel` ターゲットを作る
- `src/start.S` と `src/kernel.c` を build 対象にする
- `-ffreestanding` などの compile option を入れる
- `linker.ld` を使って link する
- 出力を `kernel.elf` にする

`02` で直書きしていた build コマンドの中身を、
CMake の設定ファイルに移した形だと考えるとわかりやすい。

## Build

build は次でよい。

```bash
cmake -S . -B cmake-build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build cmake-build-debug -j
```

生成物は次。

```text
cmake-build-debug/kernel.elf
```

## Run

CMake で build した `kernel.elf` も、
`02` と同じように QEMU へ直接渡せる。

```bash
qemu-system-aarch64 \
    -cpu cortex-a72 \
    -machine virt-10.2,gic-version=2 \
    -kernel cmake-build-debug/kernel.elf \
    -serial stdio \
    -display none \
    -monitor none
```

## `scripts/qemu-debug.sh`

debug 用には `scripts/qemu-debug.sh` を使う。

この script は次をまとめてやる。

1. project root を求める
2. `cmake-build-debug` を configure する
3. `kernel` を build する
4. QEMU を起動する

QEMU 起動オプションのうち重要なのは次。

- `-gdb tcp:127.0.0.1:1234`
- 必要なときだけ付ける `-S`

`-gdb tcp:127.0.0.1:1234` があるので、GDB から接続できる。
`-S` を付けたときだけ、QEMU は起動直後に停止したまま待つ。

## Debug

まず 1 つ目のターミナルで QEMU を起動する。

```bash
./scripts/qemu-debug.sh
```

この形では QEMU はそのまま実行を始める。

起動直後で停止させたいときは、
次のように `-S` を付ける。

```bash
./scripts/qemu-debug.sh -S
```

この場合は CPU が止まったままなので、
UART の文字はまだ出ない。

次に 2 つ目のターミナルで GDB をつなぐ。

```bash
aarch64-elf-gdb cmake-build-debug/kernel.elf
```

```text
(gdb) target remote 127.0.0.1:1234
(gdb) continue
```

`continue` すると、QEMU 側に次の文字が出る。

```text
myrasos booted on qemu virt.
hello from kernel_main().
```

## まとめ

この章で増えたのは新しい kernel の機能ではなく、
build と debug の手順を管理しやすくする仕組み。

- build の設定は `CMakeLists.txt`
- toolchain の指定は `toolchain-aarch64-elf.cmake`
- debug 起動は `scripts/qemu-debug.sh`

という分担にしておくと、
今後 source file が増えても手順を保ちやすい。
