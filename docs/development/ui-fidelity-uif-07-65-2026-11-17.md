# UIF-07-65 Parameter Control Track PropertiesのTrack Group Assignment

## 原版と比較入力

O。図46（391×200 px）を目視した。原版の操作記録ではF11でモデルレスの `Parameter Control Track Properties` が開く。図のタブは左から `Track Group Assignment`、`Flags`、`Object`。最初のタブではグループ枠の左上に `Track Group:` と値 `1` のドロップダウン、下に所属先を1グループに限る2行の説明がある。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。原版の一覧を開いた状態、キー操作、ウィンドウの絶対座標は未観測。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#展開曲線の入力properties) · [図46](../../legacy/windows/docs/analysis/original-gui/figures/param-46-curve-properties.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-65/original.sha256)

D。UIF-07-64で保存した幅別Projectをそれぞれ複製し、個別設定のReleaseでFileのOpen Projectから開いた。SfxAlarmの `Echo1 / PChannel 11 / WetDryMix` を展開し、曲線を選ばずトラック側を選択した。入力はGroup 1、Sineの曲線1件、既存Waveと埋め込みAudioPath付き。グループ変更には1280 ptの入力から別に複製したProjectを使った。[比較入力の来歴](ui-fidelity-uif-07-64-2026-11-17.md#保存別起動と判定) · [幅別Projectと保存値の検証](../../local/evidence/ui-fidelity/UIF-07-65/verification.json)

## 配置・選択・フォーカス

I・L。修正前のF11では `Curve(s)`、`Object`、`Track Group Assignment`、`Flags` の4タブを表示し、グループの欄は複数値を入力できるテキスト欄だった。トラック側を選んだときのタブを原版の3タブに揃え、先頭のタブに枠、ラベル、単一選択欄、2行の説明を配置した。既存の一覧部品を使い、Group 1〜32の確定時に1グループだけを保存する。旧文書に複数ビットの値がある場合は、使用者が選び直すまで既存値を保持する。[修正前の状態](../../local/evidence/ui-fidelity/UIF-07-65/before-f11.txt) · [修正前の入力欄](../../local/evidence/ui-fidelity/UIF-07-65/before-groups.txt) · [Propertiesのグループ設定](../../apps/desktop/src/editors/ProducerProperties.cpp#L6055)

L。1280 ptと900 ptの両方で、F11で開くモデルレスのタイトル、391×200 ptの大きさ、3タブの順序、枠内の配置とGroup 1への初期フォーカスを照合した。F4で一覧を開き、900 ptでは下矢印でGroup 2を仮選択してからEscで取り消し、値が1のままなのを確認した。1280 ptは閉じるボタン、900 ptはF11で閉じた。両幅ともクリックを挟まずにOption＋右でTimelineの位置が `1:1:0` から `1:1:1` に進んだ。Macではネイティブのタイトルバーを使い、既存のモデルレスPropertiesに沿って本体の右端近くを初期位置にした。文字と枠の細部は近似。[1280 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-65/wide-groups.jpg) · [900 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-65/narrow-groups.jpg) · [一覧の仮選択](../../local/evidence/ui-fidelity/UIF-07-65/narrow-list-preview-2.jpg) · [Timelineのキー入力](../../local/evidence/ui-fidelity/UIF-07-65/narrow-focus.txt)

## 保存と判定

L・D。幅別Projectは照合前後で21ファイルの内容と更新時刻が一致した。別コピーでは一覧でGroup 2を確定してSave Projectを実行し、Propertiesを開き直すと値は2だった。RIFFの差はParameter Control Trackの `trkh` にあるグループマスク1→2の1バイトだった。Group 1に戻して再保存すると `SfxAlarm.sgp` は初期入力とバイト一致した。Sine（ID 16）の1件、409〜1688 ticks、27.16049〜75.30865、Wave、埋め込みAudioPathを保持した。PROはSfxAlarmの更新時刻のみ更新され、参照20件と残る19ファイルを保持した。[Group 2の保存後](../../local/evidence/ui-fidelity/UIF-07-65/group-check-reopen-2.txt) · [Group 1への復帰](../../local/evidence/ui-fidelity/UIF-07-65/group-check-restored-1.txt) · [RIFFと幅別Projectの検証](../../local/evidence/ui-fidelity/UIF-07-65/verification.json)

修正して受入。Parameter Control資料の17/33図を目視した。ReleaseビルドとCTest 145件に成功。Echoの演奏は別ケースで照合する。次は図47のObjectタブを照合する。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-65/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-65/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
