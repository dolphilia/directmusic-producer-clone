# UIF-07-50 FarmGameProjectを開いた直後のProject Tree

## 原版と比較入力

O。図77（1280×752 px）を目視した。親フォルダー名を `FarmGameProject` にそろえて `File > Open Project` で開くと、ルートが展開され、青い選択と点線のフォーカス枠が付く。`APFarm.aup`、`BGDawn.sgp`、`BGNight.sgp`、`BGPredawn.sgp`、`FarmGame.dlp`、`FarmGame.stp`、`FarmMusic.spp`、Sfx各組のSGPとWVP、`SSBird.sgp` の順に20行が並ぶ。子窓の領域は灰色で、Primary欄は空、ステータスに `For Help, press F1` が見える。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#作業用プロジェクトを開く) · [図77](../../legacy/windows/docs/analysis/original-gui/figures/param-77-reload-tree.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-50/original.sha256)

D。UIF-07-49で相対参照とGUIDを照合した配布版21ファイルを使い、各比較コピーの親フォルダー名を `FarmGameProject` にそろえた。原版の調査用コピーとの同一性は保留。[比較入力の来歴](ui-fidelity-uif-07-49-2026-11-17.md#原版と比較入力)

## 読込直後の状態と操作

L。修正前の1280 ptでは `FarmGame.dlp` の子窓が開き、DLSの子ノードが展開され、Primaryに `BGPredawn` が選ばれた。手動でPROを開くとProject Treeを初期化し、ルートだけを展開・選択してTreeにフォーカスを渡すよう修正した。図77の桃色の矢印と灰緑の文書を元に、AudioPathとScriptの種類別アイコンを描いた。[修正前](../../local/evidence/ui-fidelity/UIF-07-50/before-open.jpg) · [Projectの読込入口](../../apps/desktop/src/Main.cpp#L1601) · [Treeの初期化](../../apps/desktop/src/Main.cpp#L3487) · [アイコンの描画](../../apps/desktop/src/Main.cpp#L361)

L。1280／900 ptの別プロセスで `File > Open Project...` から各 `FarmGameProject.pro` を開いた。どちらも警告なく図77と同じ順序で20件が表示され、ルートの青い選択、閉じた文書の階層、空の作業領域とPrimary欄、ヘルプ表示を確認した。直後に下キーで `APFarm.aup`、上キーでルートに移り、SfxAlarmの行をダブルクリックするとWave Trackを持つSegmentが開いた。1280 ptではその状態からFileの履歴で同じPROを開き、子窓が閉じてルート選択に戻った。通常起動での前回Projectの自動復元は最初に折りたたまれ、右キーで開くことを確認した。CLIの `--open` は先頭のDLS子窓とPrimaryを設定する従来の動作を維持した。[1280 pt](../../local/evidence/ui-fidelity/UIF-07-50/wide-open.jpg) · [900 pt](../../local/evidence/ui-fidelity/UIF-07-50/narrow-open.jpg) · [下キー直後のフォーカス](../../local/evidence/ui-fidelity/UIF-07-50/narrow-down.txt) · [SfxAlarm](../../local/evidence/ui-fidelity/UIF-07-50/narrow-segment.jpg) · [履歴からの再読込](../../local/evidence/ui-fidelity/UIF-07-50/wide-recent-open.jpg) · [通常起動での復元](../../local/evidence/ui-fidelity/UIF-07-50/restore-open.txt) · [CLI指定](../../local/evidence/ui-fidelity/UIF-07-50/cli-open.txt)

## 判定

修正して受入。Project Treeの読込直後の状態、20件の順序と利用可能表示、キー操作、子窓を開く導線を両幅で照合した。図77に対するアイコンは根拠付きの近似。行頭の展開記号、字形、アイコンの細部、タイトルバー、Transportのボタン配色とTempo欄には差が残る。比較コピーの21ファイルは内容と更新時刻を保持した。Releaseをビルドし、CTest 145件が成功した。[検証結果](../../local/evidence/ui-fidelity/UIF-07-50/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-50/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-50/ctest-release.log)

Parameter Control資料の2/33図を照合した。次は図24で、SfxAlarmのWave TrackからParameter Control Trackを追加する際の一覧と選択を照合する。[計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
