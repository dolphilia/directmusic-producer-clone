# DLS Conditionsの試聴先コンボ

2026-11-30。`DLS Conditions (Audition)` の試聴先の欄を固定Reskiaの専用NSView、候補をAppKitのNSPanelへ移した。選択ID、DLS条件の照会、設定の保存、編集・削除の有効状態は従来の `DlsConditionsToolbar` が扱う。主窓の診断PNGは、同じ専用欄が見えているときにAppKitのビュー階層を採取する。[試聴先の入口](../../apps/desktop/src/appearance/DlsConditionsToolbar.cpp) · [全窓PNGの入口](../../apps/desktop/src/Main.cpp)

| 候補・素材 | SHA-256 |
| --- | --- |
| 旧欄・一覧の展開実行ファイル | `1f7489a6c7049fe93282d4be67eed8ca6e3d532c3122e81eb95dcc6a96e08e6b` |
| 専用欄・一覧の展開実行ファイル | `ede696e5d2b3999bfd56d34416327f8db97324700ea9a7c581b5554053eac3c7` |
| 同候補のアドホック署名ZIP | `823ef5ebeed9db8b388d7c02e656a2621bcbd68bdd0de4089bf0d64e0a1e9eb7` |
| 同梱 `libreskia.dylib` | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `S3 Study.pro` | `a7fc6e9acbd3e6b7436051fe76b83928824a9f9e78aae90a7732feb524ec50af` |
| `S3 Collection.dlp` | `b43830ac490eeae3fa07346ead20012e33b83b4fa2e7d3f216ed3688d4fac105` |

標準Releaseの160 CTestとReskiaなしの比較構成の159 CTestが成功した。ZIPを空の場所へ展開し、arm64と `codesign --verify --deep --strict` を確認した。候補ごとに同じ素材の別作業コピーを `--open`、`--ui-settings`、`--monitor-probe` で開き、AppKit窓・外枠とReskiaのControls／Editorsを有効にした。起動設定で `DLS Conditions (Audition)` を表示した。起動時の設定とProject一式のハッシュは各試行の `settings.sha256` と `input.sha256` に保存した。Core Audioの機器照会は再試行でも12秒で応答しなかったため、両候補の画面・条件判定・固定範囲WAVには機器列挙を省く同じ診断用ライブラリを使用した。[旧欄と一覧の採取](macos-juce-retirement-vertical-playback-combo-2026-11-30.md#dls試聴先の再開用比較) · [先行の実機試聴](macos-reskia-bookmark-transport-integration-2026-11-29.md#dls試聴先)

## 操作、保存、画素

- `Fixture 44.1k` で一覧を開いてEsc。再表示して上矢印とReturnでMac Software Synthesizerを確定し、編集と削除が無効になることを確認した。候補行の右端から `Fixture 44.1k` に戻すと両ボタンが有効になった。Escと確定後はいずれも元の欄にAXフォーカスが戻った。新候補のAXExpandedは一覧を開くと `true`、閉じると `false`。旧候補は `Combo list items`、新候補は専用AppKitパネルの `Classic choice list` をログに記録した。
- 内蔵試聴先のままSave Projectし、別プロセスで内蔵試聴先と編集・削除の無効が復元された。保存時・別起動時とも `Fixture 44.1k` の44100 HzとLevel 2は設定に残り、Projectと参照ファイルは全バイト一致した。
- 英語1280 ptと日本語900 ptの1×／2×で通常操作を照合した。2×で欄198×19 ptと一覧198×28 ptは先行候補と同じ座標・寸法。欄の文字幅119物理pxと一覧の英語の内蔵試聴先228物理pxは一致し、日本語の内蔵試聴先は260→264物理pxだった。上端が最大1物理px動き、主に文字の輪郭が変わった。変更画素は欄588／15,048、英語の一覧1,915／22,176、日本語の一覧2,587／22,176。候補行と当たり判定の幅、他のツールバーに対する前後関係は一致した。

## 診断PNG、作成失敗、DLS条件

TransportとBookmarksを隠し、子文書を閉じてTreeを浮動化した。差分前の診断PNGは1280×760 px。新候補の2560×1520 pxのPNGで欄を撮影し、画面との同じ198×19 ptに対する最大RGBチャンネル差は1だった。`PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_SURFACE_FAILURE=initial` を使い、AppKitの状態表示と復旧後の確定を照合した。同一画面の2×→1×→2×では、初回の切替で欄と開いている一覧、2回目で開き直した一覧が旧Reskiaフレームを保持し、再描画後に同じ候補行から内蔵と `Fixture 44.1k` を確定できた。試験後の選択と設定は `Fixture 44.1k`。

両候補でTreeから `S3 Collection.dlp` → Conditional Collection → Instruments → Conditional Instrumentを開いた。`Fixture 44.1k` では条件不成立1件、機器列挙を省いた内蔵試聴先では解決不能1件、両試行の設定に追加した `Fixture 48k` では適合1件だった。通常起動の実機の内蔵出力、同じ鍵盤での無音と発音、物理ディスプレイ間の移動は再試験する。通常のTransport素材のオフライン書き出しは `0–3072` tickで両候補が全バイト一致した。48 kHzは96,000フレーム、SHA-256 `8da8fdef8987653a78423e9ca6e3835d492227c55cdebb70b5283dae86bd7824`。44.1 kHzは88,200フレーム、SHA-256 `845f87ba3c1290658bfca137750918ed462e0fe3161f5671f7cc4b57e8301f4b`。[条件付きDLSの範囲WAVの基準](reconstruction-r7-dls-transport-2026-11-12.md)

外部証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/` の `dls-target.zsh`、`dls-checked-*`、`dls-target-pixels.txt`、`dls-snapshot-*`、`dls-native-failure/`、`dls-scale-failure-final/`、`dls-condition-*`、`dls-offline-*`。ビルド・署名は同じ作業ルートの `dls-target-list-native/`。追加・編集ダイアログのDLS support、文字入力と警告の退役は後続の共用部品に引き継ぐ。[対象の台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

## Transition Optionsの再開用比較

候補 `ede696e5…` で `Count Study.pro`（`e80b914e25e99d99ddefef4e7da7806fa2647c4aaa4363e2124011c657102440`）を開き、TransportのTransitionボタンを右クリックした。英語1280 pt・2×で `Use Segment's Default` のチェックを外したときのPerformance Boundaryの有効化、一覧のEscを採取した。Align to BeatでTransition SegmentとTransition Patternは無効になり、Beatで再び有効になった。`Six Eight.sgp: Six Eight` を右端クリックで選び、Transition Patternの `None` の一覧をEscで閉じた。親をOKで閉じて右クリックから開き直すと、Beatと `Six Eight.sgp: Six Eight` が保持された。試行前後のProjectと参照素材は全バイト一致した。`transition-combos-baseline/` にAX、一覧行ごとの座標、画像と実行ログがあり、手順は `transition-choices.zsh`。[Transition Optionsの先行試験](macos-reskia-bookmark-transport-integration-2026-11-29.md#transport-options)
