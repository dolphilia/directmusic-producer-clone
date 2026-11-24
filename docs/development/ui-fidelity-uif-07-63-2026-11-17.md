# UIF-07-63 WetDryMixの描画待機

## 原版と比較入力

O。図44（1280×752 px）を目視した。`Draw Curve` 選択後はメニューが閉じ、ステータスバーの `Elapsed` と `Offset` の左に `Start, End` が出る。展開行の左側とSegment内の値領域は淡い黄色で、画面の下方に向けて白へ変わる。図のポインターは値領域の外にあり、原版の値領域内のネイティブカーソルとEsc後の状態は未観測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#展開曲線の入力properties) · [図44](../../legacy/windows/docs/analysis/original-gui/figures/param-44-draw-armed.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-63/original.sha256)

D。UIF-07-62でメニューを取り消した幅別Projectを複製した。独立した設定のReleaseでFileメニューから開き、曲線0件の `Echo1 / WetDryMix` を展開した。図44に近い横幅になるよう、右下の横ズームを5回押した。Windowsの調査用コピーとの同一性は未確認。[比較入力の来歴](ui-fidelity-uif-07-62-2026-11-17.md#原版と比較入力) · [今回のファイル選択](../../local/evidence/ui-fidelity/UIF-07-63/wide-file-selection.txt)

## 描画待機と解除

L・I。修正前は `Draw Curve` 選択後も値領域が灰色で、ステータス欄は空のままだった。待機中のParameter Controlに既存のステータス欄で `Start, End` を表示し、対象行の左側とSegment内を淡い黄色にした。Macでは描画対象の値領域で十字カーソルを使い、折りたたみボタンや領域外では通常のポインターに戻す。画面取得のポインターは操作ツールの表示なので、両OSのネイティブカーソルの形状は未照合。[修正前の画像](../../local/evidence/ui-fidelity/UIF-07-63/before-armed.jpg) · [ステータスの条件](../../apps/desktop/src/editors/Timeline.cpp#L2284) · [カーソルと解除の判定](../../apps/desktop/src/editors/Timeline.cpp#L3815) · [値領域内での待機](../../local/evidence/ui-fidelity/UIF-07-63/wide-pointer-inside-detail.png)

L。1280 ptはマウス、900 ptは下キーで `Draw Curve` にフォーカスを合わせEnterで選んだ。両幅でメニューが閉じ、82 ptの行と選択状態を保って `Start, End` と黄色を表示した。Escでステータスと黄色を解除し、クリックを挟まずにOption＋右で編集位置が `1:1:192` から `1:1:193` へ進んだ。900 ptで解除後に同じ値領域をドラッグしても文書はクリーンだった。狭幅の初回試行で選んだ隣の削除項目は、比較コピー上で未保存変更を破棄してから再照合した。採取環境の字形とステータス欄の幅、編集位置の時刻表示には差がある。[1280 ptのステータス](../../local/evidence/ui-fidelity/UIF-07-63/wide-status-detail.png) · [900 ptの待機中](../../local/evidence/ui-fidelity/UIF-07-63/narrow-armed-detail.png) · [900 ptのEsc後](../../local/evidence/ui-fidelity/UIF-07-63/narrow-cancelled-detail.png) · [Esc後のドラッグ](../../local/evidence/ui-fidelity/UIF-07-63/narrow-drag-after-cancel.txt)

## 判定

修正して受入。両幅で入力21ファイルの内容・更新時刻を保持し、RIFFはGroup 1、PChannel 11の対象1件・曲線0件だった。ReleaseビルドとCTest 145件に成功。Parameter Control資料の15/33図を照合した。次は図45のドラッグ確定直後を照合する。[検証結果](../../local/evidence/ui-fidelity/UIF-07-63/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-63/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-63/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
