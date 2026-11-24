# DirectMusic Producer原版をmacOSで動かすための調査メモ

2026-11-21（JST）。対象はMicrosoftのDirectX 9向けDirectMusic Producer 5.3.0.900。このMacで配布物の取得と静的展開を確認した。Wine・Windows VMの導入と、Producerのセットアップ・起動・再生は[導入計画](../plans/original-producer-macos-runtime-plan.md)の実施段階で確認する。

## 入手元と照合結果

| 入手元 | このMacからの結果 |
| --- | --- |
| [Microsoftの旧配布URL](https://download.microsoft.com/download/c/d/d/cdd61e5e-dd4d-4c5f-8f8f-d2b0edb61746/dx90_directmusicproducer.exe) | HEADでHTTP 404 |
| [Somnolescentの保存コピー](https://w2krepo.somnolescent.net/Audio/dx90_directmusicproducer.exe) | HTTPSでHTTP 200、GETで33,139,712 bytes |
| [rajko.infoの保存コピー](https://files.rajko.info/dx90_directmusicproducer.exe) | HTTPSでHTTP 200、GETで33,139,712 bytes |

2ファイルは`cmp`で一致し、SHA-256は両方とも`087b43e9efc43915fdbd3352c1144a69a7f3a728e088b187f823b6b293839d6f`。2026-10-02のWindows取得記録と一致する。同記録のAuthenticode検査では配布物と本体が`NotSigned`だった。今回の照合で確認できたのは、2つの保存コピーが過去の取得物と同じバイト列であること。配布元の署名による真正性と無害性は未確認。配布物内の説明はDirectX 9 releaseと記載しているため、対象の識別には本体のファイルバージョンとハッシュを使う。[Windows取得記録](../../legacy/windows/docs/acquisition-2026-10-02.md) · [取得時のファイル台帳](../../legacy/windows/docs/acquisition-manifest.json)

採取先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-research-2026-11-21.SEmCII/`。`somnolescent.exe`、`rajko.exe`、各HTTPヘッダー、`SHA256SUMS`、静的展開結果を保存した。ハッシュ一覧はこのディレクトリをカレントにして `shasum -a 256 -c SHA256SUMS` で再照合できる。[外部ディスクの運用](external-storage.md)

## 配布物の構造と実行時の依存関係

| 対象 | このMacでの静的確認 |
| --- | --- |
| `dx90_directmusicproducer.exe` → `Essentials.exe` | 外側はx86 PE32のMicrosoft Cabinet自己解凍書庫。`cabextract` 1.11で`Essentials.exe`を取り出した。内側はx86 PE32の自己解凍EXEで、Python `zipfile` で237エントリのCRCを確認した。 |
| `Essentials/DirectMusic Producer/Setup.exe` | `file`でWindows 3.x向けNE形式。59,904 bytes、SHA-256 `feb61b7f007c8857ca8ae3a2b9d951bae0a52218cba8896291c14ccc9a77593e`。同じフォルダーの`_ISDEL.EXE`と`_SETUP.DLL`にもNEヘッダーがある。 |
| `data1.cab` → `DMUSProd.exe` | InstallShield CAB。旧記録と同じソースハッシュのunshield 1.6.2を作業領域でビルドし、展開した116ファイルすべてを旧台帳のパス・サイズ・SHA-256と照合した。 |
| `DMUSProd.exe`とサンプル | 本体はx86 PE32、518,144 bytes。バージョンリソースに`5.3.0000000.900 built by: DIRECTX`、SHA-256は`fad2eec4d5dacd3bfd67694ea63ca169517902b73e30d283998cf7726e41c011`。編集用DLL／OCX 33個、`dmusprod.chm`、`QuickStart.pro`と`heartland.sgp`、Farmのサンプルが揃う。 |

再展開は `cabextract -F Essentials.exe <配布物>`、`zipfile`で`Essentials/DirectMusic Producer/`のセットアップ一式を展開、`unshield -d <展開先> x <data1.cab>`の順。`Setup.exe`のあるフォルダーを保つ。展開されたCAB内のファイルグループは、インストール済み環境が使う配置とCOM登録を復元するための材料になる。[unshield 1.6.2のソース](https://github.com/twogood/unshield/tree/1.6.2) · [旧環境の配置と登録](../../legacy/windows/docs/analysis/reference-environment.md)

- 同梱READMEはDirectX 9世代のDirectMusicとIE 6以降を前提に挙げ、既存Producerをセットアップが自動でアンインストールすると明記する。`dmusprod.txt`もDirectMusic要件を明記する。IE要件が現れる機能と互換層での代替可否は実行時に確認する。June 2010ランタイムの公式配布は追加ライブラリ用で、OSのDirectXランタイムはそのまま使う。2026-11-22にWinetricksの実装を照合し、`directmusic` verbのDLL取得元はFebruary 2010再頒布パッケージの`dxnt.cab`、`gmdls` verbの取得元はApril 2006再頒布パッケージの`DirectX.cab`と確認した。[MicrosoftのJune 2010配布説明](https://www.microsoft.com/en-us/download/details.aspx?id=8109) · [照合したWinetricksの実装](https://github.com/Winetricks/winetricks/blob/f3890f670867b5ffbc3938726db45c0f7d16c8ba/src/winetricks)
- 本体の静的インポートには`MFC42.DLL`、`msvcrt.dll`、Win32、OLEがある。編集コンポーネントのCOM登録、DirectMusicの初期化、DirectSound経由の出力を確認する必要がある。旧Windowsでは、登録不足によるComponentsエラーと、通常ユーザーでの起動時レジストリ更新警告を別々に観測した。限定登録後にQuickStartの編集と保存を実行している。別のGUI調査で使った起動時修正版には独自のハッシュがあるため、今回の最初の起動試験は配布物由来の本体で行う。[旧統合試験](../../legacy/windows/docs/analysis/tempo-integration.md) · [起動警告の記録](../../legacy/windows/docs/analysis/producer-startup-dialog.md) · [原版GUIの採取条件](../../legacy/windows/docs/analysis/original-gui/pilot.md)

## このMacの条件

| 項目 | 実測 |
| --- | --- |
| ホスト | MacBook Pro（`MacBookPro18,1`）、Apple M1 Pro、16 GiB、macOS 15.6.1（24G90）、`arm64` |
| Rosetta | インストールレシートあり。`arch -x86_64 /usr/bin/true`は終了0。x86_64のmacOSバイナリを実行できることを確認した。 |
| 互換層 | Homebrewあり。PATHと通常のアプリ配置ではWine／CrossOverを確認できなかった。 |
| VM | `/Applications/UTM.app` 5.0.8、HomebrewのQEMU 10.1.0。`qemu-system-i386 -accel help`は`tcg`、`-audio driver=help`は`coreaudio`と`wav`を含む。Producerに使えるWindows媒体またはゲストは、リポジトリのローカル資料と外部作業領域で確認できなかった。 |
| 保存先 | 内蔵は約296 GiB空き。作業用RTL9210B-CGはAPFS、約564 GiB空き。保管用CT2000X8は約1.7 TiB空き。 |

## 実行経路の比較

| 経路 | 候補にする理由 | 実行前に解消する点・未検証事項 |
| --- | --- | --- |
| UTM／QEMUでWindows XP SP3 x86 | 32ビットWindowsのゲストで16ビットのセットアップと32ビット本体を同じ環境で試せる。UTMとQEMUは既設。サポート終了済みのゲストはオフラインで使う。 | 利用可能なインストール媒体・ライセンスとゲストの音声ドライバー。Apple Siliconでx86全体をエミュレートするため、音切れや操作遅延も測る。[UTMのClassic Windowsガイド](https://docs.getutm.app/guides/classic-windows/) · [UTMの音声設定](https://docs.getutm.app/settings-qemu/devices/sound/) · [MicrosoftのXPライフサイクル](https://learn.microsoft.com/lifecycle/products/windows-xp) |
| Wine 11系のmacOSビルド＋Rosetta | Wine 11.0のリリースノートに新WoW64での16ビット対応、既定の64ビットprefixとDirectMusicの更新が記載されている。Gcenxの`11.0_1`が版を固定できる候補。 | Homebrewは`wine-stable`と依存する`gstreamer-runtime`のcaskをGatekeeperの判定で無効化。Gcenxの配布とGStreamer.frameworkの入手・署名判定、選んだmacOSビルド上で16ビットNEが動くか、ProducerのCOM・編集・発音は要確認。[Wine 11.0リリースノート](https://raw.githubusercontent.com/wine-mirror/wine/wine-11.0/ANNOUNCE.md) · [Gcenxの配布](https://github.com/Gcenx/macOS_Wine_builds/releases/tag/11.0_1) · [HomebrewのWine cask定義](https://github.com/Homebrew/homebrew-cask/blob/main/Casks/w/wine-stable.rb) · [GStreamer caskの状態](https://formulae.brew.sh/api/cask/gstreamer-runtime.json) |
| CrossOver Mac | CodeWeaversのWineベースの選択肢。Apple Silicon対応で、専用ボトルを作成できる。14日間の試用がある。 | 試用の入手フォームは氏名とメールアドレスを求める。使うエンジンの版、16ビットセットアップと32ビット本体・音声の動作を確認する。継続使用にはライセンスが必要。[CrossOver Macガイド](https://support.codeweavers.com/en_US/crossover-mac-user-guide) · [試用の公式案内](https://www.codeweavers.com/crossover/download) |
| UTMでWindows 11 Arm64 | MicrosoftがArm64 ISOと検証用ハッシュを公開している。x86アプリはWindows側で変換され、同じMacでArm64ゲストを仮想化できる。 | 16ビットx86用NTVDMがない。特定のInstallShield向けに存在するx64 Windowsの代替処理がこのArm環境・配布物で働くかは未確認。32ビット本体の登録・DirectMusic・音声の互換性も実測が要る。[公式ISO](https://www.microsoft.com/en-us/software-download/windows11arm64) · [Armのアプリ変換](https://learn.microsoft.com/en-us/windows/arm/apps-on-arm-x86-emulation) · [16ビットの制約](https://learn.microsoft.com/en-us/windows/compatibility/ntvdm-and-16-bit-app-support) · [旧セットアップの代替処理](https://learn.microsoft.com/en-us/windows/win32/winprog64/application-installation) |

Gcenxの`wine-stable-11.0_1-osx64.tar.xz`の配布メタデータは185,303,032 bytes、SHA-256 `b50dc50ec7f41d58b115a6b685d4d1315ba3c797bd3aa0f49213f2703cb82388`。GitHub Releases APIとHomebrewのcaskメタデータで一致した。Wineのアーカイブ自体の取得・検査は導入時に行う。[配布メタデータ](https://api.github.com/repos/Gcenx/macOS_Wine_builds/releases/tags/11.0_1) · [Homebrewのcaskメタデータ](https://formulae.brew.sh/api/cask/wine-stable.json)
