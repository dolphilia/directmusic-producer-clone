# Motif Lengthの数値欄

2026-12-01（日本時間）。段階2。浮動Propertiesから開くMotif Lengthを `TextEntryContent` に接続した。タイトル、ラベル、枠、ボタンは専用のReskiaビュー、選択と数値入力はAppKitが扱う。名前入力やExport Audioと同じウィンドウを使い、1〜999の検証とMotifの更新は従来の処理を使う。[共用ウィンドウ](../../apps/desktop/src/appearance/NativeEntryDialog.h) · [Motif Lengthの入口](../../apps/desktop/src/editors/ProducerProperties.cpp)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `362a1bb85f2a1a0cad7a90d8249e520fe484d48cb0c425a113a3b49d147cd9e3` |
| アドホック署名済みZIP | `c7265894cb4bc8d6728e5acedcf523ca3989650aa8f6666a564b4ac1797a3c88` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Motif Workflows.pro` | `8475c2a9ed401bb46f7d69527601d530b3f9641391dc46c6917741ff60cb8378` |
| 入力 `Motif Study.stp` | `e41fe81fa875394697bd58e1b059ea1b900304c61c805239a4afd92e508b4fab` |

先行候補はTree警告を移した `1ad100bc…`。新候補を空の場所に展開し、arm64と `codesign --verify --deep --strict`、専用ビューのコンパイル依存にJUCEヘッダーを含まないことを確認した。標準ReleaseのCTest全160件と比較構成の全159件が通過した。[候補と依存](../../local/juce-retirement-dec01/motif-length-candidate/) · [標準CTest](../../local/juce-retirement-dec01/motif-length-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/motif-length-compat-ctest.log)

`Motif Workflows.pro` の `Motif Study.stp` → `Motif Study` → `Motifs` → `accordion` を選び、浮動Propertiesの長さボタンを押した。日英1×／2×で1小節の事前選択、TabでOK、Shift＋Tabで入力欄、Escと元データの一致を照合した。英語2×で0を確定すると範囲外の警告が出て、Propertiesは1小節を保持した。窓は先行と同じ350×154 ptで、AppKitのAXは入力欄とボタンの各辺を1 pt広く報告した。英語2×の選択中の字形上端は先行より3画素下だった。診断PNGとのRGB成分差の最大値は表題周辺で1、選択中の入力欄で60だった。[先行画面](../../local/juce-retirement-dec01/motif-length-reference-en2/) · [事前選択・Tab・診断](../../local/juce-retirement-dec01/motif-length-tab-en2/) · [範囲外の警告](../../local/juce-retirement-dec01/motif-length-invalid-en2/) · [英語1×](../../local/juce-retirement-dec01/motif-length-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/motif-length-1x-ja/)

日英2×で `a002x5` を入力するとASCII数字3桁の `002` が残った。Returnで確定し、保存後に別プロセスで開くと2小節が全選択された。保存したStyleは日英と先行候補で全バイト一致し、対象Motifの `ptnh` の小節数と `rhtm` のゼロ行1件の追加だけが変わった。ProjectはStyle参照のサイズと更新時刻を揃えると入力・先行候補と一致し、他の設計ファイルは全バイト一致した。[英語の保存と復元](../../local/juce-retirement-dec01/motif-length-save-en2/) · [日本語の保存と復元](../../local/juce-retirement-dec01/motif-length-save-ja2-retry/) · [独立したRIFF照合](../../local/juce-retirement-dec01/motif-length-candidate/save-verification.json)

初回のサーフェス生成に失敗した場合はAppKitで状態を表示した。同じ画面の2×→1×→2×の生成失敗では直前のフレームを保持した。復旧後は表題周辺とボタン領域が全画素一致し、選択中の入力欄のRGB成分差は最大12だった。TreeのRenameの事前選択・取消しと、Export AudioのTab順・取消しも再試験した。[初回失敗](../../local/juce-retirement-dec01/motif-length-initial-en2/) · [倍率変更と復旧](../../local/juce-retirement-dec01/motif-length-resize-en/) · [TreeのRenameの回帰](../../local/juce-retirement-dec01/motif-length-tree-rename-regression-en2/) · [Export Audioの回帰](../../local/juce-retirement-dec01/motif-length-export-regression-en2/)
