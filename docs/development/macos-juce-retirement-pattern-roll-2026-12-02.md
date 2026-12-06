# Piano Rollの直接Reskia描画

2026-12-02（日本時間）。PatternとMotifのPiano Rollを専用のReskiaサーフェスからAppKitへ提示する。鍵盤とラベル、拍線・分割線、ノートとドラッグ中の選択、反復・重なりの網掛け、カーソルとズームを描く。既存のコンポーネントがキー、ホイール、ポインター追跡、AXと文書編集を扱う。音高と時間のスクロールバーは共用のAppKit表示を使う。[Piano Roll](../../apps/desktop/src/editors/PatternRoll.cpp) · [網掛け](../../apps/desktop/src/sequence/SequenceRaster.cpp)

内蔵PatternのRollは横TimelineのReskiaサーフェスへ同じ描画を組み込み、可視Partとスクロール領域で切り抜く。横Timelineの再生位置線は新しいRollの画素に対して既存の演算を適用し、同じ範囲をJUCE側の位置線合成から除いた。標準macOS Releaseではグラフィックス互換ラッパーによるRoll本体の描画を外した。[横Timeline](../../apps/desktop/src/editors/Timeline.cpp)

## 候補と編集

先行候補はarm64 `c08f58446aebaa9160422983275d5b4fb96687418645a4a97ad3b80d42fc4ec3`。展開候補は `02a9cc5fe75030bd5d75542659ba5d2655cfcee1ac5bc088d7ddd5a514397b4f`、ZIPは `9fc342547794138587af59a1d26981b2415ef2c0454e8537a2f3cfb4be970e0d`。標準160件と互換159件のCTestが通過し、ZIPを別ディレクトリに展開して署名を照合した。`Heartland Study.stp` のPattern Aとaccordion、`S4 Integration.pro` の `Embedded.sgp` を外部作業ディスクの個別コピーから開いた。[候補とハッシュ](../../local/juce-retirement-dec01/pattern-roll-signed-fit.CQBkug/sha256) · [標準CTest](../../local/juce-retirement-dec01/pattern-roll-signed-fit.CQBkug/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/pattern-roll-signed-fit.CQBkug/compat-ctest.log) · [試験素材と手順](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/designer.py) · [内蔵Patternの試験手順](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/embedded.py)

Pattern Aの空きへダブルクリックで音符を追加し、ドラッグ中のプレビュー、Esc、確定とUndo／Redoを比較した。保存したSTPは先行候補と全バイト一致した。RIFFの検査では `part/note` に追加された1音が、移動後にgrid 3から6へ、音高68から69へ変わり、長さ191 tickとVariationマスクを維持した。鍵盤の拡大・縮小で保存値が変わらないことを確認した。[先行の編集](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/prior-pattern-gestures-en2/) · [候補の編集](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/fit-pattern-gestures-en2/)

別起動したPatternのNoteページでGrid Start 6、Duration 191、Music Value 69、Variation `ffffffff` を確認した。内蔵PatternではTrackを展開して音符を追加し、別の小節にも反復して表示されること、Undo／Redoで文書が復元されることを確認した。内蔵Patternの保存SGPも先行と全バイト一致した。[別起動のNoteページ](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/final-roll-reopen-en2/reopened-note.ax) · [内蔵Patternの編集](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/fit-embedded-en2/) · [保存ファイルの比較](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/saved-report.json)

## 表示と復旧

英語と日本語の1×／2×で、鍵盤、ラベル、拍線、選択、スクロールバーを確認した。英語2×の静止Patternでは拍線領域が全画素一致し、文字とズームの記号に差があった。内蔵Patternでは狭い鍵盤ラベルに省略記号を表示し、音高スクロールバーが比較領域で全画素一致した。折返しの網掛け、音符と位置線を含む領域の最大RGB差は15階調だった。Patternの診断PNGと実画面の比較領域は最大1階調差だった。[画素比較](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/roll-pixels-fit.txt) · [通常の日本語Motif](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/fit-motif-ja2/) · [内蔵Patternの専用PNG](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/fit-embedded-en2/sequence.png)

初回作成失敗時の状態表示、倍率変更失敗時の直前フレーム保持、2×→1×→2×の復旧後の音符入力と履歴を確認した。バイナリのシンボルでは標準構成に `paintNativeRoll`、互換構成に従来の `PatternRoll::paint` が残る。横Sequenceでは既存の `EditPosition.sgp` のCC欄からAdd New CC Trackを開き、RPN範囲と取消し後に文書を変更しないことを再試験した。[初回失敗](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/final-roll-fault-initial/) · [倍率変更](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/final-roll-fault-resize/) · [バイナリ比較](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/binary-routes-fit.txt) · [横Sequenceの回帰](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/horizontal-sequence-accepted/)

## 音声と引継ぎ

S4の外部Styleと内蔵Patternを48 kHz、0〜6,144 tickで書き出した。各192,000フレームのWAVが先行と全バイト一致した。別起動したMotifでは48 kHzのCore Audio callbackでサンプル61,393フレーム、非無音64,302フレームを確認した。停止後のピーク、ルーティングと外部コールバックの欠落、レンダー期限超過は各0だった。音響録音・聴取と物理ディスプレイ間の移動は統合試験に引き継ぐ。[範囲WAV](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/audio-fit/report.json) · [MotifのCore Audio](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/fit-motif-audio-en2/motif-core-audio.json)

候補257ファイルと検証資料933ファイルをCT2000X8へ複製し、全ファイルのSHA-256と展開アプリの署名を照合した。同じ候補で `Embedded.sgp` の専用Variation Choicesを開き、初期状態とVariation 1を選んだ状態を次の比較基準として採取した。[保管台帳](../../local/external-storage/juce-retirement-pattern-roll-2026-12-02.tsv) · [専用Variation Choicesの比較基準](../../local/juce-retirement-dec01/pattern-roll-retirement-proof.qDkzy8/variation-choices-baseline-en2/)

## 2026-12-06の独立Pattern Rollの入力

独立Pattern／MotifのピアノロールはAppKitの入力から音符選択、矩形、追加、移動と端のリサイズ、Esc、キーとホイールを受ける。共有方式と内蔵Patternは同じ音符編集処理を使う。右クリック時は押下で選択を更新し、解放でメニューを開く。英語2×でPatternのメニュー挿入、Option＋Return、Undo／Redoと文書保存、Motifのメニューと取消しを確認した。[Patternの診断とメニュー](../../local/juce-retirement-dec01/appkit-native-pattern-roll-context-proof.3ZkkNI/pattern-menu-en2/) · [Motif](../../local/juce-retirement-dec01/appkit-native-pattern-roll-context-proof.3ZkkNI/motif-menu-en2/) · [キーボード](../../local/juce-retirement-dec01/appkit-native-pattern-roll-context-proof.3ZkkNI/pattern-option-en2/)

初回候補 `2b350e58…` で、独立、共有方式と先行候補の追加、ドラッグ取消し・確定、Undo／Redoの保存STPが全バイト一致した。英語2×では展開・追加・移動プレビュー・拡大前後の各403,200画素が先行と一致した。日本語1×でMotifの面作成失敗から復旧した。右クリックを修正した `d057e13e…` でも同じ保存値と別起動を確認した。移動後のSTPは `10ebaf243f4b3b23283bddce51df32481086a603a5272672c184bab40e5017e8`。[比較と画素](../../local/juce-retirement-dec01/appkit-native-pattern-roll-pointer-proof.i8yLE1/roll-pointer-comparison.log) · [日本語の復旧](../../local/juce-retirement-dec01/appkit-native-pattern-roll-pointer-proof.i8yLE1/native-motif-ja1/) · [修正候補の別起動](../../local/juce-retirement-dec01/appkit-native-pattern-roll-context-proof.3ZkkNI/pattern-reopen-en2/)

修正候補の展開済みarm64実行ファイルは `d057e13e8ab6a3645368e93a76c1efbf84f98252b05a13ae881d381166e6d599`、ZIPは `2f36d771859a811394ad84be550aa4201346644e84463cb62234b684c3d8cba1`。標準160件・比較159件のCTestが通過した。描画専用143オブジェクトのJUCEヘッダー参照とアプリ74オブジェクトの旧部品直接生成参照は各0件。リンクには `juce_graphics` 18件と `juce_gui_basics` 5件が残る。最初の候補268ファイルと検証資料312ファイルはCT2000X8に保管した。[修正候補と監査](../../local/juce-retirement-dec01/appkit-native-pattern-roll-context-signed.A6NQTw/) · [最初の候補の台帳](../../local/external-storage/juce-retirement-native-pattern-roll-pointer-initial-2026-12-06.tsv)

同じ修正候補でS4の外部Styleと内蔵Patternの範囲WAVが先行と全バイト一致した。候補268ファイルと検証資料294ファイルのハッシュとアプリの署名を保管先で照合した。[S4範囲WAV](../../local/juce-retirement-dec01/appkit-native-pattern-roll-context-proof.3ZkkNI/audio/report.json) · [修正候補の保管台帳](../../local/external-storage/juce-retirement-native-pattern-roll-context-2026-12-06.tsv)

## 2026-12-06のPatternとMotifのスクロールバー

独立Patternのピッチと時刻、Motifの時刻とPatternフォームの縦スクロール、ロールのピッチ拡大・縮小をAppKitに接続した。Patternの英語2×でピッチは57→58→57、時刻は0→−192→0。初期・移動後・復元後のピッチ各9,408画素と時刻各36,512画素は先行と一致した。共有方式でも同じ値を確認した。負の時刻はAXで実際の値を返す。[期待値と画素](../../local/juce-retirement-dec01/appkit-native-pattern-rails-proof.DoPxDc/rails-pixels.log) · [共有方式](../../local/juce-retirement-dec01/appkit-native-pattern-rails-proof.DoPxDc/shared-pattern-rails-en2/)

Motifは英語2×で0→753.778→0、日本語1×で0→768→0と移動した。先行の英語試行では同じ矢印の操作で位置が0のままだった。両候補の初期画面で時刻バーの比較範囲46,976画素中10,388画素に差があった。狭いPartフォームの縦バーは0→16 pt。拡大と軸の操作後に入力STPを全バイト保持し、音符を移動したSTPとS4範囲WAVも先行と一致した。[Motifの日英](../../local/juce-retirement-dec01/appkit-native-pattern-rails-proof.DoPxDc/motif-time-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-native-pattern-rails-proof.DoPxDc/motif-time-ja1/) · [先行との画素差](../../local/juce-retirement-dec01/appkit-native-pattern-rails-proof.DoPxDc/motif-time-pixels.log) · [フォーム](../../local/juce-retirement-dec01/appkit-native-pattern-rails-proof.DoPxDc/narrow-form-en2/) · [S4範囲WAV](../../local/juce-retirement-dec01/appkit-native-pattern-rails-proof.DoPxDc/audio/report.json)

署名済み実行ファイルは `70fd4478ef93e76e1b4712713fbe2f786e036a64e6875579c7c959a3823dbc9a`、ZIPは `7744fa51cb74ca1c2415f782cd11ac88204fcdfec6eea587d55b99cdea64a932`。標準160件・比較159件のCTestが通過した。描画専用143オブジェクトのJUCEヘッダー参照とアプリ74オブジェクトの旧部品直接生成参照は各0件。リンクには `juce_graphics` 18件と `juce_gui_basics` 5件が残る。[候補・CTest・監査](../../local/juce-retirement-dec01/appkit-native-pattern-rails-signed.xhTGEc/) · [保管台帳](../../local/external-storage/juce-retirement-native-pattern-rails-2026-12-06.tsv)
