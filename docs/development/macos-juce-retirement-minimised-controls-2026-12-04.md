# 最小化した文書の復元と閉鎖

最小化欄の復元ラベルと閉じるボタンを、浮動子文書で使うAppKitの入力・AXとReskiaの描画へ移した。表示範囲に合わせてボタンをクリップし、横スクロールの入力は背後のViewportへ渡す。標準から旧JUCEボタン2クラスを外した。最小化欄のスクロール位置とスクロールバーの入力はJUCEのViewportが扱う。[最小化欄](../../apps/desktop/src/appearance/Workspace.cpp) · [共用入力](../../apps/desktop/src/appearance/AppKitControlButtons_mac.mm)

署名済みarm64展開候補の実行ファイルは `cebfea0e6a62f480054679f4952c83f4f77eb6f02c240adc87005229d3125879`、ZIPは `f7a0e8bc86cdbe9f40be000223dc66b5aa1ad91c02974f468f6a2a1b2037e4b6`。標準Releaseの160件と比較構成159件のCTestが通過した。AppKit入力オブジェクトのJUCEヘッダーとシンボルの参照は0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補とCTest](../../local/juce-retirement-dec01/appkit-minimised-controls-signed.sEtQA3/) · [リンク監査](../../local/juce-retirement-dec01/appkit-minimised-controls-signed.sEtQA3/linkage/)

英語2×で7文書を最小化し、ボタン上からのホイール入力で横に70 ptスクロールした。ボタンを押して枠外で離すと操作が取り消され、AXPressでDockOtherを復元し、DockTargetを閉じた。作業コピーの保存ファイルは操作前後で一致した。候補のAX一覧には可視領域のあるボタンが現れる。比較用に同じ文書・状態を揃えた5領域は各122,880画素で、画素差123〜145、色チャンネルの最大差4だった。[候補](../../local/juce-retirement-dec01/appkit-minimised-controls-proof.TKwlNq/candidate-matched-en2/) · [先行](../../local/juce-retirement-dec01/appkit-minimised-controls-proof.TKwlNq/prior-matched-en2/) · [画素差](../../local/juce-retirement-dec01/appkit-minimised-controls-proof.TKwlNq/strip-matched-crop-comparison.txt)

日本語900 pt・1×の独立ビューで、最小化ボタン面の初回障害、枠の倍率変更中の直前画面保持、復旧後の操作と900×582 pxの診断PNGを確認した。Velocityの48 kHz再生中にズームし、非無音30,626フレーム、停止後ピーク0、配送・コールバック・期限超過の欠落は各0件だった。[日本語での復旧と再生](../../local/juce-retirement-dec01/appkit-minimised-controls-proof.TKwlNq/candidate-workspace-ja1/)

候補264件と検証資料470件をCT2000X8へ保管し、全件のハッシュと展開後の署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-minimised-controls-2026-12-04.tsv)
