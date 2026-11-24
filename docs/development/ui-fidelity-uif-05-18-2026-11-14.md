# UIF-05-18 Instrument ArticulationのVolume Releaseを確定する

## 原版の観測

O。DirectMusic Producer 5.3.0.900で、Volume Releaseを1.200秒にした直後と、保存したDLPの再読込後の画像を1枚ずつ目視した。Attack欄は0.001秒。白いグラフは約400×98 pxで、赤いAttackと黒いSustainに続き、青い点から右下へ約66 px幅の減衰線が伸びる。調査資料の換算値はAttack約0.001499秒、Release約1.199522秒。[原版の調査](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#同じノートと範囲で保存再生) · [確定直後](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-25-release-commit.jpg) · [原版の再読込](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-60-probe-release-instrument.jpg)

## 修正とGUI照合

L。UIF-05-17の合成Ocarinaを作業用に複製した。変更前のMac版は1.200秒を確定できたが、青線が約430 ptのグラフのほぼ全幅を占めた。原版画像を基準に、白い領域を1280 ptで約402×98 ptにし、Release 1.200秒で青線が右端の約66 ptを占めるようにした。900 ptでは白い領域に約396 ptの幅を使う。最小7.2秒の描画範囲を使い、長い値ではSustainの領域が残るように拡張する。これは観測画像を基にした近似で、Windows版の描画方式は未確認。Attack、Decay、Releaseのラベルに対応する色を付け、グラフと数値欄の位置も合わせた。原版のDelay／Hold、副入力欄と下部スライダー群は未実装。[変更前](../../local/evidence/ui-fidelity/UIF-05-18/base-committed.jpg) · [1280 ptの再読込](../../local/evidence/ui-fidelity/UIF-05-18/main-reopen-volume.jpg) · [900 ptの再読込](../../local/evidence/ui-fidelity/UIF-05-18/narrow-reopen-volume.jpg) · [GUI実装](../../apps/desktop/src/editors/DlsEditor.cpp)

macOS 15.6.1、Retina 2×の1280／900 ptで、2.400を入力してEscで0.001へ戻し、1.200をEnterで確定した。確定後はフォーカスが数値欄からグラフに移り、直後のCommand-ZでReleaseと線が0.001相当に戻った。Redoで1.200に戻し、Command-Sで保存した。その後、各保存物を別プロセスで開き、Attack 0.001、Release 1.200と青い減衰線を復元した。親窓の画像は2560×1656／1800×1656 px。[確定](../../local/evidence/ui-fidelity/UIF-05-18/main-committed.jpg) · [Undo](../../local/evidence/ui-fidelity/UIF-05-18/main-undo.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-05-18/narrow-reopen.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-18/ax.json)

## 保存値と再生

D。Instrumentの有効な静的EG1 Release接続を特定し、その `lScale` のみを編集する。該当接続がない場合はRelease接続を追加する。保存した合成DLPの差は `art1` 内の4バイトのみで、値20,685,867を秒へ逆算すると約1.199999996秒。別起動用DLPも一致し、Attack、Region、ループとPCM、PROの全バイトを保持した。複数ブロックを含む対照では、最後の有効な静的Releaseだけが変わり、モジュレーション、拡張ヘッダーと末尾データを保持した。既存接続がない場合の追記も確認した。[形式実装](../../modules/formats/src/dls_edit.cpp) · [形式の対照](../../local/evidence/ui-fidelity/UIF-05-18/check.cpp) · [独立照合](../../local/evidence/ui-fidelity/UIF-05-18/verification.json)

別プロセスのオフラインレンダーで保存済みDLPを読み、48 kHzのC#7でNote Offを24,000フレームに置いた。入力DLPとNote Off前の出力は一致し、保存版の最後の非ゼロフレームは81,598だった。WAVを独立に読み、81,600以降の無音を確認した。Core Audioの別起動プローブはDLSの発音と再試聴を検出したが、Stop後0.5秒時点に音が残り、既存プローブの無音条件は不合格だった。実音の録音・聴取は未実施。ReleaseビルドとCTest 145件は成功した。[オフラインWAV](../../local/evidence/ui-fidelity/UIF-05-18/reopen-offline.wav) · [レンダー記録](../../local/evidence/ui-fidelity/UIF-05-18/render.log) · [Core Audioプローブ](../../local/evidence/ui-fidelity/UIF-05-18/audio-reopen.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-18/ctest-release.log)

Volume Releaseの確定、グラフ、履歴、保存と復元を受入。次は同じReleaseを使い、ForwardとLoop and Releaseの切替・保存を照合する。
