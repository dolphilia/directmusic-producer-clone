# UIF-04-33 Secondary Segment Toolbarの初期4枠と2枠への変更

## 原版の観測

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-02-view-menu.jpg` | Project Tree、Standard Toolbar、Status Bar、Transport Controlsがオン。Secondary Segment Toolbarはオフ。 |
| O・`out-03-secondary-empty.jpg` | Transport Controls直下の左端に4を示す数値欄と上下スピン。右に番号1〜4、空で無効のコンボ、灰色の開始ボタンが並ぶ。 |
| O・`out-04-secondary-two.jpg` | 下矢印を2回押すと数値欄が2になり、1・2だけが同じ位置に残る。段の高さは30 pxのまま。 |

画像はFarmGame作業Projectを開き、Segment子窓を開く前の状態。原版の親窓は1280×752 px。原版の作業コピーのPRO・SGPはチェックアウトに含まれないため、Macでは既存の合成Project `Secondary Slots.pro` のコピーを使った。Treeには複数のSegmentとStyleがあり、別起動でProjectだけを復元し、子窓を開かずに照合を始めた。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#secondary-の表示候補選択) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-33/original.sha256) · [合成Projectの生成条件](reconstruction-gui-secondary-toolbar-2026-11-12.md)

## Macの変更と照合

L。変更前の数値欄は左右のマイナス・プラスで、候補がなくてもコンボは開けた。既存のProducerSpinButtonで上下矢印を描き、番号欄、空欄のコンボ、無効時の灰色の開始アイコンを原版に寄せた。SegmentまたはStyleの編集画面を開くとその文書の候補が使える。Bookmarkから割り当て済みの参照も候補に含める。枠数の保存、上限99、候補割当、浮動表示の経路は既存の実装を使った。補助のFloatは枠の後ろへ移し、重複するTransitionボタンを段から外した。既存のTransitionコマンドはView > Transportにある。[ツールバーの実装](../../apps/desktop/src/appearance/SecondaryToolbar.cpp) · [候補を更新する処理](../../apps/desktop/src/Main.cpp) · [原版・変更前・変更後の比較](../../local/evidence/ui-fidelity/UIF-04-33/toolbar-comparison.png)

Macの1280×828 ptと900×828 pt（Retina 2倍、画像2560×1656／1800×1656 px）で、Viewの標準4項目からSecondaryだけを表示した。通常幅と900 ptで、下矢印を1回ずつ押して4→3→2枠を確認。候補を開く前は各枠のコンボと開始が無効で、1・2の位置は枠数を変えても同じだった。上下の区切りは画像上で原版がy=103／133 px、Macがy=111／141 ptで、段は両幅とも30 pt。番号欄の左端は原版でx=51／252／453／654 px、Macでx=53／253／453／653 pt。900 ptでも4枠が横一列で表示された。通常幅で上下キーでも2→3→2となり、別起動で2枠を復元した。浮動化とドックへの復帰も確認した。[通常幅4枠](../../local/evidence/ui-fidelity/UIF-04-33/main-tree-four.jpg) · [通常幅2枠](../../local/evidence/ui-fidelity/UIF-04-33/main-two.jpg) · [900 ptの4枠](../../local/evidence/ui-fidelity/UIF-04-33/narrow-four.jpg) · [900 ptの2枠](../../local/evidence/ui-fidelity/UIF-04-33/narrow-two.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-04-33/restart-two.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-33/ax.json)

回帰確認として通常幅でCue Aを開き、枠1に割り当てて試聴した。開く前のCue Bは候補に出ず、開始後はCore Audio callbackでSecondary 1枠、48 kHzで271,360サンプルフレーム、最終ブロックのピーク0.0762を観測した。Primaryは停止状態だった。PROと参照ファイル計7点のSHA-256が一致し、Release CTestは145件成功した。実音の録音・聴取は未実施。[試聴診断](../../local/evidence/ui-fidelity/UIF-04-33/main-playing-monitor.json) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-33/project.sha256) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-33/ctest-release.log) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-33/release.sha256)

UIF-04-33を修正して受入。Floatボタン、番号欄を押して設定を開くMacの入口、View末尾の追加項目は残差。原版のスピンに対するキー入力と、子窓を閉じた後の候補の寿命は今回の資料では未観測。次はCue A／Cue Bを原版のBGNight／SSBirdに対応させ、候補の追加順と枠別の割当を照合する。
