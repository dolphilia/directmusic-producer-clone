# UIF-03-44 ピックアップ解除後のProjectを閉じて再読込

## 原版と比較条件

Windowsの観測では、保存後にProject行の `Close PickupLength` を選ぶと初回は異常終了した。本文にはイベント1000、`ntdll.dll`、例外 `0xc0000005`、オフセット `0x0004f2c9` とあり、原因は未特定。再起動後は両Partの追加2／0・ピックアップなし、Length 8秒、3音を再読込でき、同じProjectを閉じられた。図46・47は再読込したPart、図48はProject行のメニュー、図49は空のTreeとViewの4つのチェックを示す。Fileの終了項目名と未オープン時の無効状態はSEG-15の記録を補助にした。原版の実行ログ・SGP実体は手元のcheckoutにない。[観測本文](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#2つの-sequence-part-での表示と反映) · [図46](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-46-reopened-first.jpg) · [図47](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-47-reopened-second.jpg) · [図48](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-48-before-close-fault.jpg) · [図49](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-49-toolbar.jpg) · [SEG-15のFile](../../legacy/windows/docs/analysis/original-gui/figures/multi-76-reopen-mru-menu.jpg)

UIF-03-43の解除後の保存を複製した。macOS 15.6.1のRelease、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、96 pt／小節。図49のView構成に合わせ、Project Tree、Standard Toolbar、Status Bar、Transport Controlsを表示した。原版の障害記録を参照し、Macでは通常の終了と再読込を照合した。[比較用設定](../../local/evidence/ui-fidelity/UIF-03-44/prepare.py) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-44/original.sha256)

## 修正とGUI照合

修正前のMacはFileから正常に閉じられたが、Treeに仮の `Project1` が現れた。未オープン時はTreeの行を表示せず、Save ProjectとClose Projectを無効にした。明示的に新規作成した空のProjectはTreeに表示する。Fileに `Close Project PickupLength` を表示し、Project行の右クリックに `Save PickupLength` と `Close PickupLength` を追加した。両メニューは既存の保存・終了コマンドと保存確認を使う。アプリ内FileとProject行のポップアップは既存のメニュー描画を適用した。[実装](../../apps/desktop/src/Main.cpp) · [修正前のView](../../local/evidence/ui-fidelity/UIF-03-44/baseline-view.jpg) · [File](../../local/evidence/ui-fidelity/UIF-03-44/fixed-file-open.jpg) · [Project行](../../local/evidence/ui-fidelity/UIF-03-44/root-menu.jpg) · [閉じた後のFile](../../local/evidence/ui-fidelity/UIF-03-44/fixed-file-closed.jpg)

通常幅はFileをクリック、狭幅はFile内を下矢印とReturnで操作。Project行の右クリックでも正常に閉じた。Treeの行数0、子窓なし、再生無効、Viewの4項目のチェックを確認。狭幅では検証用コピーにピックアップを設定して終了確認を出し、Cancelで編集を保持した。Undoで元に戻し、保存後に閉じた。明示作成した空の `Project1` の行は表示され、Close Projectで消えた。各試験プロセスはその後の通常終了で終了コード0だった。[Viewの比較（左が原版）](../../local/evidence/ui-fidelity/UIF-03-44/closed-view-comparison.png) · [狭幅のView](../../local/evidence/ui-fidelity/UIF-03-44/narrow-view.jpg) · [保存確認](../../local/evidence/ui-fidelity/UIF-03-44/narrow-unsaved.jpg) · [空のProjectを新規作成](../../local/evidence/ui-fidelity/UIF-03-44/new-empty-project.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-44/accessibility.json)

## 別起動・保存と受入

終了後の設定を使って別プロセスを起動し、Treeが空のままなのを確認した。FileのOpen Projectから同じPROを選択。第1 Partは追加2・ピックアップ0、第2 Partは追加0・ピックアップ0、Clocktime 8秒・4小節、3音の格子を確認した。無変更のLength OKとSave Project後もSGPとPROは入力に全バイト一致した。SGPの実開始0・2112・9984 ticks、長さ191 ticks、音楽長12288 ticksと参照時間長80000000（100 ns単位）を独立解析した。[別起動直後](../../local/evidence/ui-fidelity/UIF-03-44/relaunch-empty.jpg) · [第1 Part](../../local/evidence/ui-fidelity/UIF-03-44/reopen-first.jpg) · [第2 Part](../../local/evidence/ui-fidelity/UIF-03-44/reopen-second.jpg) · [再読込後の格子](../../local/evidence/ui-fidelity/UIF-03-44/reopen-grid.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-44/verification.json)

別プロセスで先頭再生し、48 kHzのCore Audio callbackで20061非ゼロフレーム、12288 ticks・8.000秒での自然終了、終了後のピーク0を確認した。SMFと範囲WAVはUIF-03-43の対照と全バイト一致。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。[再演奏](../../local/evidence/ui-fidelity/UIF-03-44/reopened-callback.json) · [SMF](../../local/evidence/ui-fidelity/UIF-03-44/reopened.mid) · [範囲WAV](../../local/evidence/ui-fidelity/UIF-03-44/body.wav) · [CTest](../../local/evidence/ui-fidelity/UIF-03-44/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-44/release-archive.sha256)

図46〜49の終了・再読込・Viewを受入。Project行メニューはSaveとCloseを照合し、原版にある他項目とFileの全体構成は差として残る。空の状態でのMacのPropertiesは無効で、図49では項目が有効色。Windowsの異常終了と復旧は既存観測に基づき記録し、Windowsでの再試験と音響録音・聴取は未実施。次は6/8・1拍3分割でのStart at入力上限を照合する。
