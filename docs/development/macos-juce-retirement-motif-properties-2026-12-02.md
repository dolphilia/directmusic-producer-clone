# Motif Propertiesのモチーフとループ本文

2026-12-02（日本時間）、段階2。浮動Propertiesの「モチーフ」と「ループ」の枠、ラベル、チェック、ボタン、数値欄の枠とスピンを専用Reskia面からAppKitに提示する。名前は `ClassicTextInput`、開始位置・ループ端点・RepeatsはWaveとDLSで使った `NativeCompactPropertyNumber` と `PropertyNumberInput` を使う。Returnは時刻の行全体を読み取り、Escは行全体を復元する。Repeatsは従来と同じくフォーカスを離れる際にも確定する。標準構成から名前のJUCEテキスト欄と両タブのJUCEグループ枠を外した。既存の入力・AXホストと、文書の更新コマンドは継続して使う。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [描画と数値入力の依存](../../local/juce-retirement-dec01/motif-properties.INypna/paint-deps.txt)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `4212c8fd3658c1cdb9e555151079a4b21696685b01f9eb2603b258c073ddb63a` |
| アドホック署名済みZIP | `699bc8086c929d3bd62d1ffda3a728a399533298a971d7c12611a6d73db30764` |
| 入力 `Motif Workflows.pro` | `8475c2a9ed401bb46f7d69527601d530b3f9641391dc46c6917741ff60cb8378` |
| 入力 `Motif Study.stp` | `e41fe81fa875394697bd58e1b059ea1b900304c61c805239a4afd92e508b4fab` |
| 保存 `Motif Study.stp` | `8509c77614c4e749d61b8518a8fa5174b05dee2cb303e65916529cc8d43f6c4f` |

比較元は `c8d53312…`。英語と日本語で `Motif Workflows.pro` の `accordion` をTreeから選び、浮動Propertiesを開いた。1×／2×で名前のEscとTab確定、2小節への変更と長さボタンへのフォーカス復帰、Variation Reset、StartのBeatを書き換えてGridにTab移動してからのReturn、スピンと行単位のEscを照合した。ループではRepeatsのTab確定、Infiniteから有限の3回への復帰、Repeats 0による端点とリセットボタンの無効、Start・Endの編集、全域リセットとUndoを照合した。[先行候補](../../local/juce-retirement-dec01/motif-properties.INypna/baseline/) · [英語の操作と別起動](../../local/juce-retirement-dec01/motif-properties.INypna/native/) · [日本語の操作と別起動](../../local/juce-retirement-dec01/motif-properties.INypna/native-ja/) · [操作手順](../../local/juce-retirement-dec01/motif-properties.INypna/body-actions.zsh)

両言語で保存したStyleは先行候補と全バイト一致した。独立RIFF検査では `accordion` の `mtfs`、`ptnh`、`rhtm` だけが変わった。Startは961 tick、Loop Startは960 tick、Loop Endは2,304 tick、Repeatsは3、Resolutionは4,096を保持した。保存した2小節とVariation Resetのオンを別起動でも確認した。[RIFFの検査](../../local/juce-retirement-dec01/motif-properties.INypna/motif-riff.json)

ラベル、ボタン、チェックとスピンのAX矩形は先行と一致し、数値欄を枠の内側1 ptに置いた。比較領域の合計では、初期の「モチーフ」1×の20,377画素中2,961、保存前の「モチーフ」2×の81,508画素中7,949に差があった。「ループ」は初期1×の16,324画素中3,206、保存前2×の65,296画素中9,542に差があった。英語の「モチーフ」をAppKitの診断PNGにも出力した。[モチーフの1×画素差](../../local/juce-retirement-dec01/motif-properties.INypna/pixels-initial-1x.txt) · [ループの2×画素差](../../local/juce-retirement-dec01/motif-properties.INypna/pixels-final-loop.txt) · [診断PNG](../../local/juce-retirement-dec01/motif-properties.INypna/native/diagnostic.png)

標準ReleaseのCTest 160件と比較構成の159件が通過した。`PropertyFrame` と `PropertyNumberInput` のコンパイル依存にJUCEのヘッダーは0件だった。[候補のハッシュ](../../local/juce-retirement-dec01/motif-properties.INypna/sha256) · [標準CTest](../../local/juce-retirement-dec01/motif-properties.INypna/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/motif-properties.INypna/compat-ctest.log)

英語の両本文で初回のサーフェス生成を失敗させ、AppKitの状態表示から復旧することを確認した。1×／2×の切替で失敗を起こしたときは直前のフレームを保持した。両条件で復旧後にGrid 5の警告と行の復元、Start Tick 20とRepeats 5の確定を確認した。日本語の「ループ」もAppKitの診断PNGから採取した。[初回失敗と復旧](../../local/juce-retirement-dec01/motif-properties.INypna/fault-initial/) · [倍率変更失敗と復旧](../../local/juce-retirement-dec01/motif-properties.INypna/fault-resize/) · [ループのAppKit診断](../../local/juce-retirement-dec01/motif-properties.INypna/loop-diagnostic/diagnostic.png)

保存したProjectを別起動し、Treeからaccordionを選択して再生した。Core Audioは48 kHzで、2回とも `primaryName` が `accordion` の状態でDLS出力を確認した。Stop後は再生が解除され、両回とも最終ブロックのピークは0だった。音響録音と聴取は統合試験に引き継ぐ。[Core Audioでの再演奏とStop](../../local/juce-retirement-dec01/motif-properties.INypna/motif-playback/)

範囲WAVの照合では、検証用Hostから既存ノートを除き、accordionのトリガーを追加した。48 kHzの0〜6,144 tick、384,000フレームは、保存後の先行と移行候補で全バイト一致した。SHA-256は `2ba37eff54ba7cc9cb0ebf7eb6f47917fc13024c5eca79bd35c6ccca99598fbf`。保存したStartに従い、右の最初の発音は35,937フレームで、以後の主な発音は84,000フレーム間隔だった。未編集Styleを使うと右の最初の発音は0フレームだった。[WAV比較用のHost生成](../../local/juce-retirement-dec01/motif-properties.INypna/motif-audio-host.cpp) · [範囲WAVの照合](../../local/juce-retirement-dec01/motif-properties.INypna/audio-isolated-validation.log) · [PCMの独立検査](../../local/juce-retirement-dec01/motif-properties.INypna/wav-verification.json)

名前欄ではmacOSの日本語ローマ字入力で「あこ」の変換中表示を撮影し、Escで `accordion` に復元した。再入力して確定するとTreeにも「あこ」が反映された。検証後に入力ソースをABCへ戻した。Repeatsの3→4とUndo／Redo、共用数値入力を使うDLSリージョンの保存・別起動も再試験した。保存DLPは前回と全バイト一致した。[日本語IMEの操作](../../local/juce-retirement-dec01/motif-properties.INypna/name-ime-final/) · [Undo／Redo](../../local/juce-retirement-dec01/motif-properties.INypna/loop-history/) · [DLSリージョンの回帰](../../local/juce-retirement-dec01/motif-properties.INypna/dls-regression/latest-dls-direct/)

次に移す「境界」でMarkerオン時の説明と、Use Segment's DefaultをオンにしたときのBeat欄の無効を、同じ候補で日英とも採取した。入力Projectと参照ファイルは保存せず、ハッシュの一致を確認した。[日本語の比較画面](../../local/juce-retirement-dec01/motif-boundary-reference.zvHNth/ja/) · [英語の比較画面](../../local/juce-retirement-dec01/motif-boundary-reference.zvHNth/en/)

署名済み候補、素材と検証資料をCT2000X8に保管し、コピー先で署名とSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-motif-properties-2026-12-02.tsv)
