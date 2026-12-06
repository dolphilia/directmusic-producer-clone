# Band・AudioPath・Scriptの表見出し

2026-11-30。BandのPChannel表、AudioPathのルーティング表、ScriptのVariables表の見出しを、標準Reskia Releaseの専用 `NSView` に移した。Reskiaの塗りとSkParagraphの文字を `ChoiceListPaint` から直接描く。既存の表が列位置、ポインター入力と列幅変更を受け持つ。標準構成の見出しのJUCE `paint` は空とし、これら3面から `ProducerTableHeaderLook` の設定を外した。表セル、スクロールバー、表の入力とアクセシビリティ、子文書のpeer、Reskiaを使わない従来構成の描画は引き継ぐ。[専用ビュー](../../apps/desktop/src/appearance/NativeTableHeader.h) · [描画](../../apps/desktop/src/appearance/ChoiceListPaint.cpp) · [台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

## 候補と素材

先行候補の実行ファイルは `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。見出しを移した最初の展開実行ファイルは `d93aeb5fc98eda91be982b06b2c12534e9783bea3ecd431c6c45cc585bce6c05`、アドホック署名ZIPは `89923ca36adb8b46e59b6ec310e4e193a7046be703319c83e742250a245309e4`。全窓PNGの経路を見直した後の展開実行ファイルは `240a040536df072144f9af929fa74a37f4efe5180d1a46b9eadaadc87ea5ef96`、アドホック署名ZIPは `43a664ae4c01f88a3c45d57a8d8773d7a8c07f728c09780ec8855d5fb84d7493`。両方を空の場所に展開し、arm64・`codesign --verify --deep --strict` と各160 CTestの成功を照合した。従来構成のReleaseも見出しの差分で159 CTestが成功した。展開済みの固定Reskiaライブラリは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。

| 条件 | ProjectのSHA-256 | 開いた文書のSHA-256 |
| --- | --- | --- |
| 日本語900 pt・2× | `BandProject.pro` `b761b6337575f75f3844743f14b20d5e6a7cae7491e7ce5bb71ad47dab0713b6` | `Standalone Band.bnp` `63025f5029e862f2d5c5553a01cdc8c5f7b8061e31d4f58e9f0130a72522bc42` |
| 英語900 pt・2×、狭いBand子窓 | `Band Study.pro` `46632bd96e9e3e3ba46b36b147e2c61c7d4049271887ab89e6eb6b391a45cd3d` | `Segment1.sgp` `3d385c600a9e14cfe74a3997631bfe1278246162b0e227c953d25c6eb044ddcf` |
| 英語1280 pt・2×、AudioPath | `Path Designer Proof.pro` `6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69` | `Path Study.aup` `8f48daa52030adbe46fecdf7e220e1659a89758fbe5452407f015d99ef4874a7` |
| 英語1280 pt・2×、Script | `Script Audition Proof.pro` `ead1ed65c105f12e4eb2d5e29aade2860f3e138e7bc7bfd432c50f5cc368f7e1` | `Scene Controller.spp` `592b0a708c80d313680417528548d833e1853288b624614a5202904b88581e14` |

素材は各起動で別々に複製した。`PRODUCER_APPKIT_WINDOWS=1`、`PRODUCER_APPKIT_RESKIA_FRAME=1`、`PRODUCER_RESKIA_CONTROLS=1`、`PRODUCER_RESKIA_EDITORS=1`、`PRODUCER_RESKIA_TRACE=1` を両候補に適用した。Core Audioの機器列挙が応答しないため、検証時のみ `external-audio-diagnostic/no-hardware.dylib` を注入した。実機の音声出力は最終候補で再試験する。`--open`、`--ui-settings`、`--monitor-probe` と、アプリ内容の撮影には `--snapshot --snapshot-delay-ms 7000` を使用した。設定と複製直後の全入力のハッシュは各試行の `settings.sha256` と `input.sha256` に保存した。

## 通常表示と診断PNG

Treeから各文書を開き、BandのPCh Name、AudioPathのMix Group、ScriptのNameの通常・ホバー・押下・解放を照合した。通常時の表見出しの比較領域で先行との差があったのはBandの39,728画素中2,151、AudioPathの80,064画素中1,562、Scriptの37,400画素中584。領域内の最大RGBチャンネル差が12を超えたのはそれぞれ1,558、1,141、442画素だった。BandのPCh Nameの濃い文字の幅は90→91画素で、文字の左上は1画素ずつ左・上へ移った。Bandはホバー時の塗りでも小差があり、同じ列の背景を押下色とホバー色へ切り替えた。

`Band Study.pro` のTimelineのBands行からBand子窓を開いて左右に整列した。PCh#境界を19 pt右へドラッグし、見出しとセルの移動を両候補で確認した。PChannel 2の無効な行とPChannel 10のRoomを選び、縦スクロール時にPChannel 1の行が204→179 ptへ動き、復帰時に204 ptへ戻ることを確認した。見出しは子窓キャプションの下でクリップされた。AudioPathのMix Group境界を23 pt右へ移動し、Bus・Buffer・Effects Listの移動、2行目の選択とボタンの有効状態を比較した。ScriptのVariablesでCountを選択し、初期化前後の `Set Variable...` の無効・有効を照合した。通常の表示操作の前後で入力ファイルのハッシュは一致した。[狭いBand子窓の比較手順](macos-reskia-band-narrow-integration-2026-11-30.md#900-ptのband子窓)

3面をアプリの全窓PNGで確認した。最初の候補の画面とPNGの同一領域で最大チャンネル差は11、差が12を超えた画素は0だった。ScriptとContainerの `Runtime Set.cop` を整列してContainerを前面にしたとき、最初の候補のPNGで非活性ScriptのName／Value全体が画面と同じ位置に入らなかった。画面に表示中の全子文書から専用見出しを調べるようにし、`240a0405…` の同じ操作で見出しをPNGの正しい位置に採取した。この442×44画素領域でも最大差11、差が12を超えた画素は0だった。更新候補のBand・狭いBand・AudioPath・Scriptの通常時の見出しは最初の候補と画素一致し、列幅・スクロール・選択を再試験した。[全窓PNGの経路](../../apps/desktop/src/Main.cpp)

## 初回失敗からの復旧と保存

`PRODUCER_TABLE_HEADER_SURFACE_FAILURE=initial` で各専用面の初回作成失敗を再現した。ログに面名と `AppKit status` が出て、AppKitの状態表示から専用Reskia面へ戻った。Bandの `failed.png` には `Unavailable` が写った。AudioPathとScriptの撮影は再描画後になり、状態表示はログで照合した。復旧後にBandでPChannel 17の追加を一度取り消し、再度追加して保存し、別プロセスの一覧をEndまで送って17を確認した。AudioPathは2行目を選択してから文書名を `Header Routing` に変更し、Scriptは初期化後の変数ダイアログをEscで閉じ、Source末尾にコメントを追加した。各文書を保存し、別プロセスの通常入口から値を確認した。先行候補と保存結果を `cmp` で照合した。

| 保存結果 | SHA-256 |
| --- | --- |
| PChannel 17を追加したBNP | `baf2e7059ad5cf30e126acd4d480eb46d45bd3db25fc9860ae860bd6f13afe50` |
| 名前を変えたAUP | `a72442974cf45c79f830116ffb50b60e5a76a87ceb5f058913f05c472bd44549` |
| コメントを追加したSPP | `e569e36838ed3cad2552d7a9989f8c05a3c89bd48b350684c702a6588fa786a5` |

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/table-heading-tests/` の `*-ref-normal/`、`*-ref-matrix/`、`*-visible-matrix/`、`variables-visible-inactive/`、`*-native-failure/`、`band-visible-{edit,reopened}/`、`{routing,variables}-visible-{recovery,reopened}/`。同じディレクトリに `compare-matrix.zsh`、`compare-inactive.zsh`、`band-final.zsh`、`edit-recovery-frames.zsh`、`measure.swift`、`compat-ctest.log` を保存した。候補ハッシュと署名・CTestは隣接する `document-table-headings/` と `document-table-headings-visible/` にある。

## 次の操作

`Style Designer Study.pro` のTreeから `Heartland Study.stp` を開く。Patterns表のName、Length、Time Sig、Groove Range、Dest Range、Embellishment、Chord Rhythmを先行候補から採取する。Styleの見出し位置はセル位置と別に定義されているため、狭い子窓でも両方の位置とクリップを比較する。続いて `Path Study.pro` の `EditMap.cdp` のSignpost表で列のベベル、矢印、グループ列とCadence・貼り付けを照合する。[Styleの比較素材](macos-reskia-style-integration-2026-11-29.md#style-settings既定band) · [Signpostの比較素材](macos-reskia-band-narrow-integration-2026-11-30.md#signpost表のcadenceと貼り付け)
