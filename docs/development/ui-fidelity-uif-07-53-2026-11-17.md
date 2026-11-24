# UIF-07-53 空のParameter Control Trackのコンテキストメニュー

## 原版と比較入力

O。図26（257×315 px）を目視した。メニューは12項目と5本の区切り線。Cut、Copy、Paste、Select All、Delete Parameter(s)、Draw Curve、Deleteは灰色で、Add New Parameter...、Snap To、Add Track(s)...、Delete Track(s)、Propertiesは黒い。PasteとSnap Toにサブメニューの矢印があり、右端にCtrl+X、Ins、Ctrl+Del、F11などが見える。図はメニューの切り出しで、原版でのクリック地点からの距離と、閉じた後のフォーカスは未観測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#空のトラックと-add-parameter) · [図26](../../legacy/windows/docs/analysis/original-gui/figures/param-26-parameter-menu.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-53/original.sha256)

D。UIF-07-52で保存した配布版Projectの幅別コピーを使った。SfxAlarmにはGroup 1のWaveと対象未設定のParameter Controlが各1件ある。原版の調査用コピーとの同一性は保留。[保存済みの比較入力](ui-fidelity-uif-07-52-2026-11-17.md#保存別起動と判定)

## メニューと操作

I・L。従来のパラメーターメニューは4項目だった。空トラックのメニューに既存の `ProducerMenuLook` を使い、図26の順序、ショートカット表記、区切り、有効状態を反映した。`Snap To` は既存のSnap設定に、`Delete Track(s)` は対象の空トラックを削除する文書別Undoに接続した。Ctrl+Delは図26の表記を採用し、Macのキー割当は保留とした。[空トラックのメニュー](../../apps/desktop/src/editors/Timeline.cpp#L3701) · [トラックの削除](../../modules/formats/src/param_control.cpp#L213)

L。両幅で空行の時間領域を右クリックすると、ポインターの直下に257×315 ptのメニューが開いた。12項目の順序と5本の区切り線を画像で照合し、黒い5項目の有効状態をアクセシビリティでも確認した。1280 ptではEsc、900 ptではメニュー外のクリックで閉じ、Waveの直下に22 ptの行が残った。直後のOption＋右で編集位置が `1:2:0` から `1:2:1` に進み、Timelineへのフォーカスの復帰を確認した。[1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-53/wide-menu-detail.png) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-53/narrow-menu-detail.png) · [Esc後](../../local/evidence/ui-fidelity/UIF-07-53/wide-escape.jpg) · [900 ptのキー入力](../../local/evidence/ui-fidelity/UIF-07-53/narrow-focus-right.txt)

L。1280 ptでSnapをGridからBeatに変更し、Gridへ戻した。900 ptではPropertiesから空トラックの窓を開き、`Delete Track(s)` を選ぶと空行だけが消えた。Command＋Zで22 ptの行が戻り、文書の未保存マークも消えた。[Snapの選択状態](../../local/evidence/ui-fidelity/UIF-07-53/wide-snap-beat.txt) · [Propertiesの対象](../../local/evidence/ui-fidelity/UIF-07-53/narrow-properties.txt) · [削除直後](../../local/evidence/ui-fidelity/UIF-07-53/narrow-track-deleted.jpg) · [Undo後](../../local/evidence/ui-fidelity/UIF-07-53/narrow-track-undone.jpg)

## 判定

修正して受入。両幅の21ファイルは内容と更新時刻が一致し、RIFFのGroup 1のWaveと空の `LIST:prmt` を保持した。原版とMacのフォント、灰色の濃さ、枠の細部に差が残る。Releaseをビルドし、CTest 145件が成功した。Parameter Control資料の5/33図を照合した。次は図27のAdd Parameterの初期表示を確認する。[保存値と画像の検証](../../local/evidence/ui-fidelity/UIF-07-53/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-53/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-53/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
