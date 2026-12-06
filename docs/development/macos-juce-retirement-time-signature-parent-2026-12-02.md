# Change Time SignatureとSet Part Time Signature and Gridの親フォーム

## 描画と候補

Segmentと内蔵Pattern Trackが共用する親フォームを移行した。背景、Time Signature／Gridの枠、ラベル・スピン・OK／Cancelは専用Reskia面で描く。Beats Per MeasureはAppKitの `ClassicTextInput` で入力・選択する。BeatとDivide Beat intoの専用面、Segmentの分割の直接入力、Patternの選択専用一覧を使い、親の面はこれらの領域を避けて描く。AppKitが親ウィンドウを持ち、既存の編集処理へモーダル結果を渡す。標準Releaseのこの入口から旧フォームの描画と拍数のJUCE TextEditorを外した。共用する描画カーネルのコンパイル依存と未定義シンボルにJUCE参照は0件だった。[フォームと診断入口](../../apps/desktop/src/editors/SegmentCreation.cpp) · [未定義シンボル](../../local/juce-retirement-dec01/time-signature-parent-paint-undefined.txt) · [候補欄の先行受入](macos-juce-retirement-time-signature-combos-2026-11-30.md)

先行候補の実行ファイルは `120ee520ae9eba5f49b88a15cac13223534eb9a98dc03a2b8ecb5c9c2eabab81`。標準Releaseのad hoc署名済みarm64 ZIPは `db649772d65427fed36727e3df64af0602008dff976eafd837ab501e725e49af`、新規展開した実行ファイルは `9b9cfe04fff268ae38a911d065cd4d1ca4e8b6ca0d39e17edb98c95d103f69fe`、同梱Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開後に署名を検証した。標準160件と比較構成159件のCTestが通過した。[候補とコンパイル依存](../../local/juce-retirement-dec01/time-signature-parent-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/time-signature-parent-final-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/time-signature-parent-final-compat-ctest.log)

Segmentは `Meter Study.pro`（`a83197e19ee6e24f0d6966f7c4743a60837ef023e40ea255338e27a3fec41831`）の `Meter Groups.sgp`（`7b0c9f2556a810a69b7495e5c4084393f75789740060538936238b95e390df32`）を開き、Group 2の5/8イベントから起動した。内蔵PatternはUIF-06-11の `Project2.pro`（`7cce85469055fe1a36c6d233a3cf18a63a8b43845b84a0f2981f06f23ebdb64f`）と `Segment1.sgp`（`2e4874ca51ffd66eda1c831e20cdb235e5f023979c7f6a5c62d77d211e39bb43`）を複製し、Pattern Track PropertiesのPatternタブから起動した。[Segmentの移行前画面と取消し](../../local/juce-retirement-dec01/time-signature-parent-baseline-segment-en2/) · [Patternの移行前画面と取消し](../../local/juce-retirement-dec01/time-signature-parent-baseline-pattern-en2/)

## 操作と保存

英語2×で両入口の拍数のスピン、上下キー、上限とOKの無効状態を確認した。拍数0ではReturn後も画面と値を保持し、`2a56` は256に絞られた。上キーでPatternは100、Segmentは255を上限とした。TabでBeatへ移動し、分母と分割を一覧から変更した。Segmentの分割欄は手入力0を拒否し、11を受け入れた。Cancel後は両素材のファイル一式を保持した。

SegmentではGroup 2の9,216 tickにある5/8の分割2を11に更新し、Undo／Redoと別プロセスで再読込した。保存SGPは `7b6780556cabc939303591e3ba8618e63fb2a4847a3a2c1fbf7a3af5073fc876`。内蔵Patternでは4/4・4分割から6/8・3分割に変更し、保存SGPは `b23c4440a633485fd4edad57b065f50d3ea4eab06297a47a1a4e4203fb282a44`。両SGPを独立して読み取り、Segmentは `tims` の分割、Patternは `ptnh` の拍子と分割だけが変わったことを確認した。[Segmentの保存と別起動](../../local/juce-retirement-dec01/time-signature-parent-segment-en2/) · [Patternの保存と別起動](../../local/juce-retirement-dec01/time-signature-parent-pattern-en2/)

英語2×の両保存SGPは先行と全バイト一致した。先行の通常ログに `Time signature dialog frames` が記録され、標準候補の同じ入口のログでは0件だった。[Segmentの先行候補](../../local/juce-retirement-dec01/time-signature-parent-old-segment-en2/) · [Patternの先行候補](../../local/juce-retirement-dec01/time-signature-parent-old-pattern-en2/)

## 表示と診断

両窓の本体とタイトルを含む377×190 ptの位置・寸法を照合した。英語2×のスピン操作後はSegmentが286,520画素のうち8,267画素、Patternが8,395画素で差があった。Segmentの同状態のBeat欄3,888画素は先行と全画素一致した。拍数の選択色はSegmentの薄紫色とPatternの青色、Time SignatureとGridは二重の縁を引き継いだ。[日英の画素計測](../../local/juce-retirement-dec01/time-signature-parent-layout.txt)

日英の1×／2×で初期表示、拍数の入力、無効時と分割の選択後を比較した。英語2×の標準候補の診断PNGは754×324 px、SHA-256は `2bbc7b66b995184319bd54f6bf028ae59fc6bfe2c4516d3234534418cf7a3fdf`。同じ状態の通常画面からタイトルバーを除いた内容と比較すると、244,296画素のうち4,792画素が変わった。診断画像でラベル、拍数と選択色、グリッドの記号、枠と操作部品を確認した。[Segmentの診断PNGと通常画像](../../local/juce-retirement-dec01/time-signature-parent-diagnostic/)

内蔵Patternで初回の作成失敗を注入し、AppKitの状態表示を採取した。Segmentでは2×→1×→2×で作成失敗を注入し、前フレームの保持をログで確認した。2×復帰後のAXは一致し、窓内容の画素差は853／244,296、最大差は12だった。両条件で数値欄からのEscによる取消し、保存、別起動まで照合した。保存SGPは通常の各候補の結果と一致した。[初回失敗と復旧](../../local/juce-retirement-dec01/time-signature-parent-initial/) · [倍率変更と復旧](../../local/juce-retirement-dec01/time-signature-parent-resize/)

## 音声の照合

先行・標準の編集前後から範囲WAVを各2本ずつ書き出した。Segmentの0〜15,360 tickでは4本とも480,000フレーム、内蔵Patternの0〜6,144 tickでは4本とも203,689フレームで、各組は全バイト一致した。両入口の編集後SGPを両候補で別起動し、48 kHzのCore Audio callbackで信号と再演奏、両Stopのピーク0を確認した。音響録音・聴取と物理画面間の移動は全体受入へ引き継ぐ。[保存値・範囲WAV・Core Audio](../../local/juce-retirement-dec01/time-signature-parent-audio/summary.json)
