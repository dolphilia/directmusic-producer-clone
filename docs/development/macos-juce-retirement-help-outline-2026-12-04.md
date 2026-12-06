# Help目次の階層と入力

標準のHelp目次は、製品が階層、展開状態、行矩形、選択、開閉入力とアクセシビリティの行を管理する。キーボード選択を既存の記事履歴へつなぎ、ページキーで移動した記事も履歴から辿れる。描画はReskia、スクロールと入力の仲介は共用ビューポートを使う。比較構成は既存のTreeViewを使う。[Help目次の実装](../../apps/desktop/src/appearance/HelpWindow.cpp)

arm64署名済み展開候補は `05c05e4eea6977937e034e8c7fb39c970a41e9207c64d3d09d283550a36e0684`、ZIPは `da8be20cddd76483fd68e8a7dba0d5e7a4129a9122c69ec6b742d691a956657c`。標準160件と比較159件のCTestが通過した。標準の製品オブジェクトで `TreeView` と `TreeViewItem` を生成する箇所はProject Treeに残った。配布候補には引き続き `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[署名候補と監査](../../local/juce-retirement-dec01/appkit-help-outline-signed.SgfuUh/) · [保管台帳](../../local/external-storage/juce-retirement-help-outline-2026-12-04.tsv)

英語2×で折りたたみと再展開、記事の選択、左矢印、Home・End、Page Downを操作し、9状態のAXと安定した8状態の2,956,848画素が先行と一致した。折りたたみ直後の1状態では、ルート行の描画に1,207画素、最大チャンネル差10の差を観測した。診断取得時の折りたたみ状態は先行と一致した。診断PNGは1,480 × 960 pxだった。日本語1×の初回作成失敗後の目次、検索の日本語IME、日英の印刷取消しと文書への復帰を確認した。[画素・AXと日英試験](../../local/juce-retirement-dec01/appkit-help-outline-verified.6gbbSz/comparison.txt)
