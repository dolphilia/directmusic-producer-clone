# ウィンドウ内のメニュー行とFile

2026-12-03（日本時間）。メニュー行の背景、下線、見出し、選択色、最大化した文書のアイコンを一枚のReskia面で描く。既存のメニュー部品から表示状態と矩形を受け取り、クリック、キーボード、コマンドとAXを同じ部品で扱う。FileとImportの白地、枠、項目、ショートカット、区切り線、展開矢印もReskiaで描き、AppKitに提示する。OSのファイルパネルは従来の入口から開く。[メニュー行とモデル](../../apps/desktop/src/Main.cpp) · [ポップアップの提示](../../apps/desktop/src/appearance/NativePopupMenuLook.h)

比較には `ee1c56745f6be8b9063d995a5676821660d7631cca1fe02086fd782cd541253a` を使った。今回の署名済みarm64実行ファイルは `008406482aa8f624624995d9cdfd3217bbd9f0485809c253d3fbb873817bda21`、ZIPは `7ec5868e5d685c7c02e0508a121b45f2d24d61809c64014a6c46a1437837d774`。新規展開後に署名を照合し、標準160件と比較159件のCTestを確認した。[候補のハッシュ](../../local/juce-retirement-dec01/main-file-menu-signed.u33kTP/sha256) · [標準CTest](../../local/juce-retirement-dec01/main-file-menu-signed.u33kTP/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/main-file-menu-signed.u33kTP/compat-ctest.log)

`Windows Focus Baseline.pro` の作業コピーで英語1280 pt・2×と日本語900 pt・1×を比較した。6つの見出しのAX矩形は各言語で先行候補と一致した。クリックしたViewからFileへのポインタ移動、Treeにフォーカスを戻してCmd＋Eで開くEdit、Esc、最大化した子窓のアイコンと復元を確認した。メニュー行の診断PNGは親窓タイトルを含まないため、画面画像の上端から28 ptを除いて比較した。英語25,004画素、日本語6,251画素で差は最大1階調。日本語のリサイズ障害後も見出しを開けた。[日英の見出しと矩形](../../local/juce-retirement-dec01/main-menu-file-accepted.zOfKTu/) · [診断と画面の画素比較](../../local/juce-retirement-dec01/main-menu-file-accepted.zOfKTu/signed-menu-pixels.txt)

FileからImportを開くと、通常の作業領域で項目がツールバーや文書に隠れずに表示された。ImportのWAVとFileのOpenから開いたmacOSパネルはCancelで閉じ、Fileを開き直して `Velocity.sgp` を保存した。試験前後でProjectと全子文書のバイト列が一致した。日本語の初回障害と、AppKit子文書を併用した英語2×から1×への倍率変更障害の後にも操作できた。`--snapshot-timeline-menu` で採取したImportの英語2×とFileの日本語1×は、実画面との比較で差が最大1階調だった。[英語とImportの診断](../../local/juce-retirement-dec01/main-menu-file-accepted.zOfKTu/accepted-en2-popup-actions/) · [日本語と初回障害](../../local/juce-retirement-dec01/main-menu-file-accepted.zOfKTu/accepted-ja1-popup-initial/) · [AppKit子文書と倍率変更](../../local/juce-retirement-dec01/main-menu-file-accepted.zOfKTu/accepted-en2-popup-appkit-resize/)

英語2×でFileの各行の幅318 ptと高さ22 ptは先行候補と一致した。この候補のImport行は先行より左端が2 pt右、幅が4 pt広い。次のドロップダウン候補でサブメニューの外枠とヒット矩形を合わせ、Edit、View、Window、Add-Ins、Help、Chordmapと子窓メニューを照合する。[先行候補の矩形](../../local/juce-retirement-dec01/main-menu-file-accepted.zOfKTu/compare-en2-popup-actions/import.items.ax) · [今回の矩形](../../local/juce-retirement-dec01/main-menu-file-accepted.zOfKTu/accepted-en2-popup-actions/import.items.ax)

署名済み候補と検証資料はCT2000X8へ保管した。[保管台帳](../../local/external-storage/juce-retirement-main-menu-file-2026-12-03.tsv)
