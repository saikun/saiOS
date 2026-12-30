# 開発環境と手順

## 環境

- Windows 10
- GNU Tools for ARM Embedded Processors 4.8（`arm-none-eabi-gcc` が PATH にあること）
- Python 3.10（ネットワークブート用。追加パッケージは不要）
- Tera Term と USB シリアルアダプタ（FTDI）
- Raspberry Pi 3 Model B+（有線LANで、PCと同じネットワークに接続）
- QEMU 11.2.0（MSYS2 の UCRT64）: `pacman -S mingw-w64-ucrt-x86_64-qemu mingw-w64-ucrt-x86_64-ncurses`
  - `ncurses` がないと `libncursesw6.dll` が見つからず、QEMU は何も表示せずに終了する。

## 普段の流れ（RPi3）

1. `run_netboot.bat` を実行し、開いたままにする。
2. Tera Term でシリアルアダプタの COM ポートを開く（115200bps、8bit、パリティなし、ストップ1bit、フロー制御なし）。
3. リポジトリのルートで `.\build.bat` を実行する。途中にエラーがないか確認する。
4. SDカードを挿さずに、RPi3 の電源を入れ直す。

サーバーは要求のたびにファイルを読むので、ビルド後の再起動は不要。

PC側のアドレスは自動で選ばれる。違うものが選ばれたら `run_netboot.bat --ip <PCのIPアドレス>` で指定する。

## SDカードで起動する場合

FAT32 の起動パーティションに、`rpi3_sd/` の中身すべてと `build/rpi3/kernel7.img` をコピーする。

## QEMU

`run_qemu.bat` を実行する。終了は Ctrl+C。`バッチ ジョブを終了しますか (Y/N)?` と出たら `Y` を入力する。
QEMU は、PATH、`C:\msys64\ucrt64\bin`、`C:\Program Files\qemu` の順に探す。

### RPi3 用カーネルを QEMU で試す

実機に送る前の確認用。`raspi2b` は、周辺回路のアドレスが RPi3 と同じ。`.img` ではなく `.elf` を指定する。

```
qemu-system-arm -M raspi2b -display none -monitor none -serial stdio -kernel build\rpi3\kernel7.elf
```

ファームウェアが動かず UART の FIFO が無効なので、文字を続けて送ると一部が失われる。最終確認は実機で行う。

## ファイアウォール（PCごとに最初の1回）

Python の UDP 受信をブロックする規則があると、RPi3 からの要求が届かない。ブロックは許可より優先されるので、
許可を足すだけでは解決しない。管理者の PowerShell で実行する（Python の場所は環境に合わせる）。

```powershell
$py = "$env:LOCALAPPDATA\Programs\Python\Python310\python.exe"

Get-NetFirewallApplicationFilter | Where-Object Program -eq $py | Get-NetFirewallRule |
  Where-Object { $_.Direction -eq 'Inbound' -and $_.Action -eq 'Block' -and $_.Profile -eq 'Private' -and ($_ | Get-NetFirewallPortFilter).Protocol -eq 'UDP' } |
  Disable-NetFirewallRule

New-NetFirewallRule -DisplayName 'saiOS netboot' -Direction Inbound -Action Allow -Profile Private -Protocol UDP -LocalPort 67,69 -Program $py
```

## ネットワークブートのログの見方

正常なら、`DHCP boot offer sent`、`TFTP sent bootcode.bin`、`start.elf`、`kernel7.img` と進む。

| 症状 | 確認すること |
|---|---|
| `Ready` のまま何も出ない | ファイアウォール、有線LANの接続、PCのアドレス |
| `not found` が多く出る | 任意のファイルを探しているだけなので、多くは正常 |
| `dtb` や `disable-bt.dtbo` が `not found` | `rpi3_sd/` のファイル不足。UART に出力されない原因になりうる |
| `aborted by client` | 後で同じファイルが `sent` になっていれば正常 |
| `kernel7.img` は `sent` だが UART に出ない | 上の `dtb`、配線、通信速度、COM ポートの選択 |
| COM ポートが開けない | Tera Term など、他のプログラムが使用中 |

SDカードなしの起動では緑LEDが点滅しないことがある。LEDだけで起動の成否を判断しない。

## メモについて

`commandmemo.txt` は初期の手作業コマンドの記録で、現在の構成では動かない。ビルドには `build.bat` を使う。
