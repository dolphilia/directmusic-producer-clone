# UIF-07-64 WetDryMixをドラッグして確定した直後の曲線

## 原版と比較入力

O。図45（1280×752 px）を目視した。原版本文では値領域の左下 `(316, 312)` から右上 `(447, 273)` へのドラッグで曲線が1件できた。図ではTimelineに、下端まで赤く塗られた上りのSineと、端点の値の範囲を囲む黒い矩形、小さな黒いハンドルが見える。選択を外すと青になる。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。この操作直後に原版が保存した両端の値は未確認。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#展開曲線の入力properties) · [図45](../../legacy/windows/docs/analysis/original-gui/figures/param-45-curve-drawn.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-64/original.sha256)

D。UIF-07-63で待機を取り消した幅別Projectのコピーを、個別設定のReleaseでFileメニューから開いた。SfxAlarmの `Echo1 / WetDryMix` は対象1件・曲線0件。両幅で右下の横ズームを5回押し、原版の操作点をSegmentと値領域内の相対位置に換算して、Retina画像の `(620, 616)` から `(864, 538)` にドラッグした。Macでは離散的なスナップによる時刻差を避けるため、`Snap To > None` を使った。原版の調査用コピーとスナップ設定の同一性は未確認。[比較入力の来歴](ui-fidelity-uif-07-63-2026-11-17.md#原版と比較入力) · [MacでのSnap設定](../../local/evidence/ui-fidelity/UIF-07-64/wide-snap.txt)

## 確定、選択解除、画面表示

I・L。修正前はドラッグを確定するとPropertiesが開き、曲線の選択は青系の塗りと端点で表示された。Echo曲線の選択中は赤で下端まで塗り、端点の値を囲む黒枠と8個のハンドルを描く。未選択は青。描画では値領域全体をEchoの0〜100に対応させ、マウスを離した位置から終点を確定する。確定直後はTimelineにフォーカスを残す。[修正前のProperties](../../local/evidence/ui-fidelity/UIF-07-64/before-after-drag.txt) · [修正前の曲線](../../local/evidence/ui-fidelity/UIF-07-64/before-curve-detail.png) · [曲線と選択枠の描画](../../apps/desktop/src/editors/Timeline.cpp#L3925)

L。両幅で1回のドラッグで上りのSineが現れ、赤い塗り、上端と下端の黒線、左右と中央のハンドルを照合した。待機表示が消え、クリックを挟まずにOption＋右で `1:1:409` から `1:1:410` へ進んだ。同じ時間範囲で曲線より上の空白をクリックすると、曲線が青くなり、黒枠とハンドルが消えた。Segmentの横幅、ヘッダーの字形、枠とハンドルの細部は近似。ハンドルによる端点編集とEcho曲線の演奏は後続。[1280 ptの確定直後](../../local/evidence/ui-fidelity/UIF-07-64/wide-drawn-detail.png) · [900 ptの確定直後](../../local/evidence/ui-fidelity/UIF-07-64/narrow-drawn-detail.png) · [選択解除後](../../local/evidence/ui-fidelity/UIF-07-64/narrow-deselected-detail.png) · [確定直後のキー入力](../../local/evidence/ui-fidelity/UIF-07-64/narrow-focus.txt)

## 保存・別起動と判定

L・D。FileのSave Projectで `SfxAlarm.sgp` を保存し、別プロセスで両幅のProjectを復元した。各SfxAlarmで `WetDryMix` を展開し、同じ位置・形の青い曲線を確認した。両幅のSGPはバイト一致。RIFFでは曲線1件、Sine（ID 16）、409〜1688 ticks、27.16049〜75.30865。既存Wave、埋め込みAudioPath、曲線以外の対象情報と参照20件を保持した。PROはSfxAlarmの更新時刻とサイズが更新され、残り19ファイルの内容・更新時刻は一致した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-64/wide-reopened-detail.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-64/narrow-reopened-detail.png) · [RIFFと画像の検証](../../local/evidence/ui-fidelity/UIF-07-64/verification.json)

修正して受入。Parameter Control資料の16/33図を照合した。ReleaseビルドとCTest 145件に成功。次は図46のTrack Group Assignmentを照合する。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-64/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-64/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
