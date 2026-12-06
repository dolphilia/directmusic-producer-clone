# Project Treeの行メニュー

2026-12-03（日本時間）。Project Treeの右クリックとShift＋F10から開く親子メニューを共用のReskia描画に接続した。ドックと浮動Treeの前面ウィンドウに表示し、既存のTreeが選択とコマンドを扱う。[Project Treeのメニュー](../../apps/desktop/src/Main.cpp) · [共用ポップアップ](../../apps/desktop/src/appearance/NativePopupMenuLook.h)

先行候補はarm64 `11472bc228380559a8327fc33588c21189b3bd0dbc6b9cc7873714b0f0b14936`。新規展開・署名を確認した候補は `f23c9440c655959d0511c38364055409bf480274e91e054e6a6be6872f13da01`、ZIPは `0dc7f1a7bbc8138ea7f3e1b00f2b92dc58b24ccfbaf0a72730ccebeaeefa396e`。標準160件と互換159件のCTestが通過した。[候補のハッシュ](../../local/juce-retirement-dec01/project-tree-context-menu-signed.AdRHei/sha256) · [標準CTest](../../local/juce-retirement-dec01/project-tree-context-menu-signed.AdRHei/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/project-tree-context-menu-signed.AdRHei/compat-ctest.log)

`Windows Focus Baseline.pro` のルートでSort Treeを開き、最初のEscで子を閉じ、次のEscで親を閉じた。by File Sizeにすると7件のSegmentが実ファイルの昇順になり、by Filenameで元の並びに戻った。DenseStripsのShift＋F10からRenameを選び、Tree Menu Proofを確定した。Save Projectの確認後に保存したSGPは先行と全バイト一致し、別起動で文書名を復元した。[ドックの操作](../../local/juce-retirement-dec01/project-tree-context-menu-proof.VEnO4N/final-tree-docked-en2/) · [実ファイルのサイズ順](../../local/juce-retirement-dec01/project-tree-context-menu-proof.VEnO4N/size-order.txt) · [別起動](../../local/juce-retirement-dec01/project-tree-context-menu-proof.VEnO4N/final-tree-reopened-en2/)

ドックからドラッグして浮動Treeを開き、同じルートの親子メニューを表示した。英語2×の子メニューはドック・浮動で各20,564画素を比較し、診断PNGと実画面のRGB最大差は1だった。日本語900 ptの1×／2×でも子と親のEscを確認し、英語1×では初回サーフェス障害の後に表示と取消しを再試験した。[浮動Tree](../../local/juce-retirement-dec01/project-tree-context-menu-proof.VEnO4N/final-tree-floating-en2/) · [画素照合](../../local/juce-retirement-dec01/project-tree-context-menu-proof.VEnO4N/diagnostic-pixels.txt) · [日本語1×](../../local/juce-retirement-dec01/project-tree-context-menu-proof.VEnO4N/final-tree-ja1/) · [日本語2×](../../local/juce-retirement-dec01/project-tree-context-menu-proof.VEnO4N/final-tree-ja2/) · [初回失敗のログ](../../local/juce-retirement-dec01/project-tree-context-menu-proof.VEnO4N/final-tree-fault-en1/runtime.log)

署名済み候補257ファイルと検証資料778ファイルをCT2000X8へ保管し、転送元とハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-project-tree-menus-2026-12-03.tsv)
