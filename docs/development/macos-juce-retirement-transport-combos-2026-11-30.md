# TransportのPrimary SegmentとDefault AudioPath

2026-11-30。両コンボを標準macOS Releaseの `useNativeList()` に接続した。閉じた欄を `ClassicComboPaint` の専用NSView、候補一覧を `ClassicChoicePopup` のNSPanelで描く。選択IDと利用可否は既存のTransport、Bookmark、ProjectごとのAudioPath設定が扱う。開いた一覧は候補の更新前に閉じる。Reskiaなしの比較構成と未移行のコンボには従来の経路が残る。[Transportの割当](../../apps/desktop/src/Main.cpp) · [共用部品](../../apps/desktop/src/appearance/ProducerLook.cpp) · [退役計画](../plans/macos-juce-rendering-retirement-plan.md#現在の再開地点)

## 候補と素材

| 比較 | SHA-256 |
| --- | --- |
| 旧表示の展開済みarm64 | `780ad71b1970fdad73df190a13a96cac5407ae1e2cd122a1c781fea36d5a2ce7` |
| Transport欄と一覧を接続した展開済みarm64 | `9eecc7b4b0e0eabc15c7c63e020eaf196ef72b99d3bcc4bee9e34944c1a99d8a` |
| 同候補のアドホック署名ZIP | `c8e9b121d17dd18048c499cc941d8cf1347b44b6c691d0f140fa6d5610a60b94` |
| 同梱 `libreskia.dylib` | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Secondary Slots.pro` | `3d204e53303a8bf434900518caf8a007bda505e3182bd5fa2aee0a9d3bd65010` |
| `Cue B.sgp` | `a93a62fd85b6c8ca7f5b45ea65919855d1f97a15e7c1ccbb2182c949f6b7b270` |
| `Path Designer Proof.pro` | `6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69` |
| `Path Study.aup` | `8f48daa52030adbe46fecdf7e220e1659a89758fbe5452407f015d99ef4874a7` |

Releaseの全160 CTestとReskiaなしの比較構成の全159 CTestが成功した。空の場所に展開し、arm64と `codesign --verify --deep --strict` を確認した。`ClassicComboPaint`、`ClassicChoicePopup`、`ScrollbarPaint` のコンパイル依存と独立ラスタライブラリの未stripシンボルにJUCE参照は0件。製品の移行用ホストとJUCE GUIのリンクは段階6で追跡する。`transport-list-native/` のログにビルドと展開の証拠を保存した。

各候補に別のProjectコピーを用意し、`--open`、`--ui-settings`、`--monitor-probe` から起動した。旧・試験候補とも `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にし、Transport Optionsを表示した。英語1280 ptと日本語900 ptの2×と1×で比較した。実機の `kAudioHardwarePropertyDevices` が12秒で応答しなかったため、以下の画面試験は両候補とも `external-audio-diagnostic/no-hardware.dylib` で音声デバイス列挙を省いた。素材全体のハッシュと設定は各試行の `input.sha256` と `settings.sha256` にある。[旧一覧と配置の採取](macos-juce-retirement-bookmarks-2026-11-30.md#transportの再開用比較)

## 通常操作、保存、別起動

1. `Secondary Slots.pro` のPrimary Segmentを開き、候補のホバーとEscを比較した。`No primary` を右端から選ぶとPrimaryが空になった。再度開いて下矢印2回とReturnで `Cue B.sgp: Cue B` になり、診断値のPrimaryも `Cue B` になった。取消しと確定後のAXフォーカスは元の欄に戻った。展開中と閉鎖後のAXExpandedはそれぞれ `true`、`false`。日本語の未選択項目は「メインなし」。
2. `Prepared Cues` の呼び出しで `Host.sgp: Host` と2枠目 `Toolkit / Chime` を得た。PrimaryをCue Bへ変更し、Bookmarksの `Update Bookmark with Current Settings` から更新してSave Project。両候補の保存Projectは全バイト一致し、SHA-256は `d58fb55974d089ba6081ef09607b4d22c23f5195cf56892b024c1eca517b35dd`。別起動のBookmark呼び出しでCue Bと2枠目のChimeが復元された。欠落試験では別の作業コピーから `Host.sgp` を一時移動した。呼び出し後は未選択のAX値、欄内の欠落表示、Play From Startの無効、Chimeの保持を照合した。残っているCue Bを選んで復帰した。
3. 同ProjectのDefault AudioPathを開いてEscで `Standard Stereo & Reverb` に戻り、右端のクリックで `Standard Mono` を確定した。フォーカスは元の欄に戻った。両候補でProject設定の `preset:3` を読み取り、別起動でも `Standard Mono` を確認した。`Path Designer Proof.pro` ではEscで旧値を保持し、HomeとReturnで先頭の `Path Study.aup` を選んだ。両候補のProject設定のGUIDは `YPDYeJ+KM0KajoIAvk/ZXg==` で一致し、別起動で復元した。AudioPathの変更操作の前後でProjectと参照ファイルは全バイト一致した。
4. `Standard Mono` を復元したProjectのTreeからCue Bを開き、通常のExport Audioで0〜30,720 tickを48 kHz・ステレオ16-bit PCMへ書き出した。両候補とも960,000フレームでWAVが全バイト一致した。SHA-256は `f9fbbf5e9cd04d0c7775720d0f0e8c1e9060829323fcd23f020f8a1d3aef40c2`。Core Audioの通常起動、演奏中の変更と停止後の復帰、音響出力は実機で再試験する。

## 配置、文字幅、画素差

英語1280 pt・2×でPrimaryの欄153×19 ptと一覧153×41 pt、Default AudioPathの欄148×19 ptと一覧148×67 ptは同じ座標と寸法。前面の一覧を右端近くまでクリックして選択でき、閉鎖後は主窓の元の欄にフォーカスが戻る。欠落時のPrimary一覧は両候補とも153×28 ptだった。通常状態の文字の濃い範囲を測ると、Primaryの `Host.sgp: Host` は幅131物理px、Default AudioPathの `Standard Stereo & Reverb` は228物理pxでそれぞれ一致した。日本語の初期値と選択・取消し、1×での同操作のAXと画像を保存した。同じ画面を2×へ戻した。

| 英語2×の通常状態 | 変化画素／比較範囲 | RGB最大チャンネル差が4を超えた画素 |
| --- | ---: | ---: |
| Primaryの閉じた欄 | 746／11,628 | 670 |
| Primaryの一覧 | 2,086／25,092 | 1,895 |
| AudioPathの閉じた欄 | 984／11,248 | 872 |
| AudioPathの一覧 | 5,038／39,664 | 4,476 |

一覧の各行の文字幅は一致した。閉じたPrimaryと一覧の文字は比較元より上端が最大1物理px上にあり、輪郭に差がある。英語2×の計測は `initial-text-bounds.txt` と `initial-pixels.txt` に保存した。旧候補では `Combo list items`、新候補でこの2項目だけを開いたログでは `Classic choice list: dedicated Reskia NSView in AppKit panel` を2回観測した。新候補の試行には `Combo list items` の記録がなかった。

## 強制失敗と診断PNG

各一覧の初回作成を別の起動で `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` により失敗させた。NSPanelの `Choices unavailable` と復旧後の一覧を採取し、同じ一覧の右端からCue BとStandard Monoを選んだ。閉じた欄は `PRODUCER_COMBO_SURFACE_FAILURE=initial` の実行でAppKit状態表示と再描画のログを採取し、復旧後の選択と標準プリセットの設定保存、2560×1520 pxの全窓診断PNGを確認した。

## 診断経路と倍率変更の再試験

更新候補の展開実行ファイルは `74bdca5fd8cde61b6a2ff00f15d78938902af7c2e58d2039028d55b2dc0037c4`、アドホック署名ZIPは `9c769c90ab11388da2f2c63078405489f0c5f402c4844f1cda8c6f7afcd027b2`。空の場所へ展開し署名とarm64を照合した。Releaseの全160 CTestと比較構成の全159 CTestが成功した。ログとハッシュは `transport-list-native-snapshot/` にある。

子文書を閉じてTreeのグリップを主窓中央へドラッグし、Treeを浮動化した。差分前の全窓PNGは1280×760 pxで両欄の矩形が空だった。TransportまたはBookmarksの専用欄が主窓に表示されているときにAppKitのスクリーンキャプチャを選ぶよう変更した。差分後は同じ状態で2560×1520 px。比較するため画面上のツールチップをマウス移動で閉じた。Primary、Default AudioPath、Bookmarksの3欄とも実画面とPNGの同一範囲でRGB最大差は1だった。`float-empty-before/`、`float-empty-after-clean/`、`floating-snapshot-clean-pixels.txt` に画像、窓座標、AXと計測を保存した。浮動Tree自体は独立窓で、主窓PNGの対象はドック側である。

`SequenceView` の強制リサイズを、論理寸法の変更に加え、倍率変更でバッファを作り直す場合にも適用した。実機の同一画面を2×→1×→2×と変え、Primaryの一覧を開いたまま2×→1×、AudioPathの一覧を開いたまま1×→2×を実行した。最初の切替で閉じた欄6件とPrimary一覧、次の切替でAudioPath一覧が前のReskiaフレームを保持した。再描画後にCue BとStandard Monoを右端から確定し、元の欄へのAXフォーカスと `preset:3` の保存を確認した。各一覧の初回失敗と閉じた欄の初回失敗、回復後の操作と診断PNGを更新候補でも再試験した。`scale-failure-final/` と `snapshot-popup/`、`snapshot-face/` に操作前後の画像を保存した。

更新候補で英語2×のBookmark更新・保存・別起動を再試験し、同じProjectのSHA-256 `d58fb55974d089ba6081ef09607b4d22c23f5195cf56892b024c1eca517b35dd` とCue B／Standard Monoの復元を得た。共用のBookmarksの開閉、更新・保存とUndo／Redoも再試験した。倍率変更時の強制失敗判定は複数の専用ビューが使うため、ほかの面の同一画面の倍率往復と、物理ディスプレイ間の移動は製品全体の試験に引き継ぐ。

外部証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/`。`run.zsh`、`matrix-status.txt`、`followup-status.txt`、各試行の `*.ax`、`*.focused`、画像・フレーム・ログと保存先を参照する。候補変更後の再開は正本のTransport欄に対応する。[対象の台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

## 次のコンボの比較元

更新候補 `74bdca5f…` で `Vertical Integration.pro`（`44fbbd02c3e0c9da78a108816b5e84401a44c4c09a8278740fea28904383e07b`）のTreeから `00 Integrated Segment.sgp`（`53026e01d96981ea223283761fb2f72033f8b8a7c2fe2b176eee131f768ec015`）を開いた。英語1280 pt・2×のStandardツールバーで横表示時の無効、縦表示時のKeyboard Follow、一覧のEsc、下矢印とReturnによるPage Turn、一覧右端からKeyboard Followへの復帰を採取した。欄は `317,78,108,19` pt、一覧は `317,97,108,28` pt。モニターの `verticalPlaybackPages` は `false` → `true` → `false` と変わり、Project一式は試験前後で全バイト一致した。採取と再実行は `vertical-playback-old/`、`vertical-playback.zsh` にある。[縦Timelineの素材と先行試験](macos-juce-retirement-vertical-timeline-2026-11-30.md)
