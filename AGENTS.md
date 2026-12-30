# saiOS: LLMエージェント向けガイド

Raspberry Pi 3 Model B+ と QEMU で動く、32bit ARM のベアメタル自作OS。C とアセンブリで書く。
会話は日本語、コード内のコメントは英語。

作業の前に、必要なものを読むこと。

- [docs/goals.md](docs/goals.md): やりたいこと、現在の状態、今後の候補
- [docs/development.md](docs/development.md): 環境、ビルド、起動、トラブル対応
- [docs/hardware.md](docs/hardware.md): 配線、アドレス、外部ディスプレイの調査結果
- `docs/private/learner.md`: ユーザーの理解度。Git 管理外なので、あれば読む。**内容をコミットや公開文書に転記しない**

## 構成

| パス | 内容 |
|---|---|
| `src/` | カーネルのソース |
| `linker/` | リンカスクリプト（`qemu.ld`, `rpi3.ld`） |
| `build.bat` | 両ターゲットをビルド |
| `run_netboot.bat`, `tools/netboot.py` | RPi3 のネットワークブート用サーバー（ProxyDHCP + TFTP） |
| `run_qemu.bat` | QEMU で起動 |
| `rpi3_sd/` | RPi3 に渡すファームウェアと `config.txt`。ビルド成果物ではない |
| `build/` | ビルド成果物。Git 管理外 |

## ターゲットの違い

| | QEMU | RPi3 |
|---|---|---|
| マシン | `versatilepb` | Raspberry Pi 3 Model B+ |
| `-mcpu` | `arm926ej-s` | `cortex-a7`（32bit で動かすため） |
| マクロ | `TARGET_QEMU` | `TARGET_RPI3` |
| ロードアドレス | `0x10000` | `0x8000` |
| UART（PL011） | `0x101f1000` | `0x3F201000` |
| 割り込みコントローラ | PL190 VIC（`intc_pl190.c`） | BCM2837（`intc_bcm2837.c`） |
| UART の割り込み番号 | 12 | 57 |
| タイマー（どちらも 1MHz） | SP804（`timer_sp804.c`） | System Timer（`timer_bcm2837.c`） |
| タイマーの割り込み番号 | 4 | 1 |
| 例外ベクタ | アドレス 0 にコピー | `VBAR` で指定 |
| 出力 | `build/qemu/kernel.bin` | `build/rpi3/kernel7.img` |

機種依存のアドレスと番号は `src/platform.h` に置く。小さな違いは `#ifdef TARGET_RPI3` で分け、
割り込みコントローラやタイマーのように実装が大きく違うものは、共通のヘッダー（`intc.h`、`timer.h`）と機種別の `.c` に分ける。
**両方のビルドを通す**こと。

## 実装時の注意

- 標準ライブラリはリンクしていない。`printf` や `memcpy` などは自作が必要。`libgcc` もリンクしていないので、
  除算などでリンクエラーになることがある。
- SVC モードのスタックは `0x8000`、IRQ モードのスタックは `0x4000` から下に伸びる。シェル以外のタスクは、
  `task.c` の配列をスタックに使う（1タスク 4KB、あふれの検出なし）。
- 最初の 1MB はスタックとカーネル用で、超えるとリンクエラーになる。続く 15MB は `page_alloc()` が 4KB 単位で配る。
- MMU は有効、データキャッシュは無効。使う RAM と周辺回路は、仮想アドレス＝物理アドレスで割り当てる。それ以外に触るとデータアボートになるので、
  新しい範囲を使うときは `platform.h` の `RAM_END` や `DEVICE_START`、`DEVICE_END` を見直す。
- ページテーブルの形式は ARMv5（QEMU）と ARMv7（RPi3）で一部違う。変更後は TLB の無効化が必要（`mmu.c`）。
- 割り込みハンドラは IRQ 禁止のまま動く（多重割り込みなし）。`irq_register()` で登録し、処理は短くする。
- タスク切り替えは、起動時は協調的（`task.h`）。`task_yield()` を呼ぶまで他のタスクは動かないので、待つループの中では必ず呼ぶ。
  割り込みハンドラからは呼ばない。
- `task_set_preemptive(1)` の間は、タイマー割り込みの出口（`vectors.s` の `preempt`）でも100msごとに切り替わる。
  複数のタスクが使う変数や機器は、`irq_save()` と `irq_restore()` で短く守る。
  長くなる処理や、タスクだけが使う変数は、ロック（`lock.h`）で守る。ロックは割り込みハンドラでは使えない。
- QEMU は分岐のない短い命令列の途中では割り込まない。競合のテストで問題が出なくても、実機で安全とは限らない。
- IRQ 以外の例外は、種類とアドレス（データアボートでは、アクセス先と原因も）を UART に表示して停止する（`exception_fatal()`）。
- RPi3 ではコア0だけが動き、残りは `hang` で停止する。
- `src/` にファイルを追加したら、`build.bat` の両ターゲットにコンパイル行とリンク対象を追加する。
- `build.bat` はエラーが起きても `Build completed successfully!` と表示する。**途中のエラー出力を必ず確認する。**
- `uart_init()` は、RPi3 では受信割り込みだけを設定する。通信速度などの設定はファームウェア任せ。`rpi3_sd/` の `dtb`、`overlays/`、
  `fixup.dat`、`config.txt` を減らすと、UART に何も出なくなるおそれがある。

## 進め方

- 調査用のコードは、確認が済んだら削除する。
- 実機の電源操作と目視確認はユーザーが行う。確認してほしいことと、結果ごとの見方を具体的に伝える。
- 状態や手順が変わったら、`docs/` も更新する。
- 動作確認は手順と期待値を共有してお願いすること
- コミット準備ができたらコミットメッセージを生成する。