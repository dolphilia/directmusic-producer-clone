# UIF-07-43 Add/Remove PChannelsを開く

## 原版と比較入力

O。図68を目視した。96 DPIで448×227 px。左の `Add PChannel` 枠には番号欄と上下スピン、その下に名前欄、右寄りに `Add >>`、`Add Next 16 >>`、`<< Remove` がある。番号欄の `17` が選択され、名前欄には `17`、`<< Remove` は無効。右は `PChannels:` の番号・名前一覧で、先頭から `1 - 1`〜`10 - 10` が見える。OKとCancelは右下に並ぶ。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#remap-と-pchannel-一覧) · [図68](../../legacy/windows/docs/analysis/original-gui/figures/evt-68-add-remove-pchannels.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-43/original.sha256)

L。UIF-07-42のProject2を幅別に複製し、宛先 `6` のRemap済みセルから開いた。変更前は410×252 ptで、左側に一覧とRemove、右側に番号と追加ボタンを表示した。候補は17で、フォーカスはダイアログ本体にあった。[比較入力](ui-fidelity-uif-07-42-2026-11-16.md#保存と別起動) · [変更前の画面](../../local/evidence/ui-fidelity/UIF-07-43/baseline-dialog.jpg) · [変更前のフォーカス](../../local/evidence/ui-fidelity/UIF-07-43/baseline-dialog.txt)

## 配置と初期入力

I・L。Mute用の配置を448×227 ptにし、左に番号欄・スピン・名前欄と3つの操作、右に12 pt行の一覧と専用スクロールを配置した。登録名はProjectのPChannel名を使い、名前が空なら番号を表示する。1280 ptと900 ptで番号欄の17が選択され、`Add >>` と `Add Next 16 >>` が有効、`<< Remove` が無効だった。1280 ptではスピンで17→18→17と動かして名前欄の更新を確認した。右の一覧は1〜10が見え、下に送ると7〜16を表示した。900 ptでは上下キーで17→16→17と動かし、既存の16で追加2項目が無効になることを確認した。原版との差はネイティブタイトルバー、字形と枠の濃淡に残る。[Mute用の配置](../../apps/desktop/src/editors/PChannelListDialog.h) · [1280 ptのダイアログ](../../local/evidence/ui-fidelity/UIF-07-43/wide-spin-down.jpg) · [900 ptの初期表示](../../local/evidence/ui-fidelity/UIF-07-43/narrow-initial-crop.png) · [900 ptの選択テキスト](../../local/evidence/ui-fidelity/UIF-07-43/narrow-dialog.txt) · [一覧末尾](../../local/evidence/ui-fidelity/UIF-07-43/wide-list-bottom.jpg)

## 取消しと保存値

L・D。1280 ptはCancel、900 ptはEscで閉じた。両幅でTimelineへフォーカスが戻り、PChannel 2〜5と `X`・`6`、時刻線とOffset 2.746秒を保持した。直後のOption＋左右で4219→4220→4219 clocksと移動した。別プロセスで同じ入口を開き、一覧の先頭と候補17の選択を再確認した。`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` は入力と内容・更新時刻が同じで、RIFFのMute区間2件、PChannel 3から6へのRemapとOriginalへの復帰、PChannel一覧1〜16を保持した。[900 ptの復帰](../../local/evidence/ui-fidelity/UIF-07-43/narrow-cancelled-crop.png) · [取消し直後のフォーカス](../../local/evidence/ui-fidelity/UIF-07-43/narrow-cancelled.txt) · [画像とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-43/verification.json)

L。共用するBandとToolGraphも同じReleaseで開いた。Bandは従来の候補2と `Remove Selected`、ToolGraphは候補1と `Add Next 16 >>` を表示し、それぞれCancelでエディターに戻った。両方の回帰用素材の内容・更新時刻は入力と一致した。Releaseのコンパイル・リンクとCTest 145件が成功した。[Bandのダイアログ](../../local/evidence/ui-fidelity/UIF-07-43/band-dialog.txt) · [ToolGraphのダイアログ](../../local/evidence/ui-fidelity/UIF-07-43/toolgraph-dialog.txt) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-43/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-43/ctest-release.log)

図68を目視し、MarkerとMute資料は累計22/27。次は図69に沿って `Add >>` で17を仮追加する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-69-pchannel-17-pending.jpg)
