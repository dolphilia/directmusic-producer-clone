# macOSメニューへの切替と一覧の閉鎖

macOSのメニューを開くときとアプリを終了するときに、表示中のReskia／AppKitポップアップをAppKitから閉じる。子階層と入力監視も一緒に解除し、各一覧の既存の取消し処理へ渡す。[共用ポップアップの閉鎖](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm) · [主窓と終了処理](../../apps/desktop/src/Main.cpp)

署名済み展開候補のarm64実行ファイルは `f6389628094809fbe993f8dc1b30c2cbe23200ed916a02c6f31bb540db67cf5a`、ZIPは `2203313877afa3a15bb811a653721cdee19ef52cd929583e43b76d8d6edd79cd`。標準Releaseの160件と比較構成159件のCTestが通過した。[候補とCTest](../../local/juce-retirement-dec01/appkit-menu-dismissal-signed.cMiiyd/)

`Meter Study.pro` の主窓内Viewを `AXPress` で開き、そのままmacOSのFileに切り替えた。先行では主窓の一覧ウィンドウ `menu` が残り、候補では英語2×・日本語1×の両方で閉じた。macOSのFileでImportを確認し、Escの後に主窓のViewを再表示した。Viewを開いたままCmd+Qを送り、両方で終了コード0を確認した。英語の別試行では設定と参照Projectのファイルパネルを取り消し、編集後の保存確認を一度取り消して復帰した。再度Cmd+Qから破棄を選び、正常終了した。[先行での切替](../../local/juce-retirement-dec01/appkit-menu-dismissal-proof.BeS4OV/dismiss-reference-en2/) · [英語の切替](../../local/juce-retirement-dec01/appkit-menu-dismissal-proof.BeS4OV/dismiss-en2/) · [日本語の切替](../../local/juce-retirement-dec01/appkit-menu-dismissal-proof.BeS4OV/dismiss-ja1/) · [保存確認と終了](../../local/juce-retirement-dec01/appkit-menu-dismissal-proof.BeS4OV/edit-quit-en2/)

標準の `Main.cpp` は `juce::PopupMenu` 自身を直接参照しない。メニュー関連シンボルを直接参照する標準製品オブジェクトは6→5。描画専用57オブジェクトにJUCEヘッダーは0件で、製品の静的リンクは `juce_graphics` 18・`juce_gui_basics` 5オブジェクトだった。[リンク監査](../../local/juce-retirement-dec01/appkit-menu-dismissal-signed.cMiiyd/linkage/)

候補265件と検証資料69件をCT2000X8へ保管し、全件のファイルハッシュと展開バンドルの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-menu-dismissal-2026-12-04.tsv)
