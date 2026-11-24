# UIF-06-86 Signpost TrackのGroup AssignmentとFlags

## 原版と比較入力

O。図55は391×200 pxの `Signpost Track Properties`。タブの順は `Track Group Assignment`、`Flags`、`Audition Settings`。Group欄は値 `1` の単一選択で、枠内の説明は2行。図56はPlayback、Control、Compose、Transitionの配置を示す。 `Enable Play` と `Send Notifications` がオン、`Enable Play` にフォーカスがある。本文ではヘッダー選択後にF11を押すか、すでにモデルレス窓を開いたままヘッダーを選ぶとTrack Propertiesが出る。本文と図55・56のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#signpost-の挿入cadence-トラック設定) · [図55](../../legacy/windows/docs/analysis/original-gui/figures/harm-55-signpost-track-follow.jpg) · [図56](../../legacy/windows/docs/analysis/original-gui/figures/harm-56-signpost-flags.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-86/reference.sha256)

L。UIF-06-85のProject2を幅ごとに複製した。第2小節のSignpostはF・Cadenceオンで、Chordmap1を時刻0で参照する。TrackはGroup 1で、`trkx` が省略されている。変更前の通常幅では、見出しからモデルレス窓のタイトルは切り替わった。タブは `SignPost`、`Track`、`Segment`、`Loop`、`Info` で、Trackのグループは汎用のテキスト欄だった。[比較入力](ui-fidelity-uif-06-85-2026-11-16.md#保存値と判定) · [変更前のヘッダー追従](../../local/evidence/ui-fidelity/UIF-06-86/baseline-follow-probe.txt) · [変更前のTrack欄](../../local/evidence/ui-fidelity/UIF-06-86/baseline-track-tab.jpg)

## ヘッダー追従とFlags

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×で照合した。イベントのPropertiesを開いたままSignpostsのヘッダーを選ぶと、同じ位置にあるモデルレス窓が3タブのTrack Propertiesへ切り替わった。セルに戻るとF・Cadenceオンが再表示された。窓を閉じてからヘッダーを選びF11を押した場合もGroup 1が開いた。イベントとTrackで391×200 ptの窓とMacのタイトルバーを共用した。[通常幅のヘッダー追従](../../local/evidence/ui-fidelity/UIF-06-86/wide-followed.jpg) · [狭幅でのF11](../../local/evidence/ui-fidelity/UIF-06-86/narrow-header-f11.jpg) · [セルへの復帰](../../local/evidence/ui-fidelity/UIF-06-86/narrow-event-return.txt) · [追従の実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L4410)

L。既存のトラック用パネルにSignpost用の単一選択とFlagsを加えた。両幅でGroup 1とFlagsの初期表示を確認した。Playbackの `Enable Play` と `Send Notifications` はオン、`Enable Control` と `Use Clocktime` は灰色でオフ。ControlとComposeは全項目オフで、 `Enable Play` にフォーカスが入った。通常幅のグループ一覧ではEndで32を選べ、確定後にUndoで1に戻った。 `Enable Play` をオフにする試行もUndoで復元した。共通パネルを通るChordmapでは、既存の32個のグループチェックを通常幅で再確認した。[狭幅のFlags](../../local/evidence/ui-fidelity/UIF-06-86/narrow-flags.jpg) · [Group 32の確定](../../local/evidence/ui-fidelity/UIF-06-86/wide-group-32.txt) · [Enable Playオフの試行](../../local/evidence/ui-fidelity/UIF-06-86/wide-play-off.txt) · [Chordmapの回帰確認](../../local/evidence/ui-fidelity/UIF-06-86/wide-chordmap-regression.txt) · [パネルの実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L2263)

I。原版図と同梱Helpに基づき、 `trkx` が省略されたSignpost Trackの既定フラグを `0x30` とした。明示したフラグはファイルから読む。既知のControlとComposeビットは編集欄に接続し、演奏時の動作は未検証。 `Audition (Design) Only` とTransitionの親チェックはMac版で無効。 `Audition Settings` はタブと既定の読み取り表示を追加し、候補選択と `pspd` の反映・保存は次ケースに引き継ぐ。[同梱HelpのFlags](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/flagstab.htm#flagstab) · [既定フラグの実装](../../modules/formats/src/segment_edit.cpp#L368)

## 保存値と判定

L。変更前の通常幅は閲覧と通常終了の後、最終版は両幅で別起動の後まで、4ファイルの全バイト・更新時刻が各入力と一致した。別起動は `--open` を指定せず、Group 1、Flagsの初期値、狭幅ではイベントのF・Cadenceオンも再確認した。独立したRIFF読取でSignpost TrackのGroupマスク1、 `trkx` 省略、 `sgnp` の3072 clocksと `0x00008020`、Chordmap参照の時刻0とGUIDの一致を確認した。Release CTest 145件成功。[別起動後のFlags](../../local/evidence/ui-fidelity/UIF-06-86/narrow-reopened-flags.txt) · [検証結果](../../local/evidence/ui-fidelity/UIF-06-86/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-86/ctest-release.log)

図55・56を目視し、資料は累計24／31。モデルレスのヘッダー追従とF11、単一グループ、Flagsの初期表示、閲覧後の保存値保持を受入。 `Audition (Design) Only` とTransitionの編集、ControlとComposeの演奏効果、外観の細部、原版生SGPとの直接比較は保留。[資料台帳](../plans/macos-original-gui-source-register.md)
