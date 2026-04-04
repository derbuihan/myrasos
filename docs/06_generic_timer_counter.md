# Generic Timer Counter

`05_exception_and_interrupt.md` では、
exception と interrupt の入口を kernel 側に持てるようにした。

次に timer へ進みたいが、
最初から IRQ を鳴らすところまで一気に進めると、

- timer 自体が動いていないのか
- IRQ の設定が足りないのか
- GIC 側の設定が足りないのか

の切り分けがしづらい。

そこでこの章では、
まず AArch64 generic timer の counter を読むところだけに絞る。

## この章のゴール

この章で確認したいのは次の 2 つ。

- `cntfrq_el0` を読める
- `cntpct_el0` を読める

つまり、
「この環境で time source として使う counter が見えている」
ことを確認する。

まだ timer IRQ は使わない。
まずは counter を読むだけでよい。

## 追加、編集するファイル

この章では、次のファイルがあれば十分。

- `src/timer.h`
- `src/timer.c`
- `src/timer.S`
- `src/uart.h`
- `src/uart.c`
- `src/kernel.c`
- `CMakeLists.txt`

この段階では timer 側の仕事はほとんど
`src/timer.S` にある。
`src/timer.c` はまだ薄いままでよい。

また、
counter の値をそのまま確認したいので、
この章では UART 側に
`uint64_t` を 16 進で出す helper を足す。

## AArch64 generic timer でまず読むもの

この章でまず使う register は次の 2 つ。

- `cntfrq_el0`
- `cntpct_el0`

### `cntfrq_el0`

counter が 1 秒あたり何 tick 進むかを表す。

この値が分かると、
後で

- 何 tick 待てば何 ms か
- timer compare に何を入れればよいか

を計算できる。

### `cntpct_el0`

現在の physical counter 値。

これは単調に増えていく counter として使える。
後の章では、
この値や `cntfrq_el0` を使って
待ち時間や timer 割り込みの設定を行うことになる。

## `src/timer.h`

timer の外向け API を置く。

この章では例えば次の 2 つで十分。

- `timer_get_frequency()`
- `timer_get_count()`

どちらも `uint64_t` を返すだけの単純な API でよい。

## `src/timer.S`

generic timer の system register を読む処理を置く。

このリポジトリでは、
inline asm を増やさずに進めたいので、
`mrs` を使う部分は `.S` にまとめるのが自然。

やることは単純で、

- `mrs x0, cntfrq_el0`
- `mrs x0, cntpct_el0`

のように system register を読んで、
戻り値として C に返すだけ。

この章ではまだ書き込みは要らない。
読むだけで十分。

## `src/kernel.c`

`kernel_main()` では、
UART 初期化のあとで timer の値を読む。

流れとしてはこうなる。

1. `uart_init()`
2. boot message を出す
3. `timer_get_count()` を 1 回読む
4. `timer_get_frequency()` を読む
5. UART に出す
6. 少しだけ空ループで待つ
7. `timer_get_count()` をもう 1 回読む
8. UART に出す

この章では、
`05` の動作確認用に入れていた `brk` は外す。

今は exception の確認ではなく、
generic timer counter を読めることを確認したいから。

ここで 2 回 count を読む理由は、
`cntpct_el0` が実際に進んでいることを確認したいから。

この章では、

- `count1`
- `frequency`
- `count2`

の順に表示できれば十分。
`count2` が `count1` より大きければ、
counter が進んでいることを見て取れる。

## `src/uart.h` と `src/uart.c`

この章では、
counter の値を表示するために
`uart_put_hex64()` を追加する。

まだ `printf` や `printk` は作らない。
まずは bare metal で
64-bit 値を 16 進で見えるようにするだけで十分だから。

## `CMakeLists.txt`

build 対象に `src/timer.S` を追加する。

この章の実装では、
`src/timer.c` と `src/timer.h` も
source list に含めておく。

## まだやらないこと

この章では次のものはまだ扱わない。

- busy wait
- one-shot timer
- periodic timer
- timer IRQ
- GIC の設定

この章の役割は、
「generic timer の counter を読めることを確認する」
ことだけ。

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

## Expected Result

この章の実装が終わると、
boot message に続いて
generic timer の frequency と current count を
UART に出せるようになるはず。

例えば次のような出力。

```text
myrasos booted on qemu virt.
hello from kernel_main().
count1=0x...
frequency=0x...
count2=0x...
```

値そのものは環境や読み取るタイミングで変わってよい。
まず重要なのは、

- `cntfrq_el0` を読めた
- `cntpct_el0` を読めた
- `count2` が `count1` より大きい

ことを確認できること。
