# UIF-03-55 Clocktimeの対照文書を保存してProjectを閉じた後のView

## 原版と比較条件

原版の図43ではClocktime 1.500秒・Start 768 ticksの対照文書を保存してProjectを閉じている。Treeと灰色の作業領域は空で、ViewのProject Tree、Standard Toolbar、Status Bar、Transport Controlsにチェックがある。資料本文と掲載図を根拠とし、Windowsでの再試験は未実施。[原版の観測記録](../../legacy/windows/docs/analysis/original-gui/seg-10-meter-clock.md#別プロセスでの再読込と先頭再生) · [図43](../../legacy/windows/docs/analysis/original-gui/figures/seg-meter-clock-43-final-view.jpg) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-55/original.sha256)

UIF-03-54のClocktime側のProjectとView設定を検証用に複製した。Releaseを1280 ptと900 ptで開き、TreeからSegment1を開いた。F11のPropertiesでLength `0:01:500` とStart at `1:3:1:0` を確認し、Propertiesを閉じて保存した。アプリ内のFileからClose Project MeterClockを選び、保存確認ダイアログを挟まず空の本体に戻った。[保存前のProperties](../../local/evidence/ui-fidelity/UIF-03-55/main-properties.jpg) · [画面と操作の記録](../../local/evidence/ui-fidelity/UIF-03-55/accessibility.json)

## 照合結果

両幅で空のTreeと灰色の作業領域、標準ツールバー、Transport Controls、Status Barを確認した。Primaryは `No primary`、PlayとPlay From Startは無効、ElapsedとOffsetはともに0。アプリ内のViewを開くと図43と同じ4項目にチェックが付き、ほかの表示項目はオフだった。別プロセスをProject指定なしで起動しても同じ4項目を確認した。[図43との比較](../../local/evidence/ui-fidelity/UIF-03-55/view-comparison.png) · [別起動のView](../../local/evidence/ui-fidelity/UIF-03-55/reopen-view.jpg)

別プロセスのOpenから狭幅側のMeterClock.proを選び、Segment1のLengthとStart atを再確認して保存した。RIFFの `segh` は音楽長2304 ticks、Start 768 ticks、参照時間長15000000（100 ns単位）、参照時間長フラグ1。両幅のPROと2つのSGPはUIF-03-54の比較用ファイルと全バイト一致した。[別起動のProperties](../../local/evidence/ui-fidelity/UIF-03-55/reopen-properties.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-55/verification.json)

図43の終了操作と表示状態を既存実装で受入。原版では空の状態でもPropertiesが有効色で表示され、Macでは無効色だった。Mac側には `No primary` とゼロ時刻の明示、Windowメニュー、View末尾のZoom In／OutとTransportがある。Releaseの構成・ビルドとCTest 144件、候補ZIPと収録実行ファイルの一致を確認した。今回の照合範囲は保存・終了・表示状態で、音声は未試験。[CTest](../../local/evidence/ui-fidelity/UIF-03-55/ctest-release.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-03-55/release.sha256)
