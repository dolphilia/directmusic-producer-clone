# UTM上のWindows XPをDirectMusic Producer原版の比較に使う

2026-11-23（JST）。このMacのUTM上でDirectMusic Producer 5.3.0.900を導入した。仮想サウンドデバイスを `sb16` から `usb-audio` に変更後、利用者が `DMUSProd.exe` の正常起動と発音を確認した。このVMをmacOS版の画面・操作・再生を比較する際の原版実行環境として使う。[原版観測の参照基準](../reference/directmusic-producer-macos-baseline.md) · [現行WGUI計画](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#2-比較条件と記録)

## 起動と構成

UTMの一覧から **Windows** を開き、XP内の **`C:\DMP\DMUSProd.exe`** を起動する。ゲスト停止時はMacのターミナルからも起動できる。UUIDはこのMacの登録済みVMに対応する。

```sh
/Applications/UTM.app/Contents/MacOS/utmctl start B4F41DC1-5F28-43FC-8207-DD7E63ECA9F5
```

| 項目 | 2026-11-23に照合した構成 |
| --- | --- |
| ホスト | Apple M1 Pro、macOS 15.6.1（24G90）、UTM 5.0.8 |
| ゲスト | Windows XP Professional SP3 日本語版 x86、DirectX 9.0c（4.09.0000.0904） |
| システム | QEMUエミュレーション、`i386`、i440FX＋PIIX（`pc`）、BIOS起動、CPU既定値・コア数自動・強制マルチコア無効、RAM 1024 MiB |
| 機器 | IDE内蔵ディスクとIDE CD、`cirrus-vga`、PS/2コントローラー、USB 2.0、仮想音声 `usb-audio`、物理USB共有無効 |
| VM本体 | `~/Library/Containers/com.utmapp.UTM/Data/Documents/Windows.utm` |
| 設定の控え | 作業領域の `evidence/utm-xp-2026-11-23/config.plist` と `config.sha256`。稼働VMの設定とバイト一致を確認した |
| 共有設定 | 記録時はネットワークShared、WebDAVとクリップボード共有が設定上有効。原版比較用の複製は[導入計画](../plans/original-producer-macos-runtime-plan.md#windows-xp-x86をutmで実行)に沿って、ネットワークと共有を無効にし、読み取り専用ISOで素材を渡す |

作業領域は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/`。VMの状態確認には `utmctl list` または `utmctl status` を使う。[UTMのコマンドライン](https://docs.getutm.app/scripting/scripting/)

## 導入と音声の復旧

1. 元の配布物では `C:\Setup\Setup.exe` の起動時に16ビットWindowsサブシステムが「NTVDM CPU は不正命令を検出しました」と報告した。旧InstallShieldのセットアップを中止し、展開済みの原版を使った。
2. 新規XPへ再導入するときは、UTMのCDドライブに `downloads/dmp-xp-recovery.iso` を挿入し、XPの管理者アカウントでCD `DMPXP` の `INSTALL-XP.CMD` を実行する。コマンドは `C:\DMP` と `C:\DMPWork\QuickStart` にコピーし、XPの `regsvr32` でDLL／OCX 34個を登録する。停止箇所は `%TEMP%\DMP-XP-Install.log` に出る。両方の配置先が未作成のゲストで実行する。
3. `sb16` の試行ではConductorがDirectMusic performanceの初期化に失敗し、それに依存するStyle Designerなど9部品も起動時に警告を出した。QuickStartのTreeは開いたが `DemoStyle.stp` の編集画面は開かなかった。ゲストの `dxdiag` はMicrosoft Synthesizerと `GM.DLS` を表示し、サウンドタブでは「サウンド カードが見つかりませんでした」と報告した。
4. XPを停止して、UTMの「サウンド」でカードを `usb-audio` に差し替える。診断時は `dxdiag` の「サウンド」でデバイスとDirectSound、「ミュージック」でMicrosoft SynthesizerのDirectMusicを順に確認する。変更後の原版起動と発音は利用者が確認した。[MicrosoftのUSB Audioドライバー資料](https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/usb-audio-class-system-driver--usbaudio-sys-) · [DirectMusicの音声出力](https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/synthesizers-and-wave-sinks)

| 照合したホスト上のファイル | SHA-256 |
| --- | --- |
| `utm-input/Producer/DMUSProd.exe`（復旧ISO内の本体と一致） | `fad2eec4d5dacd3bfd67694ea63ca169517902b73e30d283998cf7726e41c011` |
| `downloads/dmp-xp-recovery.iso` | `91abfb0154035312dced337261a4d701e3672caf6ce96d6b24188ba83e5b571c` |
| `downloads/dmp-utm-input.iso`（元のセットアップ一式） | `253f49dbbf8ae53dd01b392dbc0967a2137374cbc8aab8a24b832323c89fcf5c` |

## 比較の進め方

1. 既存のWGUIケースで確認したい原版の操作と開始状態を決める。QuickStartを使う場合は、`C:\DMPWork\QuickStart` 一式をケース用に複製し、その複製内の `QuickStart.pro` を開く。Style Editorの確認は `DemoStyle.stp`、Transportと試聴は `heartland.sgp` から始める。
2. 原版の版と配布物ハッシュ、ケースの入力、XPの画面解像度・DPI、UTMの表示倍率、音声デバイス、操作前後を記す。保存や試聴を比較する場合は、両環境で同じ初期入力を使い、採取した保存物・音声・画面をケースの実施記録に結び付ける。入力や素材の出自は既存の参照基準に従う。[ケースの進め方](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#4-1ケースの進め方)
3. 今回の利用者確認は起動と発音。音声の再生素材・出力先・停止タイミング、`usb-audio` 変更後のStyle Editor、編集・保存・別起動復元、PCM録音と物理MIDIは、対象ケースで個別に確認する。

### 自動操作時の待ち時間

このMacのUTM上では、x86をソフトウェアでエミュレートするWindows XPの動作はかなり遅い。クリックやキー入力が受け付けられてから、選択、メニュー、ダイアログ、文書ウィンドウが画面に反映されるまでに時間がかかる。

自動操作では、入力を一つずつ送り、各操作の間に十分な待ち時間を取る。画面を取り直して期待した状態への変化と描画の完了を確認してから次に進む。ゲストやProducerの起動、プロジェクトやエディタを開く操作、保存には特に余裕のあるタイムアウトを設ける。時間切れで再試行するときも、先に現在の画面を確認し、処理中の入力の重複や誤操作を防ぐ。

## 保存と復元

macOSを初期化する場合は、現用VMの停止時バックアップとUTM本体をまとめた[開発再開用の復旧一式](macos-clean-install.md#utmでwindows-xpと原版の発音を確認する)を使う。

稼働中のVMでスナップショットの作成を試したところ、QEMUは `State blocked by non-migratable device '0000:00:01.2/1/usb-audio'` を返した。UTMの一覧でスナップショットが作成されていないことと、VMが引き続き稼働していることを確認した。設定の控えと復旧ISOは外部作業領域にある。

XPの通常終了後、UTMで `stopped` を確認し、設定と内蔵ディスクを含む `Windows.utm` 一式を次の場所へ複製した。

```text
/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-23/original-producer-utm-xp/
```

複製の内蔵ディスクは `qemu-img check` でエラーなし。バンドル内4ファイルのSHA-256は停止中のVM本体と一致し、`usb-audio` の設定も含まれる。アーカイブに `SHA256SUMS`、`file-sizes.tsv`、`disk-info.json` を保管した。複製からの起動・発音は未検証。

復元時は、アーカイブのディレクトリで `shasum -a 256 -c SHA256SUMS` を実行する。元の登録VMを復元する場合は、UTMを終了し、既存の `Windows.utm` を別の場所へ退避してから、アーカイブの `Windows.utm` を元の登録パスへコピーする。復元したVMを起動して原版の発音を確認する。導入ISOは外部作業領域の `downloads/` にある。[外部ディスクの運用](external-storage.md)
