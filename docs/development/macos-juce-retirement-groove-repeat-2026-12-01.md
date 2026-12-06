# Groove Level PropertiesのRepeat Pattern

段階2の1bで、Groove Level PropertiesのRepeat Patternを固定Reskiaの `ClassicComboPaint`、SkParagraphと `ClassicChoicePopup` に接続した。既存フォームが欄の配置、値、編集と履歴を受け持つ。標準Releaseでは閉じた欄を専用NSView、6候補の一覧を専用AppKitパネルへ提示する。`--snapshot-alert-choices` は同じ一覧のサーフェスを読む。[フォームと編集処理](../../apps/desktop/src/editors/ProducerProperties.cpp) · [診断の入口](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `cfcb8d92fba80c0a1e9bcafd735c239ca3aa4ed5ff3820bd510dc4f8ea9945c3` |
| 同ZIP | `22b9f68a4f16b79a3b38c5c3e03428dbaea08eabd2761176bab4a50fffd4b21f` |
| 移行候補のarm64実行ファイル | `114e0577331b1637af85909b9dbb73797f7f2ce9f417358ef38e1b5466391cda` |
| 同ZIP | `d70d2e25361ce00f27d4aca48b0e4e92421e3a28c71a5981ccb0376018462ce0` |
| 固定Reskiaライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `S4 Integration.pro` | `9fbdf50b599b3c1fc1ae89fdd6bc462fbc787495766036e289cef99a181b642a` |
| `Embedded.sgp` | `c7357e51ef503ddf87a02d91e8b89cc9cc846910912abc4232116ac8e741d655` |
| 起動設定の原本 | `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15` |

候補ZIPを空の場所に展開し、arm64、アドホック署名、標準Releaseの全160 CTest、Reskia無効の比較構成の全159 CTestを確認した。専用描画の `ClassicComboPaint` と `ClassicChoicePopup_mac` のコンパイル依存にJUCEのヘッダーは0件、未stripの `libproducer_sequence_raster.a` にJUCEの未定義シンボルは0件だった。[候補・署名・標準CTest・コンパイル依存とシンボル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/groove-repeat-native/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-groove-repeat-native-ctest.log>)

アプリ本体の未stripシンボルには `juce::LookAndFeel::createGraphicsContext` などが残る。本体の静的リンクを外す作業は段階6に引き継ぐ。この候補の `otool -L` は動的依存の比較用に保存した。[本体の未stripシンボル抜粋](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/groove-repeat-native/remaining-desktop-gui-symbol-sample-demangled.txt>) · [動的依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/groove-repeat-native/desktop-otool-L.txt>)

## 英語1280 pt・2×の通常操作と保存

候補ごとに同一素材の全7ファイルを別の作業コピーに置き、`--open`、`--ui-settings`、`--monitor-probe` で起動した。画面比較では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を `1` に設定し、音声ハードウェアを開かない試験用ライブラリを使った。Treeで `Embedded.sgp` を開き、Groove Level 80のイベントでF11を押してRepeat Patternを開いた。[通常操作の再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-groove-repeat.py>)

旧・新とも欄は `1132,331,145,17` pt、一覧は `1132,348,147,68` pt。Random (default)、Repeat Same、Sequential from First、Sequential from Random、Shuffle、No Repeatsの順序とクリック領域が一致した。窓の列挙順は手前から一覧、Groove Level Properties、メイン窓だった。閉じた欄は9,860画素中917画素、一覧は39,984画素中4,865画素に差があった。差は文字とフォーカス輪郭にあり、通常色の5候補の文字幅は60〜221画素で旧・新が一致した。AppKitパネルのログと通常表示を採取した。[矩形・保存・画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-report-en2.json>) · [一覧の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-glyph-geometry-en2.txt>)

Escで既定値を維持し、欄へフォーカスが戻った。Shuffleをクリックして確定し、Undoで既定値に戻し、Redoして保存した。別起動後もShuffleとGroove Level 80を表示した。独立RIFF照合で `cmnd` のrepeatだけが0から5へ変わり、tick、小節と拍、コマンド、Groove Level 80と範囲0を保った。保存後の `Embedded.sgp` は旧・新で全バイト一致し、SHA-256は `4a19b75d5bc4941f88290757f814c189f16977f73ebfac26873beebc64b6ef0c`。別起動後の他の6ファイルも入力と一致した。[通常操作・診断PNG・別起動の証拠](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-edit-new-en2/>) · [独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-groove-repeat.py>)

## 日英900／1280 pt・1×／2×の比較

英語1280 ptと日本語900 ptの1×／2×すべてで、閉じた欄と一覧の矩形、候補の順序とクリック領域、Escと確定のフォーカス、保存と別起動のファイルが一致した。日本語2×で選択外の5候補の文字幅は83〜247画素で一致し、新候補の文字輪郭の上端は1画素上だった。[英語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-report-en1.json>) · [日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-report-ja1.json>) · [日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-report-ja2.json>) · [日本語の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-glyph-geometry-ja2.txt>)

## 旧データの未知値

同じイベントのrepeatバイトを99にした素材を英語2×で開いた。`Embedded.sgp` のSHA-256は `ddb9629e9dd778e3c2433d9339d2a84011ed3c300a191ae69c2e87a925cd538d`。旧・新とも `Preserved: 99` と6候補を表示し、Escで99を維持した。Shuffleを選んで保存するとrepeatだけが99から5へ変わり、Undoして保存すると99へ戻った。Redo後の保存と別起動では両候補ともShuffleを確認し、保存SGPは既定値からShuffleを選んだ試行と全バイト一致した。[未知値素材の生成とハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-preserved.3lJ6wncN/>) · [旧・新の保存値と画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-report-preserved-en2.json>)

## 診断PNGと初回失敗

診断PNGは通常画面と同じ294×136画素で、39,984画素中230画素に最大RGB差1だった。英語2×で `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` に設定した。初回はAppKitの `Choices unavailable` が表示され、再描画後に既定値を選んだ通常の一覧に戻った。その後にShuffleを確定し、Undo／Redo・保存と別起動を確認した。[通常画面と診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-edit-new-en2/>) · [初回失敗の画像と復旧後の編集](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-native-initial-failure-en2/>)

別の試行で2変数を `resize` に設定し、`PRODUCER_APPKIT_WINDOWS` の上書きを外した。同じ画面の2×→1×→2×で前フレームを保持したログを確認した。2×へ戻した一覧の39,984画素は往復前と一致した。両試行の各保存時点と別起動後のファイル一式は通常試行に一致した。[倍率往復の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-native-resize-failure-en2/>) · [復旧後の照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-resilience.json>)

## 範囲WAVとCore Audio

Shuffleを保存した作業コピーから0〜6,144 tickを48 kHz・16 bit・ステレオで書き出した。両候補の192,000フレームのWAVは全バイト一致し、SHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。[範囲WAVと入力ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-audio/>)

別起動して通常のPlay From Startを操作した。MacBook Proのスピーカーに出力した48 kHzのCore Audioで、両候補ともDLS 384,000フレーム、非ゼロ1,590,287フレーム、ピーク0.141311884を記録した。49,152 tickの自然終了後は無音で、外部コールバック欠落、音声描画の締切超過とルーティング欠落は各0件だった。[Core Audioの照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-audio/report.json>)

## 共用診断の回帰

診断の入口を共用するSignpost Group、Track Group、Activity Levelを英語2×で再試験した。移行前の候補 `cfcb8d92…` と12枚の比較画像が全画素一致し、候補の矩形、履歴、保存と別起動も一致した。Signpost Groupの診断PNGと通常表示の差は25,920画素中25画素にある最大RGB差1だった。[Signpostの保存・画像比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-choices-report-en2-groove-regression.json>) · [回帰試験の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-signpost-regression-en2/>)

## キー操作と受入範囲

両候補の英語2×でEsc後にRepeat Patternへ戻り、Returnで一覧を開き直した。下矢印4回でShuffleへ進み、Returnで確定した。欄にフォーカスが戻り、Undo／Redo・保存・別起動はマウス操作と同じ結果になった。別起動後の全ファイルは旧・新で一致した。[旧候補のキー操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-keys-old-en2/>) · [移行候補のキー操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-keys-new-en2/>)

候補 `114e0577…` でRepeat Patternの閉じた欄と一覧を受け入れた。標準Releaseの通常・診断・復旧では、`useNativeList()` が専用Reskia／AppKit経路を選ぶ。旧一覧は比較構成と移行前の欄で使用する。外部ディスプレイEV2785の一台で試験した。倍率の異なる物理ディスプレイ間の移動では、開いた一覧の位置とフォーカス、移動後の保存・別起動を統合試験で照合する。音響録音と聴取も統合試験に引き継ぐ。

## 次の入口

同じ `Embedded.sgp` のGroove Level 80を選んでF11を押し、候補 `114e0577…` の英語1280 pt・2×でEmbellishmentの基準を採取した。一覧は `943,237,155,70` pt、各行は11 pt。Endを選んでCustomをクリックしても、保存した `cmnd` のコマンド値はEndの4だった。下矢印でCustomを飛ばしてNoneを経由し、End and Introの5を保存した。次は同じ一覧の行・背景・フォーカス枠・末尾のクリップをReskia／AppKitに移し、マウスとキー、Custom、未知値、履歴と別起動を照合する。[Embellishmentの画像、AXと保存SGP](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-embellishment-old-en2/>) · [基準採取の手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/check-embellishment-baseline.py>)
