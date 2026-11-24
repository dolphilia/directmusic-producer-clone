# UIF-06-42 Variation 1・2の同時表示と再生順の設定

## 原版の図と入力

O。図01・02・05・06を個別に目視し、UIF-06-13で照合した図03・04も確認した。図01では13の2だけが表示され、図02では1を単クリックすると、2を保ったまま1の音符、Mod Wheelの2曲線、第5小節のマーカーが加わる。図03・04はPartタブの再生順を `in random order` から `in order from first` に変更した状態。図05・06のPatternタブでは、名前がPattern、長さ8、拍子1/4のまま `Reset Variation Order on Play` がオフからオンになる。本文と6図をWindows調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。記載の原版SGP 2版は手元と調査2コミットで未取得。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-playback.md#variation-ボタンと再生順の設定) · [図01](../../legacy/windows/docs/analysis/original-gui/figures/varplay-01-open.jpg) · [図02](../../legacy/windows/docs/analysis/original-gui/figures/varplay-02-both-visible.jpg) · [図05](../../legacy/windows/docs/analysis/original-gui/figures/varplay-05-reset-off.jpg) · [図06](../../legacy/windows/docs/analysis/original-gui/figures/varplay-06-reset-on.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-42/reference.sha256)

D。UIF-06-41で未保存変更を破棄した後のFarmGameProjectを複製した。初期の13は表示マスク2、Play値1、PatternのResetはオフ。前回と同じTimelineの表示範囲で比較した。[保存済み入力の来歴](ui-fidelity-uif-06-41-2026-11-15.md)

## macOS Release版での照合

L。1280／900 ptでSSBirdを開き、13の1を1回クリックした。2がオンのまま1もオンになり、下段に追加の音符、第3小節の上昇と第4小節の下降、第5小節のマーカーが表示された。上段11の上昇、下段13の第4小節のマーカー、両段のCC展開は残った。図02のOffsetは153 ms、Macの同時表示は停止位置0 ms。図02の長い音符には紫の斜線があり、Macでは青一色だった。Macの作業コピーにも、13の1,920 tickに同じMusic Valueの2音（マスク1・長さ1,088 tickとマスク2・長さ1,020 tick）がある。重なる区間の描画差は別のケースに引き継ぐ。[1280 ptの初期表示](../../local/evidence/ui-fidelity/UIF-06-42/wide-initial-pt.jpg) · [1280 ptの同時表示](../../local/evidence/ui-fidelity/UIF-06-42/wide-both-pt.jpg) · [900 ptの同時表示](../../local/evidence/ui-fidelity/UIF-06-42/narrow-both-pt.jpg) · [原版の重なり拡大](../../local/evidence/ui-fidelity/UIF-06-42/original-02-both-visible-overlap.png) · [Macの重なり拡大](../../local/evidence/ui-fidelity/UIF-06-42/wide-both-overlap.png)

L。13のヘッダーでF11を押し、PartタブのPChannel 13とLock ID Noneを確認した。Play一覧は原版と同じ5項目、同じ順で開き、2番目の `in order from first` を選んだ。PatternタブではPattern、8小節、1/4・4グリッド、Resetオフを確認し、File > Save Projectで保存してコピーした。続けてResetをオンにしてもう一方を保存した。各幅でオフ・オンをそれぞれ別プロセスで開き、13の同時表示、PlayとResetを復元した。4つの再読込と2つの編集プロセスは終了コード0。[Playの一覧](../../local/evidence/ui-fidelity/UIF-06-42/wide-play-menu.jpg) · [1280 ptのオフ復元](../../local/evidence/ui-fidelity/UIF-06-42/wide-reopened-off-pattern.jpg) · [1280 ptのオン復元](../../local/evidence/ui-fidelity/UIF-06-42/wide-reopened-on-pattern.jpg) · [900 ptのオフ復元](../../local/evidence/ui-fidelity/UIF-06-42/narrow-reopened-off-pattern.jpg) · [900 ptのオン復元](../../local/evidence/ui-fidelity/UIF-06-42/narrow-reopened-on-pattern.jpg) · [900 ptのPlay復元](../../local/evidence/ui-fidelity/UIF-06-42/narrow-reopened-on-part.jpg)

D。SGPを独立に読み、オフ版では元のデータから13の `pprc` が2→3、`prfc` のPlayが1→0の2バイトだけ変わった。オン版では、さらに `ptnh` の再生順を引き継ぐビットが1→0になった。13の `cvau` は0で、他のPartRef、ノート、曲線、マーカーを含む残りのバイトは一致。両幅の同じ設定のSGPは全バイト一致した。PROの変化はSSBirdのファイル時刻だけで、その他20文書も一致した。製品コードの変更はなく、Release CTestは145件成功した。[Resetオフ版](../../local/evidence/ui-fidelity/UIF-06-42/wide-off/SSBird.sgp) · [Resetオン版](../../local/evidence/ui-fidelity/UIF-06-42/wide-on/SSBird.sgp) · [独立照合](../../local/evidence/ui-fidelity/UIF-06-42/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-42/ctest-release.log)

## 受入と残項目

単クリックでの同時表示と両方の設定の保存・別起動を受入。既存の画面差に加え、同音高で重なる音符の紫の斜線は保留とし、UIF-06-44に引き継ぐ。再生順とResetが選択・発音に及ぼす効果は、図07・08に沿って次のケースで照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
