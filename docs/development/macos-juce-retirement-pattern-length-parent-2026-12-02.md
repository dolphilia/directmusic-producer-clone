# 内蔵Pattern TrackのSet Pattern Length

## 描画と比較素材

標準Releaseは背景とラベルをReskiaで描き、共用の `PropertyFrame` と `ClassicButtonPaint` でスピン・OK・Cancelを描画する。Measures欄の数値入力、選択、キャレットはAppKitの `ClassicTextInput` で扱い、Reskiaの簡易ベベルと青い選択表示を使う。モーダル結果は既存の編集経路へ渡し、浮動PropertiesのLengthへフォーカスを復帰する。旧窓・背景、入力欄とボタンの描画は比較構成に残る。[フォームと診断の入口](../../apps/desktop/src/editors/SegmentCreation.cpp)

先行候補の実行ファイルは `9733764ec109b74476e3f65eb3c988da5f019d0a76b1a694efc14ae86b6973bc`。標準Releaseのad hoc署名済みarm64 ZIPは `776fedffb2047efcfae783098d2aecf876b3f7d842faadbfabd40fab54d6944a`、新規展開した実行ファイルは `120ee520ae9eba5f49b88a15cac13223534eb9a98dc03a2b8ecb5c9c2eabab81`、同梱Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開後に署名を検証した。標準160件と比較構成159件のCTestが通過した。[候補とコンパイル依存](../../local/juce-retirement-dec01/pattern-length-parent-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/pattern-length-parent-final-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/pattern-length-parent-final-compat-ctest.log)

UIF-06-11の `Project2.pro`（`7cce85469055fe1a36c6d233a3cf18a63a8b43845b84a0f2981f06f23ebdb64f`）と `Segment1.sgp`（`2e4874ca51ffd66eda1c831e20cdb235e5f023979c7f6a5c62d77d211e39bb43`）を試験ごとに複製した。Timelineで内蔵Pattern Trackを展開し、Pattern Track PropertiesのPatternタブにあるLengthから開いた。[素材と原版資料](ui-fidelity-uif-06-11-2026-11-15.md) · [移行前の比較基準](../../local/juce-retirement-dec01/pattern-length-parent-baseline-retry-en2/)

## 操作と保存

日英の2×で初期16、スピンで17、Cancel後の16とLengthボタンへのフォーカス復帰を確認した。Measuresに0を入れるとOKが無効となり、Returnを押しても入力を保持した。`2a125` は3桁の212になった。上下キーで213と212を往復し、1と999の端点で増減を制限した。TabでOK、Cancelへ移動し、Escで親のLengthボタンに戻った。取消し前後で素材4ファイルが一致した。

上キーとReturnで17小節を確定し、履歴と保存・別起動を確認した。無変更保存で素材が正規化されるため、Undoは同じ候補の無変更保存と全バイト比較した。先行と標準の無変更保存・UndoのSHA-256は `4a43ab5a5ece8b34fdff5c6181068fbf2543ff503d984e16dd5be1a90cff77d1`。確定・Redo後の日英と先行の保存SGPは `2b737b1f41f9873246ff2bd024712dfd51978522e082a0de80946d4488532bf9` に一致した。[先行の操作と保存](../../local/juce-retirement-dec01/pattern-length-parent-old-en2/) · [英語2×](../../local/juce-retirement-dec01/pattern-length-parent-final-en2/) · [日本語2×](../../local/juce-retirement-dec01/pattern-length-parent-final-ja2/)

## 表示・復旧と音声

日英1×／2×で270×96 ptのウィンドウ、入力とスピン、OK／Cancelの配置を揃えた。英語2×の初期画像は103,680画素のうち4,557画素、17を選択した状態で4,449画素が変わった。540×136 pxの診断PNGは `0dad9db84fe007ebea9495894eea06d9e05531cd67c545a5e386a10f796611dc`。通常の窓内容との画素差は3,022／73,440だった。初回サーフェス失敗のAppKit状態表示と、2×→1×→2×で直前のReskiaフレームを保持したログを採取した。2×復帰後の窓内容の画素差は640／73,440、最大差は19だった。両条件で復旧後に17小節の保存と別起動を確認した。[画素の比較](../../local/juce-retirement-dec01/pattern-length-parent-layout.txt) · [診断PNG](../../local/juce-retirement-dec01/pattern-length-parent-final-diagnostic/) · [初回失敗](../../local/juce-retirement-dec01/pattern-length-parent-final-initial/) · [倍率変更](../../local/juce-retirement-dec01/pattern-length-parent-final-resize/)

独立したRIFF検査で、Patternヘッダーの小節数とリズム末尾の4バイトの追加を確認した。Group 3、既存9トラック、PartとPartRefは一致した。先行・標準の無変更保存と17小節の範囲WAVは0〜6,144 tickで4本とも48 kHz・ステレオ・203,689フレーム、SHA-256は `0878e8d66a88bc69ab106abb23718d093ab25549932be0f14167153fa8dbdb4e` だった。17小節の両候補で48 kHzのCore Audio callbackに信号、2回の再生とStop後のピーク0を確認した。スピーカーの音響録音・聴取と物理画面間の移動は全体受入へ引き継ぐ。[RIFF・範囲WAV・Core Audio](../../local/juce-retirement-dec01/pattern-length-parent-audio/summary.json)
