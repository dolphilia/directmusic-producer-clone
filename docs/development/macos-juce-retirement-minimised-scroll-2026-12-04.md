# 最小化欄の横スクロール

最小化欄の横スクロールをAppKit入力とReskiaのクラシック描画へ移した。AppKitがホイール、トラック、つまみ、左右矢印とAX操作を受ける。文書ボタンの並びとクリップは作業領域が管理する。標準の `Workspace.cpp` で `juce::Viewport` の直接参照は0件、比較構成は7件だった。AppKitスクロール部品のJUCEヘッダーと未定義シンボルは0件。[作業領域](../../apps/desktop/src/appearance/Workspace.cpp) · [AppKitスクロール部品](../../apps/desktop/src/appearance/AppKitHorizontalScrollbar_mac.mm) · [リンク監査](../../local/juce-retirement-dec01/appkit-minimised-scroll-arrows-signed.7XikWy/linkage/minimised-scroll-symbols.json)

署名済みarm64展開候補の実行ファイルは `8f758019ceb63dcd145561954ed7cb73c3970aefdca979c41bbdcdf95e3207c3`、ZIPは `c0049b000ac935c2f58cc89688daac3ea6d29c86bda17ce9cf92f3fd9b7c9187`。標準Releaseの160件と比較構成159件のCTestが通過した。アプリの静的リンクには `juce_graphics` 18、`juce_gui_basics` 5入力が残る。[候補とCTest](../../local/juce-retirement-dec01/appkit-minimised-scroll-arrows-signed.7XikWy/)

英語2×の `Windows Focus Baseline.pro` で7文書を最小化した。初期の位置318、ボタン上からのホイールで248、スクロールバーのAX矩形 (504,878) pt・1,096×17 ptは先行と一致した。左矢印で232、右矢印で248、左矢印の長押しで72へ移った。トラックをクリックすると0、つまみのドラッグで右端322、AX減分で306、増分で322、値指定で248へ戻った。枠外リリースの取消し、最小化した2文書へのAXPressで復元と閉鎖、素材の保持を確認した。[通常操作](../../local/juce-retirement-dec01/appkit-minimised-scroll-arrows-proof.0v5JpI/candidate-confirmed-en2/) · [位置の集計](../../local/juce-retirement-dec01/appkit-minimised-scroll-arrows-proof.0v5JpI/scroll-positions.txt)

初回候補では比較画像にあった左右矢印が欠けていた。矢印と先行と同じつまみの寸法を実装し、同じ位置の2領域を再比較した。各74,528画素のうち差は右端の41画素、色チャンネルの最大差は2だった。日本語1×で初回作成失敗から復旧し、英語2×→1×→2×では直前フレームとスクロール位置を保持して復旧した。[修正前の画素差](../../local/juce-retirement-dec01/appkit-minimised-scroll-arrows-proof.0v5JpI/comparison-before-arrows/) · [修正後の画素差](../../local/juce-retirement-dec01/appkit-minimised-scroll-arrows-proof.0v5JpI/scrollbar-pixels.txt) · [初回障害](../../local/juce-retirement-dec01/appkit-minimised-scroll-arrows-proof.0v5JpI/candidate-ja1/) · [倍率変更](../../local/juce-retirement-dec01/appkit-minimised-scroll-arrows-proof.0v5JpI/candidate-resize-en2/)

日本語900 pt・1×の独立子文書で900×582 pxの診断PNG、子文書枠の倍率変更からの復旧、48 kHz再生中のズームと停止を確認した。非無音31,117フレーム、停止後ピーク0、配送・コールバック・期限超過の欠落各0件だった。[独立子文書の再生と診断](../../local/juce-retirement-dec01/appkit-minimised-scroll-arrows-proof.0v5JpI/candidate-workspace-ja1/)

候補269件と検証資料602件をCT2000X8へ保管し、全件のハッシュと展開後の署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-minimised-scroll-2026-12-04.tsv)
