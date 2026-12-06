# Quantizeの分割欄

段階2の1bで、QuantizeのDivide Beat intoを `ClassicComboPaint` と `ClassicChoicePopup` に接続した。固定Reskiaの図形とSkParagraphの文字組版を専用NSViewから提示する。24候補と音価記号の文字列、候補のID、編集の確定条件とUndo／Redoは既存のフォームから引き継いだ。Quantizeの親ダイアログと表示中の入力は台帳の共通部品の項目で追う。[分割欄の実装](../../apps/desktop/src/editors/NoteBatchDialog.cpp) · [先行の一括編集とWAV](macos-reskia-batch-warnings-2026-11-29.md)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `e0e6d7c3ce6c98fcdcb51b058cd3c2a5655ea43e1499d2ec8f94c1ecf975a7c9` |
| 比較用ZIP | `bc55a78d92dfd9dcf5ecddb2550b57ca6e2e8c948b4cfb293b4d5a414e6b5f0c` |
| 受入候補のarm64実行ファイル | `e019f2b52ce1628d741af5f4047ecb9314113e2b19def59d6edb6ca50d89bc4d` |
| 受入候補のZIP | `d99969b021aae32ffb1b933af742c67bf26ddea538496984c90fe144ad7b83c1` |
| 固定Reskia動的ライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Batch Study.pro` | `ed649b85741bf9bef9deb063796fbcda3a0173ba445120bf10edb4987639b487` |
| `Quantize Study.sgp` | `52dfa3b214847baad53ebf1d18eb97efc8f206942c33593db4721ac94068a0a2` |

標準ReleaseのZIPを空のディレクトリに展開し、arm64とアドホック署名を検証した。全160 CTestが成功し、Reskia無効の比較構成も全159 CTestが成功した。`ClassicComboPaint` と `ClassicChoicePopup_mac` のオブジェクトのコンパイル依存にJUCEヘッダーは0件だった。[展開候補、ビルド、CTest、署名と依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/quantize-division-native/>) · [Reskia無効の比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-quantize-division-native-ctest.log>)

## 通常操作と診断PNG

旧・新候補を個別の作業コピーで `--open`、`--ui-settings`、`--monitor-probe` から起動した。`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` は `1`。音声機器を開かない試験用ライブラリを使ってフォームを比較した。Treeで `Quantize Study.sgp` を開き、Control＋QでQuantizeを開いた。[通常・診断・故障復旧の実行手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-quantize-divisions.py>)

英語1280 pt・2×の閉じた欄は両候補で `677,524,88,23` pt、一覧は `677,459,88,508` pt。24候補のラベルとクリック領域が一致した。一覧からEscで既定の分割4とフォーカスを保持し、↑を2回とReturnで分割2を選ぶことを両候補で確認した。親のCancelでは素材のハッシュを保持した。再度開いてマウスで分割2を選択し、All Parts、Start Time(s)、Duration(s)、Strength 33を確定した。Undoで入力に戻り、Redoと保存、別起動で変更済みのファイル一式に一致した。独立RIFF読取では既存の6音の時刻・オフセット・長さだけが変わり、保存SGPは先行の `474704564dfbebd4acc0d8dd606a39d70537478a09683443ee9acf310f2a6540` に全バイト一致した。[旧候補の画面・入力・保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-operate-old-en2/>) · [新候補の画面・入力・保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-operate-new-en2/>) · [独立RIFFと矩形の照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-comparison-en2.json>)

英語2×の一覧は178,816画素中5,332画素に差があった。音価記号の輪郭を別に測ると、分割1の四分音符の幅は旧7／新6 px、分割2の八分音符は両方11 px、分割6の連桁は旧19／新17 pxだった。音価記号を付ける候補と、一覧で選択行を欄に揃える配置を確認した。`--snapshot-quantize-divisions` は同じ一覧の診断PNGを保存する。画面との比較は178,816画素中134画素で最大RGB差1だった。診断PNGのSHA-256は `cfef7730bf48f0c1263b6d200f430670e82c3049ab2b7a46b377c35bc8f6a5d7`。新候補のログは一覧をAppKitパネルの専用Reskia NSViewとして記録した。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-operate-new-en2/diagnostic.png>) · [通常の描画ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-operate-new-en2/runtime.log>)

英語1280 pt・1×、日本語900 pt・1×／2×で同じ選択、一覧と親の取消し、Undo／Redo、保存・別起動を照合した。全条件で24候補のクリック領域とEsc後のフォーカスが一致し、保存したファイル一式が一致した。既定値4の一覧の画素差は英語1×で2,055／44,704画素、日本語1×で1,730／44,704画素、日本語2×で4,102／178,816画素だった。[英語1×の検証](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-comparison-en1.json>) · [日本語1×の検証](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-comparison-ja1.json>) · [日本語2×の検証](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-comparison-ja2.json>)

## 故障復旧

英語1280 pt・2×の新候補で `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` に設定した。欄と一覧の初回失敗をログで確認し、88 pt幅の一覧でAppKitの状態表示 `!` を採取した。同じ候補でホスト設定を既定に戻して両方を `resize` にし、一覧を開いたまま同一画面を2×→1×→2×に変更した。欄と一覧は前フレームを保持し、往復前後は178,816画素中78画素に最大RGB差2があった。両条件で復旧後に分割2を選び、通常時と同じ6音の編集・履歴・保存・別起動を確認した。ファイル一式は通常時と一致した。[初回の画面](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-operate-new-initial-status/initial-status.png>) · [初回からの復旧と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-operate-new-initial/>) · [倍率往復の復旧と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-operate-new-resize/>)

## 範囲WAVと実機出力

通常操作で保存した `Quantize Study.sgp` のコピーを別プロセスで開き、0〜9,216 tickを48 kHz、16-bitステレオ、288,000フレームに書き出した。旧・新候補のWAVは全バイト一致し、先行候補と同じSHA-256 `2492a2db94db0fe46eee2b6def50b49b9697e4a14819930d861eecfcae6978bc` を得た。[比較候補のWAVとログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-audio-old-en2/>) · [新候補のWAVとログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-audio-new-en2/>)

音声機器を開かない試験用ライブラリを外し、MacBook Pro内蔵出力で48 kHzのCore Audioコールバックから発音・停止・再演奏を確認した。ピークは両候補とも `0.015333926305175`、2回の停止後ピークは0。最初の観測区間の発音フレームは旧12,073、新11,561で、コールバック観測区間に試行差があった。再演奏の前後でProject一式のハッシュを保持した。[比較候補のCore Audio](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-audio-old-en2/core.json>) · [新候補のCore Audio](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-division-audio-new-en2/core.json>)

Quantizeの分割欄を受け入れた。標準Releaseの分割欄と一覧は専用Viewが描き、フォームと編集コマンドのJUCEホストとReskia無効構成の `juce::ComboBox` は段階6へ引き継ぐ。物理ディスプレイ間の移動と音響録音・聴取は統合試験で確認する。
