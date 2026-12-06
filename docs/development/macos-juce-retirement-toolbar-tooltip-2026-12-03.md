# ツールバーのツールチップ

2026-12-03（日本時間）。ツールチップの背景、枠、文字をReskiaで描き、親窓または浮動ツールバーのAppKitパネルに提示する。ホバー判定と時間は既存の処理を使う。診断PNGは保持中のパネルが提示するサーフェスから取得する。[ツールチップと診断](../../apps/desktop/src/Main.cpp) · [AppKitの一時パネル](../../apps/desktop/src/appearance/NativeDragPreview_mac.mm)

先行候補は `8dba4c3051e27eb6b47878f432af62eac76534dc540fa58a19fc237e53673342`。新規展開・署名を確認したarm64実行ファイルは `6b016026087d651e4860d9d22319bda7d05a92868ce6be57abfef50e3a645402`、ZIPは `14616e2567c01800914d858e1822f42cd662d7f705332765360081bc47972b62`。標準160件と互換159件のCTestが通過した。[候補のハッシュ](../../local/juce-retirement-dec01/toolbar-tooltip-signed.47VS51/sha256) · [標準CTest](../../local/juce-retirement-dec01/toolbar-tooltip-signed.47VS51/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/toolbar-tooltip-signed.47VS51/compat-ctest.log)

`Windows Focus Baseline.pro` でProject Treeボタンにポインターを置いた。英語2×のパネルは先行候補と同じ `(457,170)` の122×19 ptだった。浮動Standard Toolbarでは `(957,380)` の122×19 pt、日本語の1×／2×では151×19 ptだった。表示前後のフォーカスを保持し、同じボタンのクリックでTreeの閉鎖と再表示を確認した。表示時間の経過で閉じ、ポインターを離して戻すと再表示された。Projectのファイルは操作前後で一致した。[親窓](../../local/juce-retirement-dec01/toolbar-tooltip-proof.5WaQ80/final-tooltip-en2/) · [浮動Standard](../../local/juce-retirement-dec01/toolbar-tooltip-proof.5WaQ80/final-floating-toolbar-tooltip-en2/) · [日本語1×](../../local/juce-retirement-dec01/toolbar-tooltip-proof.5WaQ80/final-tooltip-ja1/) · [日本語2×](../../local/juce-retirement-dec01/toolbar-tooltip-proof.5WaQ80/final-tooltip-ja2/) · [表示時間](../../local/juce-retirement-dec01/toolbar-tooltip-proof.5WaQ80/final-tooltip-timeout-en2/)

英語2×の9,272画素を先行候補と比較し、字形と枠を含む1,515画素に差があった。親窓と浮動Standardの診断PNGを実画面と比較し、各9,272画素で最大差は1階調だった。英語1×の初回サーフェス作成障害後にツールチップを提示し、同じボタンのクリックを再試験した。[画素差](../../local/juce-retirement-dec01/toolbar-tooltip-proof.5WaQ80/final-tooltip-pixels.txt) · [初回障害](../../local/juce-retirement-dec01/toolbar-tooltip-proof.5WaQ80/final-tooltip-fault-en1/)

署名済み候補257ファイルと検証資料334ファイルをCT2000X8へ保管し、転送元とハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-toolbar-tooltip-2026-12-03.tsv)
