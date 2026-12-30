# ハードウェア

RPi3 の GPIO は **3.3V 専用**。5V の信号を入れると壊れるおそれがある。配線は電源を切って行う。

## UART（PCとの接続）

| RPi3 | USBシリアルアダプタ |
|---|---|
| 6番（GND） | GND |
| 8番（GPIO14 / TXD） | RX |
| 10番（GPIO15 / RXD） | TX（3.3V であること） |

アダプタの 5V は RPi3 につながない。

RPi3 の PL011 は標準では Bluetooth につながっている。`config.txt` の `dtoverlay=disable-bt` で GPIO14/15 に
切り替えており、これには `bcm2710-rpi-3-b-plus.dtb` と `overlays/disable-bt.dtbo` が必要。

## RPi3 のアドレス

ペリフェラルの先頭は `0x3F000000`。

| 機能 | アドレス | 使用状況 |
|---|---|---|
| System Timer | `0x3F003000` | 使用中（チャンネル1。0と2は GPU が使う） |
| 割り込みコントローラ | `0x3F00B200` | 使用中 |
| GPIO | `0x3F200000` | 未使用 |
| UART（PL011） | `0x3F201000` | 使用中 |
| SPI0 | `0x3F204000` | 未使用 |

## 外部ディスプレイ（保留）

どちらも未接続で、動作は確認していない。ディスプレイ対応はしばらくスキップ

### 1. SPI 接続の2.0インチTFT

- ラベル: `M65-2.0TFT-BianMa`、2.0 Inch TFT LCD Display with Rotary Encoder EC11, IIC SPI Interface
- 端子: GND, VDD, SCL, SDA, RES, DC, CS, BLK, TRA, TRB, PSH, K0
- 写真では端子が穴だけに見えるため、ピンヘッダのはんだ付けが必要と思われる。
- 制御チップは不明。**ST7789（240×320）と推測**しているが、根拠となる資料はない。

配線案:

| ディスプレイ | RPi3 |
|---|---|
| GND | 20番 |
| VDD | 17番（3.3V）。5V にはつながない |
| SCL | 23番（GPIO11 / SPI0 SCLK） |
| SDA | 19番（GPIO10 / SPI0 MOSI） |
| RES | 18番（GPIO24） |
| DC | 22番（GPIO25） |
| CS | 24番（GPIO8 / SPI0 CE0） |
| BLK | 12番（GPIO18） |
| TRA, TRB, PSH, K0 | 最初はつながない（つまみとボタンと思われる） |

実装案: `src/spi.c`（SPI0 送信）、`src/lcd.c`（初期化と描画）、`src/font.c`（英数字フォント）を追加する。
不具合の調査に必要なので、UART 出力は残す。

### 2. UART 接続と聞いているディスプレイ

- 端子: 5V, TX, RX, GND
- 刻印: `LM2448`、`AiHMJ C2 2445B 6891F5`、ディスプレイの線に `20110073 2603 930A`
- `LM2448` と `20110073` で検索したが、製品は特定できなかった。
- 文字をそのまま表示できるか、専用コマンドが必要か、通信速度はいくつかは不明。

配線案: 5V→2番、GND→6番、RX→8番。TX は 5V を出す可能性があるため、電圧を確認するまでつながない。
