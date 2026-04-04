# UART Driver

`02_first_boot.md` では、
最小の kernel を起動して UART に文字を出すところまでを扱った。

その時点では、`src/kernel.c` の中に

- UART のレジスタ定義
- MMIO の読み書き
- UART の初期化
- 文字出力
- `kernel_main()`

が全部入っている。

最初の boot を確認するだけならそれで十分だが、
このままだと kernel の流れと device 制御のコードが混ざり続ける。

この章では、UART 周りを `kernel.c` から分離して、
最初の driver として整理する。

## この章のゴール

やりたいことは単純で、
`kernel_main()` から UART のレジスタ詳細を見えなくすること。

最終的には、

- `src/kernel.c` は UART API を呼ぶだけ
- UART の MMIO 制御は別ファイルに置く

という形にしたい。

## 今の問題

今の `src/kernel.c` は、kernel の入口である `kernel_main()` と、
PL011 UART の low-level な実装が同じファイルに入っている。

この状態だと、

- `kernel_main()` の責務が大きく見える
- UART を他の場所から再利用しづらい
- 将来 `panic` や logging を足すときに依存が増える
- MMIO レジスタの詳細が kernel の本筋に混ざる

という問題がある。

`first boot` では問題なかったが、
M1 ではここを整理し始める。

## 分けたいファイル

この章では、次のように責務を分ける想定にする。

- `src/uart.h`
- `src/uart.c`
- `src/kernel.c`

### `src/uart.h`

UART の外向け API を置く。

例えば次のような関数を公開する。

- `uart_init()`
- `uart_putc()`
- `uart_puts()`

ここでは、
「UART を使う側が何を呼べるか」だけを見せる。

### `src/uart.c`

UART の実装を置く。

ここに入るものは、

- PL011 のベースアドレス
- 各レジスタの定義
- MMIO read/write
- UART 初期化処理
- 1 文字、文字列の送信処理

など。

つまり、
ハードウェア依存の詳細はこのファイルに閉じ込める。

## PL011 UART のメモリマップ

この repo では、QEMU `virt` が見せる PL011 UART を使う。
`src/uart.c` では次の base address を前提にしている。

```text
UART0_BASE = 0x09000000
```

MMIO なので、
この base address に register ごとの offset を足して触る。

この章で使う register は次。

| register | address | offset | 用途 |
| --- | --- | --- | --- |
| `UARTDR` | `0x09000000` | `0x00` | 送受信データ |
| `UARTFR` | `0x09000018` | `0x18` | FIFO の状態確認 |
| `UARTIBRD` | `0x09000024` | `0x24` | baud rate の整数部 |
| `UARTFBRD` | `0x09000028` | `0x28` | baud rate の小数部 |
| `UARTLCR_H` | `0x0900002c` | `0x2c` | word length, FIFO など |
| `UARTCR` | `0x09000030` | `0x30` | UART 全体の有効化 |
| `UARTIMSC` | `0x09000038` | `0x38` | interrupt mask |
| `UARTICR` | `0x09000044` | `0x44` | interrupt clear |

`src/uart.c` でやっていることは単純で、
まず `UARTCR` を 0 にして UART を止め、
`UARTICR` で pending な interrupt を消し、
baud rate と line control を設定してから
最後に `UARTCR` で enable している。

文字送信では `UARTFR` の `TXFF` を見て、
送信 FIFO が埋まっていないときだけ `UARTDR` へ 1 文字書く。

この章で重要なのは、
UART driver は「文字を出す API」ではあるが、
実体は「`0x09000000` から始まる MMIO register を触るコード」
だと理解すること。

### `src/kernel.c`

`src/kernel.c` には kernel の流れだけを残したい。

この段階では、

- `uart_init()`
- `uart_puts()`
- 待機ループ

くらいだけが見えていれば十分。

こうしておくと、
`kernel_main()` は「起動後に何をするか」を読む場所になり、
UART の詳細実装を読む場所ではなくなる。

## CMake で必要な変更

UART を別ファイルに切り出したら、
build 対象にもそのファイルを追加する必要がある。

つまり `CMakeLists.txt` では、
`src/start.S` と `src/kernel.c` だけでなく、
`src/uart.c` も `kernel` ターゲットに含めることになる。

## この分離で得られること

一番大きいのは、コードの見通しがよくなること。

- boot の流れは `start.S` と `kernel.c`
- device 制御は `uart.c`

と役割が分かれる。

また、この先

- logging
- panic
- exception の表示
- debug 用メッセージ出力

が必要になっても、
UART 出力を再利用しやすくなる。

## まだやらないこと

この章では、まだ logging 全体までは進まない。

例えば次のようなものは次段階。

- `printf` 風の formatter
- `printk`
- log level
- panic 用の共通出力

まずは UART を driver として分けることを優先する。

## Expected Result

この章の実装が終わっても、
見た目の挙動は変わらないはず。

QEMU 上では引き続き次の文字が出ればよい。

```text
myrasos booted on qemu virt.
hello from kernel_main().
```

変わるのは機能ではなく、コードの置き場所と責務の分け方。
