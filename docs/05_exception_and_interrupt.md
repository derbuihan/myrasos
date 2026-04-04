# Exception And Interrupt

ここまでで、

- `_start` から `kernel_main()` に入る
- UART に文字を出す
- build と debug の手順を回す

ところまではできた。

ただ、まだ kernel は
「正常な流れで動くとき」しか扱えていない。

不正命令、breakpoint、data abort のような例外や、
将来の timer IRQ のような割り込みが発生しても、
今はそれを受ける仕組みがない。

この章では、exception と interrupt を受ける入口を作る。

## この章のゴール

最初のゴールは大きくない。

- exception が起きたら自分の handler に入る
- どの種類の exception だったかを UART に出せる
- 想定外の fault で黙って止まらない

まずはこれで十分。

この段階では、
割り込みを使って何かを動かすところまではまだやらない。
まずは「受け取れる」状態を作る。

## exception と interrupt

このリポジトリでまず区別したいのは次の 2 つ。

- exception
- interrupt

### exception

今実行している命令が原因で起きるもの。

例えば次のようなものがある。

- `brk`
- 不正命令
- data abort
- instruction abort

これは「今の実行の延長」で発生する。

### interrupt

外から非同期に飛んでくるもの。

例えば次のようなものがある。

- timer
- UART IRQ
- 外部デバイスの IRQ

これは「今の命令そのもの」が原因とは限らない。

## AArch64 で必要になるもの

AArch64 では、exception や interrupt を受けるために
vector table が必要になる。

vector table には、

- synchronous exception
- IRQ
- FIQ
- SError

の入口を並べる。

しかも入口は 1 個ではなく、
どこから exception が来たかによって複数の slot がある。

最初の実装では、
その細かい違いを全部活かす必要はない。
まずは各入口から共通 handler に飛べればよい。

vector table はメモリ上に置かれた表で、
CPU はその先頭アドレスを system register `VBAR_EL1` から読む。

つまり、

- `exception_vectors` は vector table の実体
- `VBAR_EL1` はその先頭アドレスを入れる場所

という関係になる。

この章の `exception_init()` は、
`exception_vectors` のアドレスを `VBAR_EL1` に設定するための関数になる。

ここで使う命令は次の 2 つ。

- `msr`: 汎用レジスタの値を system register に書く
- `mrs`: system register の値を汎用レジスタに読む

例えば、
`msr vbar_el1, x0` は
「`x0` に入っているアドレスを `VBAR_EL1` に書く」
という意味になる。

## 分けたいファイル

この章では、次のような分け方にするのが自然。

- `src/exception.h`
- `src/exception.S`
- `src/exception.c`
- `src/kernel.c`

## `src/exception.h`

外から使う API を置く。

最初はこれだけで十分。

- `exception_init()`

必要なら後で、
trap frame や例外種別の定義もここに置ける。

## `src/exception.S`

assembly 側の仕事を置く。

ここでやることは次。

- vector table を定義する
- 各 entry label を置く
- 共通の entry stub に分岐する
- 必要なレジスタや情報を C に渡す

最初から全部の汎用レジスタを完全保存する必要はない。
ただし、少なくとも
「どの入口から来たか」
「どこで止まったか」
が分かる形にはしたい。

このファイルは、
`start.S` と同じく C だけでは書けない部分を担当する。

### `exception_init()` がやること

`exception_init()` は小さいが重要な関数で、
やることはほぼ 3 つだけ。

1. `exception_vectors` のアドレスを取る
2. そのアドレスを `VBAR_EL1` に書く
3. `isb` で設定後の状態を反映させる

これで EL1 の exception は、
このファイル内の vector table から入るようになる。

### `mrs` で読んでいる値

exception に入った直後は、
いくつかの system register から原因や発生位置を読める。

- `ESR_EL1`: なぜ exception が起きたか
- `ELR_EL1`: どこで exception に入ったか
- `FAR_EL1`: fault したアドレス
- `SPSR_EL1`: exception に入る前の CPU 状態

assembly では、これらを `mrs` で
いったん `x1` `x2` `x3` `x4` のような汎用レジスタへ移す。

```asm
mrs x1, esr_el1
mrs x2, elr_el1
mrs x3, far_el1
mrs x4, spsr_el1
```

これは
「system register の値を C に渡せる形へ載せ替える」
ための処理だと考えると分かりやすい。

AArch64 の通常の C 呼び出し規約では、
最初の引数は `x0` から順に渡す。
そのため、

- `x0`: どの vector entry から来たか
- `x1`: `ESR_EL1`
- `x2`: `ELR_EL1`
- `x3`: `FAR_EL1`
- `x4`: `SPSR_EL1`

という形にして `exception_handle()` を呼べば、
C 側でそのまま受け取れる。

## `src/exception.c`

C 側の handler を置く。

ここでやりたいのは、
まずは UART に状況を出すこと。

例えば次のような情報があるとよい。

- synchronous / IRQ / FIQ / SError のどれか
- どの entry から来たか
- `ELR`
- `ESR`
- 必要なら `FAR`

最初の版では、
出力したあとそのまま無限ループに入るだけでもよい。

まだ「例外から復帰する」ことは目標にしない。

## `src/kernel.c`

`kernel_main()` 側では、
UART 初期化のあと早い段階で `exception_init()` を呼ぶことになる。

順番としてはこう考えるのが自然。

1. `uart_init()`
2. `exception_init()`
3. 動作確認用のメッセージ
4. 必要なら test 用に `brk` などを発生させる

UART を先に初期化しておけば、
例外に入ったときのメッセージをそのまま出せる。

## 最初の確認方法

最初の確認は、外部 IRQ よりも
synchronous exception の方がやりやすい。

理由は単純で、
自分で意図的に発生させられるから。

例えば、
`kernel_main()` の途中で `brk` を入れて、

- vector table に飛ぶ
- handler に入る
- UART にメッセージが出る

ことを確認する。

この段階では、
IRQ を本格的に使うための timer や interrupt controller の設定はまだ要らない。

## Build

この章でも build は直接コマンドでよい。

```bash
cmake -S . -B cmake-build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build cmake-build-debug -j
```

生成物は次。

```text
cmake-build-debug/kernel.elf
```

## Run

QEMU も直接起動できる。

```bash
qemu-system-aarch64 \
    -cpu cortex-a72 \
    -machine virt-10.2,gic-version=2 \
    -kernel cmake-build-debug/kernel.elf \
    -serial stdio \
    -display none \
    -monitor none
```

この章の現在の実装では、
`kernel_main()` の途中で `brk` を発生させて
exception handler に入ることを確認する。

## この章でまだやらないこと

次のようなものは後の章に回す。

- timer 割り込みの実利用
- scheduler と結びついた preemption
- 例外からの安全な復帰
- user mode からの trap
- system call
- nested interrupt
- lock を考慮した handler

この章の役割は、
「例外や割り込みの入口を kernel 側に持つこと」。

## Expected Result

この章の実装が終わると、
正常系の boot メッセージに加えて、
意図的に起こした exception に対して
UART へ診断メッセージを出せるようになるはず。

例えば次のような出力になる。

```text
myrasos booted on qemu virt.
hello from kernel_main().
exception: current_el_spx_sync
esr=0x...
elr=0x...
far=0x...
spsr=0x...
halted in exception handler
```

`esr` `elr` `far` `spsr` の値そのものは実行位置で変わってよい。
まず重要なのは、
exception が起きたときに自分の handler へ制御が入ること。
