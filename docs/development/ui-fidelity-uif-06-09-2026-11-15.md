# UIF-06-09 展開したPattern行とヘッダーメニュー

## 原版と入力

O。DirectMusic Producer 5.3.0.900の図08と図09を個別に目視した。図08では、Patternのヘッダーに縦のズームボタンと2段32個のVariationがあり、ピアノロールの下にVar Switch Point、CC、Sequence Partの順で並ぶ。空のVariationは淡い番号で、CCは `No CC Tracks`。図09のヘッダーメニューは19項目・6区切り。Cut、Copy、Paste、Select All、Delete Note(s)、Unlink Part Referenceの6項目が灰色。[図08](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-08-pattern-expanded.jpg) · [図09](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-09-pattern-menu.jpg) · [観測記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md#原版で観測した-pattern-track)

D・L。原版Helpで、Variationの淡い番号は音符がない状態であり、ボタンを押して表示対象を切り替えられることを確認した。前ケースで保存した合成Project2の作業コピーを使用した。Patternは16小節、PChannel 1、ノート0件で、Sequence Partを折りたたんで比較した。[原版HelpのVariation Buttons](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/variationbuttons.htm) · [入力の来歴](ui-fidelity-uif-06-08-2026-11-15.md#原版と入力)

## macOS Release版での表示と操作

L・I。修正前はピアノロールだけが展開し、ヘッダーメニューはOpen PatternとPropertiesの2項目だった。鍵盤の横に縦ズームと音高スクロール、上部に2段32個の番号と一括切替・Variation Choices、下部にVar Switch PointとCCの要約を配置した。鍵盤の行高と罫線を変更しても、後続のSequence PartはPChannel 1／2／10の順で表示される。1280 ptでVariation 1を個別に切り替え、縦ズームの往復を確認した。900 ptでは一括オフ／オンを確認。今回の空のPartでは、表示変更はメモリ上に保持する。[修正前](../../local/evidence/ui-fidelity/UIF-06-09/baseline-expanded.jpg) · [1280 ptの展開](../../local/evidence/ui-fidelity/UIF-06-09/wide-expanded.jpg) · [縦ズーム後](../../local/evidence/ui-fidelity/UIF-06-09/wide-pitch-in.jpg) · [900 ptの展開](../../local/evidence/ui-fidelity/UIF-06-09/narrow-expanded.jpg)

L・I。両幅でヘッダーの右クリックから19項目・6区切りと無効6項目を照合し、Esc後もPatternが選択されたまま折りたためた。1280 ptでShift+F10、Part追加画面の取消し、Propertiesから同じPatternのPartページを確認。900 ptでVariation Choicesへの遷移と、試験用コピーでDelete Track(s)の取消し・確定・Undoを確認した。Viewsの下にはMac版のExpanded／Collapsedを配置した。原版図09はViewsの子メニューと各ショートカットを押した結果を示していない。[1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-06-09/wide-menu-crop.png) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-06-09/narrow-menu-crop.png) · [折りたたみ後の選択](../../local/evidence/ui-fidelity/UIF-06-09/narrow-collapsed.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-06-09/accessibility.json)

L。検証後のSGP、PRO、Chordmap、別Segmentは、各幅の入力と全バイト一致した。別途、書式処理でPartの作成・削除と共有Partの保持、対象Trackだけの削除・Undoを確認した。Release CTestは145件成功。[独立検証](../../local/evidence/ui-fidelity/UIF-06-09/verification.json) · [PartとTrackの書式確認](../../local/evidence/ui-fidelity/UIF-06-09/mutations.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-09/ctest-release.log)

UIF-06-09は空のPatternの展開画面とヘッダーメニューを修正して受入。鍵盤・スクロールバーの濃淡、メニューの字形と項目高に差が残る。Var Switch PointとCCの編集、Variation表示の保存、リンクを伴うPart追加・解除、ノート編集系コマンドの原版との操作比較は後続で照合する。次はUIF-06-10でPattern Track Propertiesの入口、GroupとFlagsを照合する。[台帳](../plans/macos-original-gui-source-register.md) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
