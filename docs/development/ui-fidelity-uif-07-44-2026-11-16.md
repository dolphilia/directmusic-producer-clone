# UIF-07-44 PChannel 17を仮追加する

## 原版と比較入力

O。図69を目視した。96 DPIで448×227 px。候補17の状態で `Add >>` を1回押すと、右の一覧が8〜17に移り、末尾の `17 - 17` が青く選択される。左側の候補番号と名前は18になり、`<< Remove` が有効になる。ポインターは `Add >>` 上にあり、番号18は通常色で表示される。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#remap-と-pchannel-一覧) · [図69](../../legacy/windows/docs/analysis/original-gui/figures/evt-69-pchannel-17-pending.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-44/original.sha256)

L。UIF-07-43のProject2と幅別設定を複製した。1280 ptの変更前のReleaseでも17が選択され、候補と名前は18になった。押した直後にTabを入力しても `Add Next 16 >>` にフォーカス枠が出なかった。選択行の青は図69より暗かった。[比較入力](ui-fidelity-uif-07-43-2026-11-16.md#取消しと保存値) · [変更前の仮追加](../../local/evidence/ui-fidelity/UIF-07-44/baseline-wide-pending.jpg) · [変更前のTab直後](../../local/evidence/ui-fidelity/UIF-07-44/baseline-wide-after-tab.jpg)

## 仮追加とフォーカス

I・L。Mute用の選択色を変更し、`Add >>` を押した後は有効なAddボタンにフォーカスを戻した。1280 ptと900 ptで、1回のクリックで一覧末尾に `17 - 17` が追加され、8〜17が見える位置までスクロールした。候補欄と名前欄の18、青い選択行、`<< Remove` と2つの追加ボタンの有効状態を照合した。キーボードフォーカスは `Add >>` にあり、Tabで `Add Next 16 >>` へ、Shift＋Tabで `Add >>` へ移れた。Tab順はMacでの確認結果。選択行の中央値RGBは原版 `(0,120,216)`、変更前 `(15,92,172)`、修正後 `(16,109,204)`。タイトルバー、字形、ボタンの枠とフォーカス枠に外観差が残る。[Add後のフォーカス](../../apps/desktop/src/editors/PChannelListDialog.h#L51) · [1280 ptの仮追加](../../local/evidence/ui-fidelity/UIF-07-44/wide-pending.jpg) · [900 ptの仮追加](../../local/evidence/ui-fidelity/UIF-07-44/narrow-pending.jpg) · [900 ptのTab直後](../../local/evidence/ui-fidelity/UIF-07-44/narrow-after-tab.txt)

## 取消しと保存値

L・D。1280 ptはCancel、900 ptはEscで閉じた。TimelineのPChannel 2〜5と `X`・`6`、フォーカスとOffset 2.746秒を保持し、Option＋左右で4219→4220→4219 clocksと移動した。別プロセスで開き直すと、候補17が選択され、一覧末尾は `16 - 16` だった。`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` は入力と内容・更新時刻が一致した。Group 1のMute区間2件、PChannel 3の宛先6とOriginalへの復帰、PChannel一覧1〜16をRIFFでも照合した。Releaseのコンパイル・リンクとCTest 145件が成功した。[900 ptの取消し直後](../../local/evidence/ui-fidelity/UIF-07-44/narrow-cancelled-crop.png) · [別起動の一覧末尾](../../local/evidence/ui-fidelity/UIF-07-44/narrow-reopen-bottom.txt) · [画像とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-44/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-44/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-44/ctest-release.log)

図69を目視し、MarkerとMute資料は累計23/27。次は図70に沿って17を仮追加した直後にCancelを押し、Timelineと表示位置への復帰を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-70-pchannel-17-cancel.jpg)
