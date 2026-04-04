# Generic Timer IRQ

`06_generic_timer_counter.md` では、
AArch64 generic timer の counter を読めることを確認した。

ただ、その段階では
「counter が見えている」だけで、
まだ hardware timer として使えてはいない。

timer らしい次の段階は、
一定時間後に interrupt が入るように設定して、
既に作ってある IRQ の入口へ実際に入ること。

この章では、
generic timer を one-shot で設定して
timer IRQ を受けるところまでを扱う。

## この章のゴール

この章の最小ゴールは次の 4 つ。

- generic timer を一定時間後に発火するよう設定できる
- timer IRQ が EL1 の IRQ vector に入る
- timer IRQ だと分かるメッセージを UART に出せる
- IRQ を受けたあと、そのまま止められる

最初の版では、
周期 tick や scheduler 用の timer までは進まない。
まずは 1 回だけ IRQ が飛べば十分。

## 追加、編集するファイル

この章では、次のファイルを使うのが自然。

- `src/timer.h`
- `src/timer.c`
- `src/timer.S`
- `src/gic.h`
- `src/gic.c`
- `src/exception.h`
- `src/exception.S`
- `src/exception.c`
- `src/kernel.c`
- `CMakeLists.txt`

この章で新しく必要になるのは、
generic timer の設定だけではない。
IRQ を CPU に届けるための GIC 設定も最小限必要になる。

## generic timer 側でやること

counter を読むだけなら
`cntfrq_el0` と `cntpct_el0` だけで足りた。

この章ではそれに加えて、
少なくとも次の register を使うことになる。

- `cntp_tval_el0`
- `cntp_ctl_el0`

### `cntp_tval_el0`

「今から何 tick 後に発火するか」を入れる register。

例えば、
`cntfrq_el0` から 1 ms あたりの tick 数を求めて、
その値をここへ書けば
一定時間後に timer event を起こせる。

### `cntp_ctl_el0`

timer の enable や mask を制御する register。

最初の版では、

- timer を有効化する
- 必要なら IRQ 後に止める

くらいできれば十分。

## GIC 側でやること

generic timer が発火しても、
それだけでは IRQ は handler に届かない。

QEMU `virt` の `gic-version=2` では、
GIC distributor と CPU interface を有効化して、
timer IRQ を通す必要がある。

この章では、
まず EL1 physical timer の IRQ が 1 回届けばよい。
最小構成としては次をやることになる。

- GIC distributor を有効化する
- GIC CPU interface を有効化する
- timer 用の PPI を有効化する
- CPU 側の IRQ mask を外す

最初から GIC 全体を抽象化しすぎる必要はない。
timer IRQ を 1 本通す最小実装で十分。

この repo では、
EL1 physical timer の IRQ 番号を `30` として扱う。
これは GIC の `INTID` で、
「IRQ vector に入った」ことを表す `vector_id` とは別物。

また今の実装では、
timer PPI 30 を `Group0` に置いている。
そのため `GICD_CTLR` と `GICC_CTLR` も
`Group0` を有効化する最小設定にしている。

## GICv2 のメモリマップ

この章では、
generic timer 自体は system register で設定する。
一方、IRQ を CPU に届ける GICv2 は MMIO で触る。

QEMU `virt` を `gic-version=2` で起動したとき、
この repo では次の base address を前提に進める。

```text
GICD_BASE = 0x08000000
GICC_BASE = 0x08010000
```

- `GICD_BASE`
  - Distributor
  - interrupt 全体の enable や各 IRQ の enable を持つ
- `GICC_BASE`
  - CPU interface
  - 今この CPU が IRQ を受けてよいか、
    どの IRQ を受けたか、
    処理完了をどう返すかを持つ

この章で最初に使う register は次で十分。

| block | register | address | offset | 用途 |
| --- | --- | --- | --- | --- |
| Distributor | `GICD_CTLR` | `0x08000000` | `0x000` | Distributor 全体の有効化 |
| Distributor | `GICD_IGROUPR0` | `0x08000080` | `0x080` | Group 設定 |
| Distributor | `GICD_ISENABLER0` | `0x08000100` | `0x100` | IRQ enable |
| CPU interface | `GICC_CTLR` | `0x08010000` | `0x0000` | CPU interface の有効化 |
| CPU interface | `GICC_PMR` | `0x08010004` | `0x0004` | priority mask |
| CPU interface | `GICC_IAR` | `0x0801000c` | `0x000c` | acknowledge した IRQ 番号を読む |
| CPU interface | `GICC_EOIR` | `0x08010010` | `0x0010` | end of interrupt を返す |

最小版では、
EL1 physical timer の PPI を 1 本通せばよい。
そのためにやることは次の順番になる。

1. `GICD_IGROUPR0` で timer 用 PPI 30 を `Group0` に置く
2. `GICD_ISENABLER0` で timer 用の PPI を有効化する
3. `GICC_PMR` で受ける優先度範囲を決める
4. `GICD_CTLR` と `GICC_CTLR` で `Group0` を有効化する
5. IRQ 発生後に `GICC_IAR` を読み、最後に `GICC_EOIR` へ返す

ここで大事なのは、
generic timer の「何 tick 後に発火するか」は GIC ではなく timer register 側にあること。
GICv2 は、その event を IRQ として CPU に配送する役だけを持つ。

## `src/timer.h`

timer の外向け API を置く。

この章では例えば次のような API が自然。

- `timer_init()`
- `timer_arm_msec(uint64_t msec)`
- `timer_handle_irq()`

`timer_init()` は、
必要なら timer 側の初期状態を作るために使う。

`timer_arm_msec()` は、
何 ms 後に timer を発火させるかを設定する入口。

`timer_handle_irq()` は、
IRQ に入ったあとで timer を止めたり、
UART へメッセージを出したりする場所になる。

## `src/timer.S`

assembly 側では、
generic timer の system register を読む、または書く処理を置く。

この章では例えば次のようなものが入る。

- `cntfrq_el0` を読む
- `cntpct_el0` を読む
- `cntp_tval_el0` に書く
- `cntp_ctl_el0` に書く

system register を触る処理は、
このファイルにまとめた方が流れを追いやすい。

## `src/timer.c`

この章の中心になるのはこのファイル。

ここでは例えば次のことをやる。

- `cntfrq_el0` を使って ms を tick に変換する
- `cntp_tval_el0` に比較値を書く
- `cntp_ctl_el0` で timer を有効化する
- IRQ 後に timer を mask して止める

最初の版では、
1 回だけ発火する one-shot timer にすれば十分。

## `src/gic.h` と `src/gic.c`

GIC の最小設定をここに置く。

この章では、
外部 device 全般を扱う driver にする必要はない。
まずは timer IRQ 1 本を通すための初期化だけでよい。

例えば役割は次のようになる。

- timer PPI 30 を `Group0` に置く
- GIC distributor の enable
- GIC CPU interface の enable
- timer IRQ 用 PPI の enable

この先 UART IRQ や他の割り込みへ進むときにも、
ここを起点に増やしていける。

## `src/exception.c`

`05` では、
exception の種類と register を表示するところまでを作った。

この章では IRQ に入ったときに、
timer 側の handler へ処理を渡せるようにする。

最初の版では、

- `current_el_spx_irq` に入った
- timer IRQ を処理した
- `gic_ack_irq() -> gic_irq_id() -> timer_handle_irq() -> gic_end_irq()`
  の流れで処理できた

と分かる形になれば十分。

まだ nested interrupt や IRQ からの本格復帰までは要らない。

## `src/exception.S`

この章では、
IRQ を受け取る前提を作るために
CPU 側の IRQ mask も外す必要がある。

そのため `src/exception.S` に
`irq_enable()` を追加して、

```asm
msr daifclr, #2
```

で IRQ mask を clear する。

GIC と timer を設定しても、
CPU 側で IRQ を mask したままだと
vector table の IRQ 入口には入れない。

## `src/kernel.c`

`kernel_main()` 側では、
UART 初期化のあとで timer IRQ を動かす準備をする。

順番としては例えば次のようになる。

1. `uart_init()`
2. `exception_init()`
3. GIC を初期化する
4. timer を初期化する
5. `irq_enable()` で CPU 側の IRQ mask を外す
6. `timer_arm_msec(...)` で one-shot timer を設定する
7. `timer armed` を出す
8. IRQ を待つ

この章では、
main loop で忙しく回り続ける必要はない。
IRQ が来るまで待てれば十分。

## `CMakeLists.txt`

この章では、
timer と GIC の source file を build 対象へ追加する。

つまり少なくとも次が必要になる。

- `src/timer.c`
- `src/timer.h`
- `src/timer.S`
- `src/gic.c`
- `src/gic.h`

## まだやらないこと

この章では次のものはまだ扱わない。

- periodic timer tick
- scheduler 用 preemption
- sleep API
- user mode との連携
- 外部 device IRQ 全般
- nested interrupt

この章の役割は、
「generic timer を使って IRQ を 1 回受ける」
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
boot message のあとに
timer を設定したことと、
その timer IRQ を受けたことを
UART に出せるようになるはず。

例えば次のような出力。

```text
myrasos booted on qemu virt.
hello from kernel_main().
timer armed.
exception: current_el_spx_irq
timer irq
```

表示の細部は後で変わってよい。
まず重要なのは、

- timer を arm できた
- synchronous exception ではなく IRQ に入った
- timer IRQ を自分の handler で受けられた
- `gic_ack_irq()` が spurious ではなく
  timer 用 `INTID 30` を返した

ことを確認できること。

今の実装例では
`timer_arm_msec(10000)` を使っているので、
`timer armed.` のあと
およそ 10 秒後に `timer irq` が出る。
