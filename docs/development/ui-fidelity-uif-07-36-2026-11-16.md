# UIF-07-36 PChannel 3のRemapダイアログを開く

## 原版と比較入力

O。図61を目視した。96 DPIの343×150 pxの窓で、`Remap PChannel 3 (3) to:` の囲み枠に `PChannel:`、スピン付きの数字欄、宛先名 `1`、`Starting at Measure 2, Beat 2.` が並ぶ。数字欄の初期値 `1` が選択され、下段は左が `OK`、右が `Cancel`。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#remap-と-pchannel-一覧) · [図61](../../legacy/windows/docs/analysis/original-gui/figures/evt-61-remap-dialog.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-36/original.sha256)

L。UIF-07-35でPChannel 2の2拍を保存したProject2を幅別に複製した。変更前のReleaseではPChannel 3と開始位置、選択済みの初期値 `1` が正しかった。開始位置の下に横長の編集欄があり、囲み枠・スピン・宛先名欄は表示されていなかった。[比較入力](ui-fidelity-uif-07-35-2026-11-16.md#始点の時刻線と保存) · [変更前の画面](../../local/evidence/ui-fidelity/UIF-07-36/baseline-dialog.jpg) · [変更前の選択](../../local/evidence/ui-fidelity/UIF-07-36/baseline-dialog.txt)

## 配置、初期選択と取り消し

I・L。Remapの窓を共通部品で組み直した。1280／900 ptの両幅で外寸343×150 pt、枠内の `Remap PChannel 3 (3) to:`、第2小節第2拍、初期値 `1` の選択、宛先名 `1` とボタンの配置を確認した。1280 ptではTabで数字欄から `OK`、`Cancel` の順に移動した。900 ptでは上・下キーで `1→2→1`、上スピンで `2` になり、宛先名も `2` になった。宛先名欄は読み取り専用で、名前が登録されていない場合は番号を表示する。[実装](../../apps/desktop/src/editors/Timeline.cpp#L306) · [1280 pt](../../local/evidence/ui-fidelity/UIF-07-36/wide-dialog-face.jpg) · [900 pt](../../local/evidence/ui-fidelity/UIF-07-36/narrow-dialog-face.jpg) · [Tabでの移動](../../local/evidence/ui-fidelity/UIF-07-36/wide-tab-cancel.txt) · [スピンでの更新](../../local/evidence/ui-fidelity/UIF-07-36/narrow-spin-up.jpg)

L。両幅でEscと `Cancel` からTimelineに戻り、開き直すと初期値 `1` が再び選択された。時刻表示は `2:2:0`、Offset `00:00:02.500`。取り消し直後にOption＋→／←でカーソルを3840→3841→3840 clocksと移動できた。Computer Useから数字キーを送る試行では変更前と変更後の両方で空欄になったため、数字キーの直接入力は保留とした。[Esc後](../../local/evidence/ui-fidelity/UIF-07-36/narrow-escape.txt) · [再表示の初期値](../../local/evidence/ui-fidelity/UIF-07-36/narrow-reopen-dialog.txt) · [復帰後のキー入力](../../local/evidence/ui-fidelity/UIF-07-36/narrow-cursor-right.txt) · [変更前の数字キー試行](../../local/evidence/ui-fidelity/UIF-07-36/baseline-input-digit.txt) · [変更後のテンキー試行](../../local/evidence/ui-fidelity/UIF-07-36/wide-keypad-probe.txt)

## 保存値と判定

L・D。全コピーで `Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容と更新時刻が入力と一致した。PChannel 3のRemapは0件、PChannel 2のMuteは3840〜4608と5376〜6144 clocks。PChannel一覧1〜16を保持した。Releaseのコンパイル・リンクとCTest 145件が成功した。[画面とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-36/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-36/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-36/ctest-release.log)

図61を目視し、MarkerとMute資料は累計15/27。外寸、初期値と選択、対象と時刻、ボタン配置、取り消しを両幅で受入。macOSのタイトルバー、字形と枠線の細部に差が残る。次は図62の宛先 `6` を指定した状態を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-62-remap-higher-input.jpg)
