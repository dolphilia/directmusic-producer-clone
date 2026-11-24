# UIF-07-31 PChannel 2の空セルから開くMuteメニュー

## 原版と比較入力

O。図54を目視した。第2小節第2拍のPChannel 2から開いたメニューは96 DPIで277×337 px。最上段の `Add/Remove PChannels...` に続き、編集4項目、`Delete`、Remap 2項目、PChannel 2のMute／Unmute／Clear、トラック2項目が並ぶ。13項目を5本の線で区切る。編集4項目と `Delete`、`Clear Remap` は無効で、`Paste` には灰色の右矢印がある。`Delete Track(s)` は有効。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#mute-の拍セルとチャンネル全体) · [図54](../../legacy/windows/docs/analysis/original-gui/figures/evt-54-mute-empty-menu.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-31/original.sha256)

L。UIF-07-30で保持したProject2を幅別に複製した。変更前はMute専用の操作6項目と `Properties` を別窓のポップアップで表示する実装だった。変更前の別窓は採取できなかったため、項目の比較には実装を使い、右クリック後の第2小節第2拍とF11のPChannel 2は実機で確認した。[比較入力](ui-fidelity-uif-07-30-2026-11-16.md#保存値と判定) · [変更前のEsc直後](../../local/evidence/ui-fidelity/UIF-07-31/baseline-escape.txt) · [変更前のF11](../../local/evidence/ui-fidelity/UIF-07-31/baseline-f11.txt)

## 配置、有効状態と復帰

I・L。PChannelのセルから開くメニューに共通の描画を使い、13項目・5本の区切り線とショートカットを図54に合わせた。`Paste` の矢印は灰色の山形。1280／900 ptの両幅で277×337 ptとなり、区切り線は上から29、126、157、210、285 ptに揃った。`Add Track(s)...` は既存の追加ダイアログへ接続し、1280 ptで開いて取り消した。図54では有効な `Delete Track(s)` は共通のトラック削除が未接続のため無効で表示した。通常の `Delete` は選んだ時刻にイベントがある場合に既存の削除へ渡す。[実装](../../apps/desktop/src/editors/Timeline.cpp#L3477) · [1280 pt](../../local/evidence/ui-fidelity/UIF-07-31/wide-menu-crop.png) · [900 pt](../../local/evidence/ui-fidelity/UIF-07-31/narrow-menu-crop.png) · [Add Track(s)の接続](../../local/evidence/ui-fidelity/UIF-07-31/wide-add-tracks.txt)

L。両幅で `Remap PChannel...` から下キーを押すと `Clear Remap` を飛ばして `Mute PChannel 2` に移った。灰色の `Clear Remap` をクリックしてもメニューは開いたままだった。Esc後は `2:2:0`、Offset `00:00:02.500` に留まり、F11でMuteタブの `Show PChannel` が2と確認できた。別試行ではEsc直後のOption＋→／←が効き、カーソルは3840→3841→3840 clocksと移動した。[下キーの移動](../../local/evidence/ui-fidelity/UIF-07-31/narrow-keyboard.txt) · [無効項目のクリック](../../local/evidence/ui-fidelity/UIF-07-31/narrow-disabled.txt) · [Esc後の時刻](../../local/evidence/ui-fidelity/UIF-07-31/narrow-escape.txt) · [F11のPChannel](../../local/evidence/ui-fidelity/UIF-07-31/narrow-f11.txt)

## 保存値と判定

L・D。Mute／Remapを実行せず、変更前と変更後の検証用アプリを通常終了した。全コピーで `Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容と更新時刻が入力に一致した。Group 1のMuteイベントは0件、Markerの `play`・`vals` は4224 clocksに各1件で、Lyricの2件と残りのトラックも保持した。Transport起動は0回。Releaseのコンパイル・リンクとCTest 145件が成功した。[画像とRIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-31/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-31/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-31/ctest-release.log)

図54を目視し、MarkerとMute資料は累計10/27。両幅で13項目の配置、空セルの無効状態、PChannel 2と時刻、Esc後の入力を修正して受入。`Delete Track(s)` の有効状態、字形と枠線の色の差は保留。次は図55に沿ってPChannel 2全体のMuteを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-55-mute-entire-channel.jpg)
