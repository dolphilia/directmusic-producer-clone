# macOSでDirectMusic Producer原版を動かす計画

2026-11-21（JST）。このMac上でMicrosoftのDirectX 9向けDirectMusic Producer 5.3.0.900を起動し、同梱プロジェクトの編集・保存・再読込と音声再生を確認する。検証を通過した環境は、後から同じ構成で起動し、原版の画面や挙動を採取できる状態にする。[調査メモと取得済み資料](../development/original-producer-macos-research-2026-11-21.md) · [原版観測の参照基準](../reference/directmusic-producer-macos-baseline.md)

2026-11-23に[UTMのWindows XP SP3環境](../development/original-producer-utm-xp-2026-11-23.md)で利用者が原版の正常起動と発音を確認した。原版の動的比較にはこの環境を使う。2026-11-22のCrossOverでの編集・別起動と音声試行は[当時の実施記録](../development/original-producer-macos-runtime-2026-11-22.md)を参照する。

## 実施順序

| 段階 | 作業 | 完了条件 |
| --- | --- | --- |
| 1. 配布物の確定 | 取得済みの配布物、静的展開、同梱QuickStartを使用する。 | **静的確認済み。** 2ミラーの配布物が過去のハッシュと一致し、本体を含む116ファイルを照合した。実行に渡すコピーも再照合する。 |
| 2. 実行環境の準備 | 利用可能なWindows XP SP3 x86媒体またはゲストがあれば、既設UTMを優先する。媒体を確保できない間はWine 11系の入手・起動条件を確認する。 | OSまたはWineの版が記録され、32ビットアプリの試験起動とテスト音の出力を確認できる。 |
| 3. セットアップと起動 | 新規のVMまたはWine prefix／ボトルでインストールし、本体を通常起動する。失敗した段階に応じて、下記の手順で再試行または経路を切り替える。 | 配布物由来の本体で編集画面が開き、Project Tree、Segment Editor、Transportを操作できる。 |
| 4. 機能の受入 | QuickStartで編集・別起動後の再読込・発音を確認し、新規Projectも作成する。 | 下記の受入表に沿って画面・保存物・音声の証拠が揃う。 |
| 5. 運用手順の保存 | 採用した環境、起動入口、保存先、既知の制約と復元方法を実施記録に残す。 | Mac側から手順どおりに再起動し、保存した作業コピーを再演奏できる。 |

## 環境の準備と経路の切替

### Windows XP x86をUTMで実行

1. 手元の利用可能な媒体またはゲストを確認し、エディション、SP、アーキテクチャとISOのSHA-256またはゲストの出自を記録する。新規ならUTMの **Emulate** とClassic Windowsガイドを使い、x86対応のマシンでXP SP3 x86を起動する。ソフトウェアエミュレーションのため、ゲストの応答と音声の途切れを確認する。[UTMのClassic Windowsガイド](https://docs.getutm.app/guides/classic-windows/)
2. XPはオフラインにし、共有フォルダーと共有クリップボードを外す。照合済みのセットアップ一式は読み取り専用のISO等で渡す。ゲストに認識される音声デバイスを選び、Windowsのテスト音と`dxdiag`で音声デバイス・DirectXの状態を確認する。セットアップ前の状態をスナップショットまたは停止時のVM複製として保存する。[UTMの音声設定](https://docs.getutm.app/settings-qemu/devices/sound/) · [UTMのスナップショット](https://docs.getutm.app/advanced/snapshots/)
3. `Essentials/DirectMusic Producer/`一式をゲスト内へコピーし、同ディレクトリの`Setup.exe`から導入する。現在のXPで観測したNTVDM不正命令で止まる場合は、[復旧ISOと`INSTALL-XP.CMD`](../development/original-producer-utm-xp-2026-11-23.md#導入と音声の復旧)で無改変の32ビット本体と編集用モジュールを配置・登録する。`DMUSProd.exe`のハッシュを確認して起動し、インストーラーと本体の結果を記録する。

### Wine 11系またはCrossOverを使う場合

1. Wineは調査メモ記載のGcenx `11.0_1`を候補とし、配布元、ハッシュ、macOSでの署名判定とGStreamer.frameworkの要件を確認する。Homebrewのcaskは調査日時点で無効。候補ビルドや依存物をMacで使用できない場合は、入手済みのCrossOver、利用可能な試用、またはVMの経路に移る。CrossOverを使う場合はアプリ版、エンジン版、ボトル設定を控える。[Wineの配布](https://github.com/Gcenx/macOS_Wine_builds/releases/tag/11.0_1) · [CrossOver Macガイド](https://support.codeweavers.com/en_US/crossover-mac-user-guide)
2. Win32を実行できる専用の新規prefix／ボトルを作る。Wine 11の新WoW64では`WINEPREFIX`に専用の絶対パスを指定し、既定の64ビットprefixを使う。`wine --version`、`wineboot`、`winecfg`の音声テスト、`wine 'C:\windows\syswow64\notepad.exe'`で初期状態を確認する。CrossOverは専用ボトルを使い、`Setup.exe`を未登録アプリのインストーラーに指定する。初期状態を複製できるようにする。ミラー由来の実行物をホストのファイルやネットワークから隔離する必要がある試行にはVMを使う。[Wine 11.0のWoW64案内](https://raw.githubusercontent.com/wine-mirror/wine/wine-11.0/ANNOUNCE.md) · [CrossOver Macガイド](https://support.codeweavers.com/en_US/crossover-mac-user-guide)
3. 静的展開済みの16ビット`Setup.exe`を、セットアップ一式のある作業ディレクトリから実行する。起動しない場合はエラーと実ファイル形式を記録し、32ビット本体の動作は次節の登録復元またはx86ゲストで確認する。セットアップと本体が動いて音が出ない場合は、まずWineのテスト音と出力先、Producerの出力ポート、DirectMusicの初期化、ロードされたランタイムDLLを調べる。既定構成を記録し、根拠のある場合に限って別コピーでWinetricksの`directmusic`等を1つずつ試し、同じファイルで再試験する。[WinetricksのDLL一覧](https://github.com/Winetricks/winetricks/blob/master/files/verbs/dlls.txt)

### セットアップだけが進まない場合

- XP媒体がなく、Wineでも進まない場合は、Microsoftの公式ISOとライセンスでUTMのWindows 11 Arm64ゲストを候補にする。ISOのSHA-256を照合し、Arm64ゲスト上で32ビット本体を試す。16ビットセットアップが実行できないときは、旧Windowsの限定登録を調べ、以下の登録復元をゲスト内で試す。[公式ISO](https://www.microsoft.com/en-us/software-download/windows11arm64) · [UTMのWindows 11ガイド](https://docs.getutm.app/guides/windows/)
- 登録復元では、旧Windowsのファイル配置・Producer専用の登録キー・コンポーネント一覧を照合する。展開したx86 DLL／OCX、MFCとFlexGridの依存関係を確認し、使い捨てのprefix／ゲスト内で対象を絞って32ビットCOM登録を試す。登録の成否、実際に読まれたDLLのパス・版・ハッシュを記録する。旧レジストリの絶対パスとユーザーSIDは試行環境に合わせて読み替える。最初の試験にはハッシュ照合済みの無改変本体を使う。[旧Windowsの登録と配置](../../legacy/windows/docs/analysis/reference-environment.md) · [COMクラス台帳](../../legacy/windows/docs/analysis/com-classes.csv)
- `Components`エラーはコンポーネントの登録・依存関係を再確認する。既知のレジストリ更新警告は文面を記録し、OKで編集画面まで到達するか確認する。エラーが続く場合はセットアップ初期状態へ戻して根拠のある変更を試し、改善がなければ別経路を使う。[旧Windowsの起動警告](../../legacy/windows/docs/analysis/producer-startup-dialog.md)

## 受入と証拠

| 項目 | 受入条件 | 記録する証拠 |
| --- | --- | --- |
| 本体起動 | 本体のファイルバージョンとハッシュを照合し、編集画面とProject Tree、Transportを操作できる。 | メイン画面とAbout、起動入口、実行パスとハッシュ、出た警告、セットアップ経路 |
| 基本編集・永続化 | 同梱QuickStart一式をコピーし、フォルダー名`QuickStart`を保って`QuickStart.pro`を開く。`heartland.sgp`の先頭テンポ112から137 BPMへの変更を保存し、Producer終了後の再起動で137 BPMを確認する。別の空Projectを作成・保存・再読込する。 | 変更前後と別起動の画面、作業コピーのパス、保存物のハッシュ。[旧Windowsの同じ操作](../../legacy/windows/docs/analysis/tempo-integration.md) |
| 発音 | `heartland`でPlay／Stopを行い、再生中にMac側の出力で発音し、停止後に止まることを確認する。再起動後も同じ条件で再演奏できる。 | 出力先とゲスト音声デバイス、発音・停止時の聴取結果。録音を取れた場合は対象経路、WAVとハッシュを追加し、生成・出力・聴取を個別に記録する。 |
| 日常の再起動 | 採用環境から2回目の起動と保存物の再演奏ができる。 | GUIの起動入口または実行コマンド、作業ディレクトリ、VM／prefixの版と保存場所、復元方法 |

起動・編集まで通り音声が未確認の場合は、GUI観測に使えた範囲を記録し、動作環境の受入は発音確認まで継続する。CHM Help、物理MIDIやFarmの試聴は必要に応じて追加検証する。

## 作業領域と引継ぎ

実行用の作業コピー、VMまたはprefix、試行ログは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/` を基本とする。CrossOverなどが維持するボトルの実体は実際の配置を記録する。外部ディスクを使わない場合は `local/original-producer-macos-runtime/` を使う。マウント先・空き容量・書込みを確認し、完成した大容量の証拠は既存の外部ディスク運用に従って保管する。[外部ディスクの運用](../development/external-storage.md)

`docs/development/`の実施記録に、日時、方式、OS／Wineの版とアーキテクチャ、セットアップ経路、変更、各受入項目の結果、証拠パスを残す。配布物、プロダクトキー、VM本体、prefix／ボトルは作業領域で管理する。原版から追加資料を採った場合は、未改変本体の版・ハッシュ、ゲストまたはWineの版、画面倍率、入力資料を記し、採取条件を添えて現行WGUI計画へ参照を渡す。[WGUIの現行計画](macos-windows-gui-followup-9ceedcdd-plan.md)
