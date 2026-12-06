# Project Treeの改名・ドラッグ・選択表示の行座標

標準のTreeで、表示と同じ行座標を右クリック、キーボードメニュー、改名欄、ドラッグ像の起点に使う。ドラッグ先の検索は展開中の行を辿り、挿入線とフォルダーの枠には開いた子孫を含む範囲を使う。長い項目名を表示する横スクロールも同じ行矩形を使う。通常の選択・開閉とAX、ビューポートの入力は既存のTreeViewを経由する。[Project Treeの実装](../../apps/desktop/src/Main.cpp)

| 展開候補 | 実行ファイル SHA-256 | ZIP SHA-256 |
| --- | --- | --- |
| 改名・メニュー・ドラッグ像 | `c598cde606bd9be669cb3bc939bb4b12039104227a64ec5ac36ed7876e943c30` | `49ba739efec7bcff7444d101400f83d61dcb29682de767abe20f0d46b8372a82` |
| ドロップと長い行 | `6a6e4bc7df5dad79e06322a920e622471cf5ab74ded90cb23771fb7de6a6daea` | `f58211d48b16d62a6a68bc149c5f57e7a708358b99dfad897f96feec1940d9a6` |

候補はどちらもarm64で、標準160件と比較159件のCTestが通過した。各候補の標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。描画専用59オブジェクトのJUCEヘッダー参照は0件。両候補と操作記録をCT2000X8へ保管し、配布候補の署名と保管全件のハッシュを確認した。[改名候補の監査](../../local/juce-retirement-dec01/appkit-project-tree-row-anchors-signed.md4bmw/) · [ドロップ候補の監査](../../local/juce-retirement-dec01/appkit-project-tree-drop-layout-signed.Of6j2c/) · [改名候補の保管台帳](../../local/external-storage/juce-retirement-project-tree-row-anchors-2026-12-04.tsv) · [ドロップ候補の保管台帳](../../local/external-storage/juce-retirement-project-tree-drop-layout-2026-12-04.tsv)

英語2×で、選択・改名の開閉・ドラッグ取消しと縦横スクロールの10状態、計1,547,776画素とAXが先行と一致した。右クリックの並び替えとShift＋F10の改名を含む7メニューでAXの内容と矩形が一致した。改名済みSGPは両候補で同じ `3e4d93c6…` となり、別起動で改名を確認した。先行候補の並び替え試験は、前面化後に改名項目を押す自動操作を再試行した。浮動Treeの開閉、日本語1×の初回復旧、参照Projectの表示と閉鎖も実行した。[画素・AXと保存の記録](../../local/juce-retirement-dec01/appkit-project-tree-row-anchors-proof.iLcr5H/)

ドロップ候補では移動の保持・取消し・確定とOption操作でのコピーを比較し、フォルダーの7状態と深いDLS階層の4状態で計2,025,248画素とAXが直前候補と一致した。元とコピーのファイル内容、両軸スクロールの往復、日本語1×の浮動Treeでの矢印移動を照合した。[ドロップと両軸スクロール](../../local/juce-retirement-dec01/appkit-project-tree-drop-layout-proof.zFXmXH/comparison.txt)

同時に、独立Waveの音量つまみの移動範囲を保持し、描画レールの端を先行と同じ位置へ合わせた。改名候補で保持・解放を含む3状態のAXと189,390画素が先行と一致した。51.4 dBを保存・別起動し、WVPは先行と同じ `c27732e7…` だった。[Waveの再試験](../../local/juce-retirement-dec01/appkit-project-tree-drop-layout-proof.zFXmXH/sample/)
