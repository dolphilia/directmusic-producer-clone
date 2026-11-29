# UTMでWindows 98の標準UIを観測する

2026-11-29（JST）。DirectMusic Producerの画面を構成する部品のうち、Win32標準の描画と操作を個別に調べるための環境。原版の配置、独自の描画、編集時の挙動は、該当する原版調査を参照する。[参照基準](../reference/directmusic-producer-macos-baseline.md) · [UTMのXP原版環境](original-producer-utm-xp-2026-11-23.md)

## VMと媒体

UTMの一覧で **Windows 98 SE - UI Reference** を選ぶ。保存先は外部作業ディスクの `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-ui-reference/`。

| 項目 | 設定 |
| --- | --- |
| ホスト | Apple Silicon、macOS 15.8.3、UTM 5.0.8 |
| ゲスト | 英語版Windows 98 Second Edition 4.10.2222 |
| システム | QEMU x86エミュレーション、`i386`、i440FX＋PIIX（`pc`）、既定CPU 1コア、128 MiB、BIOS、ACPI無効 |
| 機器 | IDE 2 GiBディスク、読み取り専用のIDE CD、Cirrus Logic 5446 PCI、PS/2 |
| 表示 | 800×600 px、True Color 24-bit、96 DPI、ComCtl32 5.80.2614 |
| 接続 | ネットワークカード、共有フォルダー、クリップボード共有、USB、音声は無効 |
| UUID | `1229C944-9F1E-46CB-8F52-4A994004EA39` |

英語版ISOは利用者が用意した `Windows 98 Second Edition.iso`。SHA-256は `2adfb46df8a9c7bbd2f67bff07461cc2f9d9ec8e01f0e112cb044c9e3e62f607`。ISO9660のボリューム名は `WIN98 SE`。El Toritoの1.44 MiB起動イメージを作業コピーへ取り出し、`CONFIG.SYS` をHIMEMとIDE CD-ROM用のOAKCDROM、`AUTOEXEC.BAT` をCDにD:を割り当てるMSCDEXに絞った。元の起動メニューは追加SCSIドライバーの走査後にDOSプロンプトへ進まなかった。作業用フロッピーの最初のメニューで `Boot from CD-ROM` を選ぶとDOSが起動し、IDE CDがD:に見える。[UTMのClassic Windowsガイド](https://docs.getutm.app/guides/classic-windows/)

新規の仮想ディスクを `FDISK` で単一のアクティブなFAT32区画にし、再起動後に `FORMAT C: /U /V:WIN98` で初期化した。セットアップファイルはゲストの `C:\WIN98` へコピーした。そこから `SETUP.EXE /P I` を起動し、インストール先は `C:\WINDOWS`、構成はTypical、コンピューター名は `WIN98-UI`、地域はJapanを選択した。起動ディスクの新規作成はスキップした。

最初の再起動では、Pentium II／Cirrus VGA構成で一度黒画面に止まった。内蔵ディスクからのログ付き起動でも、`BOOTLOG.TXT` の末尾は `InitDone = TSRQuery` だった。起動フロッピーを外し、CPUを既定、ディスプレイを標準VGA、QEMUのACPIを無効にした構成で、ディスク検査後にUser InformationとLicense Agreementまで進んだ。表示名は `ui reference`、会社名は空欄。セットアップファイルはゲストの `C:\WIN98` に保持し、IDE CDには見本のISOを挿入した。

利用者がライセンスを確認してキーを入力した後、ハードウェア検出、東京のタイムゾーン、Plug and Play Monitorの導入を完了した。初回の最終設定後は起動画面で進まなくなったため、仮想ディスクの控えを取り、同じ構成で電源を入れ直した。Windows 98 SEのデスクトップを確認し、読み取り専用CDの `D:\WIN32UI.EXE` を起動した。CDのEXEをデスクトップにコピーし、**Win32 UI Reference** からも開くことを確認した。

## Windows 98 SE上での確認

標準VGAでの初回表示は640×480 px、4-bit、96 DPI。見本の見出しにWindows `4.10.2222` とComCtl32 `5.80.2614` が表示された。Treeの展開とコンテキストメニュー、入力欄とスピンの無効表示、Propertiesの2タブとApply後の値、OpenとColorの共通ダイアログ、MDI子窓2枚のTileを操作した。トラックバーの値を38から39へ変更すると、同じ値がスクロールバー、進捗表示、ステータスバーに反映された。Colorでは初期色の選択を確定し、RGB 0・128・128を確認した。

標準VGAでの動作を保存後、仮想ディスクと設定の控えを取ってCirrus VGAに変更した。ゲストはWindows 98付属のCirrus Logic 5446 PCIドライバーを導入した。800×600 pxと24-bitを確定し、見本の24-bit表示、PropertiesのOptionsページ、MDIのTileを再確認した。画面は外部作業領域の `evidence/windows-98-se-win32-ui-reference.png`、`evidence/windows-98-se-properties.png`、`evidence/windows-98-se-mdi-tile.png` に採取した。

最後にゲストのShut Downの後、FATのクリーン終了ビットを確認し、UTMで停止・起動した。800×600 px、24-bit、96 DPIを維持し、デスクトップの **Win32 UI Reference** から再び見本を開いた。再起動後の画面は `evidence/windows-98-se-win32-ui-reference-relaunch.png`。

ゲスト内の再起動が起動画面で止まった回では、仮想ディスクへの書き込みがないことを確認してから、UTMで停止・起動するとデスクトップへ進んだ。通常の終了はゲストの **Shut Down** を使う。ACPI無効のため黒画面でUTMが稼働表示を続ける場合は、ゲストがディスクを閉じた後にUTMで停止する。

## 見本のビルド確認

同じ固定ツールチェーンで2回ビルドし、EXEのバイト一致を確認した。PE32 GUI、x86、OSおよびサブシステムのバージョン欄は4.0。静的に照合した依存DLLはComCtl32、ComDlg32、User32、Gdi32、Kernel32の5つ。ISOをmacOS上で読み取り専用マウントし、ISO内のEXEとビルド出力の一致を確認した。デスクトップへコピーしたEXEも同じSHA-256 `daa9d3f682b55197356e104fe92deacf11a978bb36a936b3a6cbc87a060214e3` だった。CrossOverの専用ボトルで見本を起動し、Treeの右クリックメニュー、PropertiesのText／OptionsタブとApplyの有効化、ファイルを開くダイアログ、MDI子窓2枚の表示を確認した。

## 保存して比較するもの

UTMで専用VMを起動し、デスクトップの **Win32 UI Reference** を開く。別のゲストに移す場合は、[Win32 Control Reference](../../tools/win32-ui-reference/README.md) の `artifact/win32-ui-reference.iso` 相当をIDE CDに挿入して `WIN32UI.EXE` を開く。コントロールの描画と操作にはゲストの標準APIを使う。コントロールの文言は英語で、保存しているのは実行中のサンプル値だけ。Windowsの言語と配色、DPI、ComCtl32の版、対象状態、UTMの表示倍率を画面と一緒に記録する。ComCtl32は同じOSでもInternet Explorer等の更新で版が変わり得る。[Microsoftの標準コントロール一覧](https://learn.microsoft.com/en-us/windows/win32/controls/individual-control-info) · [ComCtl32の版](https://learn.microsoft.com/en-us/windows/win32/controls/common-control-versions)

| 見本 | Producer側の照合先 |
| --- | --- |
| Tree viewの展開、選択、フォーカス | [Project Treeの展開とドック](../../legacy/windows/docs/analysis/original-gui/ui-01-project-tree-docking.md) |
| ToolbarとStatus bar、MDI子窓 | [Toolbarの配置](../../legacy/windows/docs/analysis/original-gui/ui-01-toolbar-docking.md) · [本体メニュー](../../legacy/windows/docs/analysis/original-gui/ui-01-main-menus.md) |
| タブ、入力、スピン、フォーカス、無効 | [Segment Propertiesのページとスピン](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md) · [Tab順](../../legacy/windows/docs/analysis/original-gui/seg-10-info-keyboard.md) |
| 列見出し、行選択、スクロール | [AudioPath Designerの一覧](../../legacy/windows/docs/analysis/original-gui/ui-08-audiopath-designer.md) |
| 共通ファイルダイアログ | [別名保存の手順](../../legacy/windows/docs/analysis/original-gui/seg-13-save-as-close.md) |

Treeのドック、Toolbarの浮動、Timelineのグリッド、ピアノロール、エディター固有のコントロールはProducerの観測記録を基準にする。Windows 98の見本は標準部品の状態やOSの描画を照合するときに参照する。


## ドックとメニューの見本

C++版の `DockableToolbar` は持ち手、上段・下段への固定、浮動窓、ドロップの目印を持つ。`ProjectTreeDockHandle` はProject Treeの固定と浮動を切り替える。表示メニューは各ツールバー、Tree、Status Barの状態を反映する。比較箇所は[本体の実装](../../apps/desktop/src/Main.cpp)、[原版Toolbarの配置](../../legacy/windows/docs/analysis/original-gui/ui-01-toolbar-docking.md)、[原版Treeの配置](../../legacy/windows/docs/analysis/original-gui/ui-01-project-tree-docking.md)、[原版Viewメニュー](../../legacy/windows/docs/analysis/original-gui/ui-01-view-toolbars.md)。

| 照合項目 | Windows 98向け見本 |
| --- | --- |
| ツールバーとグリップ | WindowsのToolbar、標準画像、押下・チェック・無効のボタン。グリップから上下段または浮動窓へ移動 |
| ツリーと見出し | 同じTreeウィンドウを移し、展開と選択を保持。左右固定、浮動、浮動タイトルから再固定 |
| メニュー | Win32のメニューバー、チェック・選択・無効表示、区切り。Viewで表示を切り替え、Dockで配置を戻す |
| 浮動窓 | Windowsのツールウィンドウのキャプションと閉じるボタン。ドラッグ中は点線で候補を表示 |

Win32のRebarにはバンド内の移動とサイズ変更がある。見本のドック位置とウィンドウ化はドラッグ終了時に決め、標準のツールウィンドウへ同じToolbar／Treeを移す。複数ツールバーを並べる場合の折り返しや、原版固有のTreeドック幅の限界はProducerの各観測記録を参照する。[MicrosoftのRebar資料](https://learn.microsoft.com/en-us/windows/win32/controls/rebar-controls) · [Win32メニュー関数](https://learn.microsoft.com/en-us/windows/win32/menurc/menu-functions)

Windows 98 SEの800×600、24-bit、96 DPIで、QEMUのPS/2マウス入力を使って次を確認した。

- 持ち手から作業領域へツールバーを移し、点線の表示、ドロップ後の浮動窓、タイトルから下段への再固定を確認した。本体の外でも浮動化し、×で閉じるとViewのチェックが外れた。
- 展開と選択があるLibraryを左側から浮動化し、タイトルから右側へ再固定した。Viewで非表示、再表示すると、右位置と展開を維持した。ドラッグ中にEscを押すと右位置のまま取り消した。
- 採取画像は外部作業領域の `evidence/dock-v2-toolbar-preview.png`、`dock-v2-toolbar-floated.png`、`dock-v2-tree-floated.png`、`dock-v2-tree-right-view-checked.png`、`dock-v2-float-close-unchecked.png`。拡張版のISOは `docking-artifact/win32-ui-reference.iso`。ゲストのデスクトップのEXEを更新し、停止中にビルド出力とのバイト一致を確認した。UTMの停止・起動後に同じアイコンから **Docking...** と **View** を開いた。EXEのSHA-256は `6a3afdb3a207c8992753c63a8b9f4325972e29f5ca57be56ded47a256a4998b6`。


## DirectMusic Producer 5.3.0.900の起動試験

別VM **Windows 98 SE - Producer Trial** を同じWindows 98 SEの停止中のディスクから複製した。原版とランタイムは読み取り専用ISOで渡した。使用した `DMUSProd.exe` のSHA-256は `fad2eec4d5dacd3bfd67694ea63ca169517902b73e30d283998cf7726e41c011`。既存のXP原版環境とWin32見本のVMはそれぞれ独立している。

1. 資料同梱の `D:\SETUP\SETUP.EXE` を起動した。標準状態ではDirectX 9が必要という通知で中断した。
2. 利用者がDirectX 9.0cの追加ライセンスを確認した後、MicrosoftのApril 2006再頒布パッケージから展開した `DXSETUP.EXE` で導入した。再起動はUTMの停止・起動で進めた。パッケージのSHA-256は `dd8c3d401efe4561b67bd88475201b2f62f43cd23e4acc947bb34a659fa74952`。[Microsoftの再頒布パッケージ資料](https://learn.microsoft.com/en-us/windows/win32/dxtecharts/directx-setup-for-game-developers)
3. 原版セットアップを再起動し、InstallShieldの既定先 `C:\Program Files\Microsoft DirectMusic Producer` へ導入した。オプションのDemo Contentインストーラーは省略した。ゲストを終了してUTMで停止し、読み取り専用で内蔵ディスクを照合した。インストール後のEXEは上記のSHA-256と一致し、ファイル版は `5.3.0.900`。
4. 初回起動ではConductorの初期化エラーが出た。警告を閉じるとメイン画面とQuickStartのTreeは開いた。DxDiagはDirectX 9.0c `4.09.0000.0904` を表示し、Soundにデバイスが見つからないと報告した。UTM側で `sb16` は既に接続していた。
5. Control Panelの **Add New Hardware** で非PnP機器の選択に進み、**Sound, video and game controllers** の **Creative** からSound Blaster 16互換機器を選んだ。Windows 98同梱のドライバーを導入してゲストを終了し、UTMを停止・起動した。DxDiagで **SoundBlaster 16 Direct Sound Driver [220]**、`SB16.VXD` `4.37.0000.1998`、既定のデバイス、および問題なしの表示を確認した。
6. 原版を立ち上げ直すと、初回の警告を出さずにTransport、Synth Status、Microsoft Synthesizerが表示された。試験用に `C:\DMPTEST\QuickStart\` へコピーした `QuickStart.pro` を展開し、`DemoStyle.stp` のStyle DesignerでPatternA、PatternB、PatternC、PatternEndingの一覧を確認した。Viewのチェック付きメニューも採取した。

| 原版試験の採取画面 | 外部作業領域の `evidence/` にあるファイル |
| --- | --- |
| 初回のConductor警告とサウンド未認識 | `producer-trial-first-launch.png`、`producer-trial-dxdiag-no-sound.png` |
| SB16認識と警告なしの再起動 | `producer-trial-dxdiag-sound-detected.png`、`producer-trial-native-relaunch.png` |
| Style DesignerとViewのチェック | `producer-trial-style-designer.png`、`producer-trial-native-view-menu.png` |

原版試験の最終画面は800×600 px、High Color 16-bit。音の出力と聴取はこの起動試験の範囲外。
