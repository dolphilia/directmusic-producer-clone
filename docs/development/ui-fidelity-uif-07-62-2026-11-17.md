# UIF-07-62 展開したWetDryMixのコンテキストメニュー

## 原版と比較入力

O。図43（257×315 px）を目視した。`Cut`、`Copy`、`Paste`、`Select All`、`Add New Parameter...`、`Delete Parameter(s)`、`Draw Curve`、`Delete`、`Snap To`、`Add Track(s)...`、`Delete Track(s)`、`Properties` の順で、区切りは5本。先頭の4項目と `Delete` は灰色。`Delete Parameter(s)` と `Draw Curve` は有効で、`Draw Curve` の右に `Ins` がある。図はメニュー部分のため原版の画面内座標は未観測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#展開曲線の入力properties) · [図43](../../legacy/windows/docs/analysis/original-gui/figures/param-43-curve-menu.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-62/original.sha256)

D。UIF-07-61の保存済み幅別比較入力を複製し、独立した設定のReleaseでFileメニューから開いた。SfxAlarmのGroup 1にWaveとPChannel 11の `Echo1 / WetDryMix` が各1件あり、曲線は0件。短いSegmentの値領域を広げるため、両幅で展開後に右下の横ズームを3回押した。原版の調査用コピーとの同一性は未確認。[比較入力の来歴](ui-fidelity-uif-07-61-2026-11-17.md#原版と比較入力) · [今回のファイル選択](../../local/evidence/ui-fidelity/UIF-07-62/wide-file-selection.txt)

## メニューの表示と復帰

I・L。修正前の対象設定済み行では4項目のメニューを使い、`Draw Curve` はVelocity用の対象だけに有効だった。空行のメニューと共通化し、項目の順序・区切り・ショートカット表記をそろえた。対象がある行では `Delete Parameter(s)` が選べ、展開したEchoの値領域で Music Time の対象に `Draw Curve` が選べる。対象と文書の版を確認してからコマンドを実行する。[修正前のキャプチャ情報](../../local/evidence/ui-fidelity/UIF-07-62/before-menu.txt) · [項目と処理の接続](../../apps/desktop/src/editors/Timeline.cpp#L3724)

L。1280 pt・900 ptとも、選択した値領域の右クリック位置付近に幅257 ptで開き、画像とアクセシビリティ情報で12項目、5本の区切り、有効7項目と無効5項目を照合した。1280 ptはEsc、900 ptはメニュー外クリックで閉じた。82 ptの展開と選択を保ち、Option＋右で編集位置が `1:2:0` から `1:2:1` に進んだ。両幅で入力21ファイルの内容と更新時刻を保持し、RIFFは対象1件・曲線0件だった。字形と色・枠は近似。`Ins` などの表記と原版のキー操作の一致は未照合。[1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-62/wide-menu-detail.png) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-62/narrow-menu-detail.png) · [900 ptの復帰後](../../local/evidence/ui-fidelity/UIF-07-62/narrow-focus.txt)

I・L。別コピーで `Delete Parameter(s)` を選ぶと空のParameter Control Trackになり、Undoで `Echo1 / WetDryMix` に戻った。`Draw Curve` からドラッグした曲線を保存し、RIFFで192〜1728 ticks、18.75〜70.83333、Sine（形状ID 16）の1件を確認した。Echoの値はパーセント尺度で保存する。描画待機のステータス表示と曲線の見た目は後続で照合し、Echo曲線の再生処理は未接続。[DirectSoundのEchoパラメーター](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/ee416835(v=vs.85)) · [パラメーター削除](../../modules/formats/src/param_control.cpp#L257) · [別コピーの削除後](../../local/evidence/ui-fidelity/UIF-07-62/action-deleted-detail.png) · [Undo後](../../local/evidence/ui-fidelity/UIF-07-62/action-undo-detail.png) · [曲線と入力ファイルの検証](../../local/evidence/ui-fidelity/UIF-07-62/verification.json)

## 判定

修正して受入。ReleaseビルドとCTest 145件に成功。Parameter Control資料の14/33図を照合した。次は図44の `Draw Curve` 選択直後の描画待機を照合する。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-62/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-62/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
