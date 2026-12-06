# 最大化した子文書の主窓ボタン

主窓の最小化・復元・閉じるボタンを、AppKitの入力・アクセシビリティとReskiaのメニュー行へ移した。浮動子文書と同じボタン面および入力を使う。標準の `Main.cpp` に旧JUCE文書窓のボタン生成参照は0件。旧 `TitleButton` は比較構成で使う。[主窓のボタン](../../apps/desktop/src/Main.cpp) · [共用描画](../../apps/desktop/src/appearance/ClassicButtonPaint.cpp) · [リンク監査](../../local/juce-retirement-dec01/appkit-main-child-controls-signed.TCjjN0/linkage/)

署名済み展開候補のarm64実行ファイルは `a71ec864bb164eb7549807f1cf4b029800bcd6288564bb2c0d5499c0748b1935`、ZIPは `27e276ee2f9ace950e5d40eb9e904c0f54f952e1003b05ab750c5f9197c119f2`。標準Releaseの160件と比較構成159件のCTestが通過した。製品は `juce_graphics` 18、`juce_gui_basics` 5オブジェクトを静的にリンクする。[候補とCTest](../../local/juce-retirement-dec01/appkit-main-child-controls-signed.TCjjN0/)

英語1280 pt・2×の共有・独立ビューで、`DenseStrips` のダブルクリック最大化後に右上の復元を押し、枠外で離して最大化が続くことを確認した。復元ボタンのAXPressで元の位置と寸法へ戻った。`Velocity` は右上の最小化と一覧からの復元、閉じるボタンのAXPressと再表示を確認した。3ボタンのAX矩形は先行 `086aac7c…` と一致し、58×16 ptの4領域は計14,848画素が全て一致した。主窓のViewのAXPress、見出しのホバー切替、Cmd+E、左右キー、最大化した子文書の左上メニューと右上からの復元も再試験した。[共有](../../local/juce-retirement-dec01/appkit-main-child-controls-proof.GRECX0/shared-en2/) · [独立](../../local/juce-retirement-dec01/appkit-main-child-controls-proof.GRECX0/separate-en2/) · [画素比較](../../local/juce-retirement-dec01/appkit-main-child-controls-proof.GRECX0/window-control-crops.txt) · [主窓メニュー](../../local/juce-retirement-dec01/appkit-main-child-controls-proof.GRECX0/menu-en2/)

日本語900 pt・1×の独立ビューで、主窓メニュー行の初回失敗時の状態表示、子文書枠の倍率変更時の直前フレーム保持、再表示後の窓操作と900×582 pxの診断PNGを確認した。48 kHzのCore Audio再生中にズームし、停止後のモニターで累積非無音36,700フレーム、ピーク0、配送・コールバック・期限超過の欠落各0件を確認した。[日本語の復旧と再生](../../local/juce-retirement-dec01/appkit-main-child-controls-proof.GRECX0/separate-ja1/)

候補264件と検証資料360件をCT2000X8へ保管し、全件のハッシュと展開バンドルの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-main-child-controls-2026-12-04.tsv)
