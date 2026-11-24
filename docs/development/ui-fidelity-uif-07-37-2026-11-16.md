# UIF-07-37 Remapの入力欄で宛先PChannel 6を指定する

## 原版と比較入力

O。図62を目視した。96 DPI、343×150 pxの `Remap PChannel` ダイアログ。`Remap PChannel 3 (3) to:` の枠内にある数字欄と宛先名がともに `6`。数字には青い選択の塗りがなく、開始位置は `Starting at Measure 2, Beat 2.`、下段に `OK` と `Cancel` がある。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#remap-と-pchannel-一覧) · [図62](../../legacy/windows/docs/analysis/original-gui/figures/evt-62-remap-higher-input.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-37/original.sha256)

L。UIF-07-36で保持したProject2を幅別に複製し、同じRelease実行ファイルをRetina 2×で開いた。第2小節第2拍のPChannel 3を右クリックし、`Remap PChannel...` を選んだ。両幅で初期値 `1` が選択された。[比較入力](ui-fidelity-uif-07-36-2026-11-16.md#保存値と判定) · [1280 ptの初期選択](../../local/evidence/ui-fidelity/UIF-07-37/wide-initial.txt)

## 宛先6と取り消し

L。1280 ptでは数字欄にフォーカスを合わせ、選択を確認して `6` を貼り付けた。900 ptでは上スピン5回で `6` にし、右キーで選択を解除した。両幅で数字欄と宛先名の表示は `6`、フォーカスは数字欄にあり、青い選択の塗りは消えていた。343×150 ptの枠内にPChannel 3と第2小節第2拍が表示され、`OK` は有効だった。1280 ptではTabで `OK` に移動し、値 `6` を確認した。[1280 ptの貼り付け](../../local/evidence/ui-fidelity/UIF-07-37/wide-paste.jpg) · [900 ptの確定前](../../local/evidence/ui-fidelity/UIF-07-37/narrow-six.jpg) · [OKへのTab移動](../../local/evidence/ui-fidelity/UIF-07-37/wide-tab-ok.txt)

L。1280 ptはEsc、900 ptは `Cancel` で取り消し、Timelineの `2:2:0`、Offset `00:00:02.500` に戻った。両幅でOption＋→／←により3840→3841→3840 clocksと移動し、再表示時は初期値 `1` が選択された。900 ptの別試行でComputer Useから数字キー `6` を送ると空欄になり、Esc送出直後も窓が表示されていた。`Cancel` で取り消してからスピンの試行を行った。数字キーの直接入力と、その試行直後のEscは保留。[Esc後](../../local/evidence/ui-fidelity/UIF-07-37/wide-escape.txt) · [Cancel後](../../local/evidence/ui-fidelity/UIF-07-37/narrow-cancel.txt) · [再表示時の選択](../../local/evidence/ui-fidelity/UIF-07-37/narrow-reopen-initial.txt) · [数字キー試行](../../local/evidence/ui-fidelity/UIF-07-37/narrow-digit.txt)

## 保存値と判定

L・D。両幅で `Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容と更新時刻が入力と一致した。PChannel 3のRemapは0件、PChannel 2のMute区間は3840〜4608と5376〜6144 clocks、PChannel一覧は1〜16。使用した実行ファイルはUIF-07-36と一致し、Releaseビルドを確認してCTest 145件が成功した。[画面とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-37/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-37/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-37/ctest-release.log)

図62を目視し、MarkerとMute資料は累計16/27。確定前の宛先 `6`、フォーカス、対象・時刻、OKの有効状態と取り消しを既存実装で受入。タイトルバー、字形、枠線の細部に差が残る。次は図63に沿ってRemapを確定し、Timelineの `6` と保存値を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-63-remap-applied.jpg)
