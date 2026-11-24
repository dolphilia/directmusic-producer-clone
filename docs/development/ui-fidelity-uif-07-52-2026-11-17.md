# UIF-07-52 Parameter Control Trackを追加した直後の空行

## 原版と比較入力

O。図25（1280×752 px）を目視した。SfxAlarmのWaveのすぐ下にGroup 1のParameter Control Trackが1行ある。右側で横罫線の先頭を測ると251／273 pxで、行高は22 px。短いSegmentの時間領域では `No Parame` までが見え、右端に四角がある。原版本文は、四角をクリックしても高さが変わらなかったと記す。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#空のトラックと-add-parameter) · [図25](../../legacy/windows/docs/analysis/original-gui/figures/param-25-track-added.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-52/original.sha256)

D。UIF-07-51の配布版21ファイルから修正前と幅別の比較コピーを作った。比較元のSfxAlarmにはGroup 1のWave Trackが1件あり、`SfxAlarm.wvp` を参照する。原版の調査用コピーとの同一性は保留。[比較入力の来歴](ui-fidelity-uif-07-51-2026-11-17.md#原版と比較入力)

## 追加直後の配置とクリック

L。修正前は `Parameter` と表示する46 ptの行がWaveの上に出た。Parameter Controlの表示をWaveの下に移し、対象未設定の空トラックを22 ptにした。Group番号をヘッダーに表示し、`No Parameter` をSegmentの幅に合わせて切り、右端に既存の開閉ボタンと同じ様式の四角を描く。空トラックの四角の左クリックは展開も入力も行わない。描画位置から行を判定して、対象がある行の曲線の選択と描画位置に同じ座標を使う。[修正前の行](../../local/evidence/ui-fidelity/UIF-07-52/before-row-detail.png) · [行の位置と高さ](../../apps/desktop/src/editors/Timeline.cpp#L3047) · [空行の描画](../../apps/desktop/src/editors/Timeline.cpp#L3736) · [クリックの処理](../../apps/desktop/src/editors/Timeline.cpp#L5764)

L。Waveヘッダーから追加一覧を開き、1280 ptはOK、900 ptはReturnで確定した。両幅ともWaveの波形を残して直下に1行が現れ、右端の四角をクリックした後も罫線の位置は同じだった。Retina画像の罫線は496／540 pxで、論理寸法は22 pt。字形の違いでMacは `No Paramet` 付近まで見える。ヘッダーの切れ方、枠と色、Segmentの表示幅には差が残る。[1280 ptの追加直後](../../local/evidence/ui-fidelity/UIF-07-52/wide-added.jpg) · [900 ptの四角クリック](../../local/evidence/ui-fidelity/UIF-07-52/narrow-square-detail.png) · [両幅の罫線とRIFFの検証](../../local/evidence/ui-fidelity/UIF-07-52/verification.json)

## 保存・別起動と判定

L・D。`File > Save Project` の対象を `SfxAlarm.sgp` と確認して保存し、別プロセスで各Projectを復元してSfxAlarmを開いた。両幅でWaveと空行が戻った。保存したSGPは両幅で全バイト一致し、Group 1の末尾に空の `LIST:prmt` を持つ80バイトのDMTKが1件増えた。既存のWave Trackとトラック一覧外のチャンクはバイト一致。PROの参照20件の順序・パス・GUIDを保持し、SfxAlarmのサイズと更新時刻だけが変わった。参照先のWVPを含む残り19ファイルは内容と更新時刻が一致した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-52/wide-reopened.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-52/narrow-reopened-detail.png) · [保存値の検証](../../local/evidence/ui-fidelity/UIF-07-52/verification.json)

L。既存の回帰用ProjectでVelocity曲線を選択し、PropertiesでDuration 1536 ticks、Start 0.25、End 0.75を確認した。回帰用コピーの3ファイルは内容と更新時刻を保持した。Releaseをビルドし、CTest 145件が成功した。[回帰用入力の来歴](reconstruction-gui-parameter-2026-11-12.md) · [選択した曲線のProperties](../../local/evidence/ui-fidelity/UIF-07-52/populated-properties.txt) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-52/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-52/ctest-release.log)

修正して受入。Parameter Control資料の4/33図を照合した。次は図26で空行のコンテキストメニューを確認する。[計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
