# UIF-07-42 Remap済みセルのメニュー

## 原版と比較入力

O。図67を目視した。96 DPIのメニューは277×337 pxで、13項目と5本の区切り線がある。第2小節第2拍のPChannel 3では `Clear Remap` と `Mute PChannel 3`、`Unmute PChannel 3`、`Clear PChannel 3` が有効。編集4項目と `Delete` は灰色で、`Paste` には灰色の右矢印がある。最下段の `Delete Track(s)` は有効。図の範囲はメニュー外枠までで、原版のポップアップとクリックの相対位置は保留とした。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#remap-と-pchannel-一覧) · [図67](../../legacy/windows/docs/analysis/original-gui/figures/evt-67-remap-existing-menu.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-42/original.sha256)

L。UIF-07-41のProject2と幅別の設定を複製した。変更前の1280 ptのReleaseで宛先 `6` を表示するセルを右クリックすると、`Clear Remap` と通常の `Delete` が有効だった。Esc後の時刻線は第2小節第2拍の頭 `2:2:0`、Offset `00:00:02.500` に移った。[比較入力](ui-fidelity-uif-07-41-2026-11-16.md#保存と別起動) · [変更前のメニュー](../../local/evidence/ui-fidelity/UIF-07-42/baseline-menu-crop.png) · [変更前のEsc直後](../../local/evidence/ui-fidelity/UIF-07-42/baseline-escaped.txt)

## 項目、位置とEsc後の操作

I・L。Remap済みのセルを開くときはクリック位置でセルを選択し、`Remap PChannel...` の開始時刻は通常の右クリックで拍頭を使う。1280 ptと900 ptの両幅で277×337 pt、クリックの約1.5 pt下に開いた。13項目の順序、ショートカット、5本の区切りと `Paste` の矢印を画像で照合した。下キーで `Remap PChannel...` から `Clear Remap` とPChannel 3の3操作へ順に移れた。灰色になった通常の `Delete` をクリックしてもメニューは開いたままだった。共通のトラック削除が未接続のため `Delete Track(s)` の有効状態は保留。枠、字形とメニューを表示した直後の選択色にも差が残る。[クリック位置と開始時刻](../../apps/desktop/src/editors/Timeline.cpp#L5751) · [1280 ptの無効項目](../../local/evidence/ui-fidelity/UIF-07-42/wide-disabled-crop.png) · [900 ptのClear Remap](../../local/evidence/ui-fidelity/UIF-07-42/narrow-key-1-crop.png)

L。Escで閉じた直後は両幅で `2:2:379`、Offset `00:00:02.746` を保持した。Option＋左右がそのまま効き、4219→4220→4219 clocksと移動できた。1280 ptの `Remap PChannel...` は第2小節第2拍を示し、取消しで同じ位置へ戻った。900 ptではPChannel 2のOriginalへの復帰イベントで通常の `Delete` が有効、PChannel 4の空セルでは `Delete` と `Clear Remap` が無効で、どちらも第2小節第3拍の頭を選んだ。[Esc直後](../../local/evidence/ui-fidelity/UIF-07-42/narrow-escaped.txt) · [Esc後のOption＋右](../../local/evidence/ui-fidelity/UIF-07-42/narrow-right.txt) · [Remapの開始位置](../../local/evidence/ui-fidelity/UIF-07-42/wide-remap-dialog.txt) · [空セルのメニュー](../../local/evidence/ui-fidelity/UIF-07-42/narrow-p4-empty-menu.txt)

## 保存と別起動

L・D。Esc直後と別起動で、PChannel 2〜5、PChannel 2の2箇所の `X`、PChannel 3の第2小節第2拍からの `6` を照合した。`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` は入力とバイト列・更新時刻が一致した。Group 1のMute区間2件、PChannel 3から6へのRemapとOriginalへの復帰、PChannel一覧1〜16をRIFFでも確認した。Releaseのコンパイル・リンクとCTest 145件が成功した。[900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-42/narrow-reopened-crop.png) · [画像とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-42/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-42/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-42/ctest-release.log)

図67を目視し、MarkerとMute資料は累計21/27。次は図68に沿って、同じRemap済みセルから `Add/Remove PChannels...` を開く。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-68-add-remove-pchannels.jpg)
