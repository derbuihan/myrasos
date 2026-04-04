# Setting Up On M1 Mac

このリポジトリは、Apple Silicon の macOS 上で
`aarch64-elf-*` のクロスコンパイラと `qemu-system-aarch64` があれば動かせる。
どちらも Homebrew で入る。

## 前提

- Homebrew がインストール済みであること
- ターミナルから `brew` が実行できること

## インストール

以下を実行する。

```bash
brew install aarch64-elf-gcc qemu
```

`aarch64-elf-gcc` を入れると、このリポジトリが使う以下のコマンドも一緒に揃う。

- `aarch64-elf-gcc`
- `aarch64-elf-ar`
- `aarch64-elf-objcopy`
- `aarch64-elf-objdump`
- `aarch64-elf-ranlib`

このリポジトリの `toolchain-aarch64-elf.cmake` は上のコマンド名をそのまま使う。
また、`scripts/qemu-debug.sh` は `qemu-system-aarch64` を直接起動する。

## インストール確認

以下のコマンドが通ればよい。

```bash
which aarch64-elf-gcc
which qemu-system-aarch64

aarch64-elf-gcc --version
qemu-system-aarch64 --version
```

Apple Silicon の Homebrew を標準パスで使っていれば、
`which` の結果は `/opt/homebrew/bin/...` になることが多い。

## 補足

`brew install aarch64-elf-gcc` で `aarch64-elf-binutils` も依存として入るので、
個別に `aarch64-elf-binutils` を先に入れる必要はない。

CLI から GDB を使いたい場合だけ、必要に応じて以下も追加する。

```bash
brew install aarch64-elf-gdb
```
