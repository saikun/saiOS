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
| `run_qemu.bat` | QEMU で起動（未実行） |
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
| 出力 | `build/qemu/kernel.bin` | `build/rpi3/kernel7.img` |

機種依存のコードは `#ifdef TARGET_RPI3` で分け、**両方のビルドを通す**こと。

## 実装時の注意

- 標準ライブラリはリンクしていない。`printf` や `memcpy` などは自作が必要。`libgcc` もリンクしていないので、
  除算などでリンクエラーになることがある。
- `boot.s` は `.bss` をゼロクリアしていない。初期値なしのグローバル変数を使う前に、クリア処理を追加する。
- スタックは `0x8000` から下に伸びる。MMU、キャッシュ、割り込み、例外ベクタは未設定。
- RPi3 ではコア0だけが動き、残りは `hang` で停止する。
- `src/` にファイルを追加したら、`build.bat` の両ターゲットにコンパイル行とリンク対象を追加する。
- `build.bat` はエラーが起きても `Build completed successfully!` と表示する。**途中のエラー出力を必ず確認する。**
- `uart_init()` は空で、RPi3 の UART 設定はファームウェア任せ。`rpi3_sd/` の `dtb`、`overlays/`、
  `fixup.dat`、`config.txt` を減らすと、UART に何も出なくなるおそれがある。

## 進め方

- 調査用のコードは、確認が済んだら削除する。
- 実機の電源操作と目視確認はユーザーが行う。確認してほしいことと、結果ごとの見方を具体的に伝える。
- 状態や手順が変わったら、`docs/` も更新する。
