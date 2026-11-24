# UIF-06-18 同じPartRefを表示する2行のVariation操作

## 原版の図と保存順

O。図08ではVariationの右クリックから幅136 px、高さ50 pxのメニューが開き、Enable、Disableの順に並ぶ。原版記録ではEscで閉じ、上段のVariation 2を押すと両行のノート表示が変わり、保存された2件の `pprc` がいずれも `0x00000003` になった。文書と図07〜09のSHA-256を `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。[原版記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md#既存の-part-を別の行に表示) · [図08](../../legacy/windows/docs/analysis/original-gui/figures/partf-08-variation-menu.jpg) · [図09](../../legacy/windows/docs/analysis/original-gui/figures/partf-09-variation-shared.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-18/reference.sha256)

O・I。図07では上段の最初のノートは第2グリッド（x≈302）、下段は先頭グリッド（x≈274）。取得済みSSBirdの `note` にはVariation 1の先頭音がグリッド2、Variation 4の先頭音がグリッド0にある。ここから図07の画面順は上段1、下段4と判定した。前回実装は保存順8／1を画面にも使っていた。今回は同じPartRefの新しい表示を上に置き、保存順8／1を維持した。上段1でVariation 2を押すとマスクは3になり、両行に適用される。[図07](../../legacy/windows/docs/analysis/original-gui/figures/partf-07-two-displays.jpg) · [前回の実装記録](ui-fidelity-uif-06-17-2026-11-15.md)

D。検体 `MIDIStripMgr.dll` の `0x430533` は押したビットを反転し、`0x417dd4` はPartと参照側の識別値が一致する表示にマスクを渡す。原版HelpのEnable／Disableは選択中のVariationを演奏対象に含める操作で、ピアノロールに表示するボタンの押下状態とは別に記録される。DLLの `0x4307de`〜`0x43087d` と `0x43093c`〜`0x43097c` では選択肢を退避して無効化し、Enableで戻す。Partの `pptd` 先頭DWORDが無効マスクで、その直後に32件の元の選択肢を保存する（`0x420de5`〜`0x420e06`）。[静的確認](../../local/evidence/ui-fidelity/UIF-06-15/midi-disasm.txt) · [原版HelpのVariation Buttons](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/variationbuttons.htm) · [原版Helpの複数Variation](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/workingwithmultiplevariations.htm)

## macOS Release版の照合

L。1280／900 ptでVariation 1の右クリックにEnable／Disableが開き、Escで閉じても両行の状態を保持した。Shift+F10で同じメニューを再度開ける。900 ptではEscのあとTabでVariation 2へ移り、Spaceで切り替えた。1280 ptでは上段のVariation 2をクリックした。いずれも両行で1・2が押下状態となり、表示ノートが変わった。Undoで上段1・下段4に戻り、Redoで両行1・2。Variation 2のダブルクリックで両行を2だけにし、再度のダブルクリックで1・2に戻した。[修正前の右クリック](../../local/evidence/ui-fidelity/UIF-06-18/baseline-right-click.jpg) · [1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-06-18/wide-menu.jpg) · [900 ptのTab](../../local/evidence/ui-fidelity/UIF-06-18/narrow-tab-final.jpg) · [1280 ptの切替](../../local/evidence/ui-fidelity/UIF-06-18/wide-shared.jpg) · [Undo](../../local/evidence/ui-fidelity/UIF-06-18/wide-undo.jpg) · [単独表示](../../local/evidence/ui-fidelity/UIF-06-18/narrow-solo.jpg)

L。900 ptの対照に、同じPart GUIDを参照するPChannel 12の別PartRefを用意した。11の2行が1・2に切り替わったあとも12の表示はVariation 3。Disableで上段の1・2を演奏対象から外し、`prth` の2ワードを無効値に変えた。GUIのUndo／Redoと別起動で状態を確認した。無効な1・2を表示し、Shift+F10、下キー、ReturnでEnableを確定すると、両行の無効表示が消え、退避した選択肢も復元した。[対照の作成](../../local/evidence/ui-fidelity/UIF-06-18/prepare.py) · [別PartRef](../../local/evidence/ui-fidelity/UIF-06-18/narrow-peer.jpg) · [Disableの別起動](../../local/evidence/ui-fidelity/UIF-06-18/narrow-disabled-reopened.jpg) · [Enableの別起動](../../local/evidence/ui-fidelity/UIF-06-18/narrow-reopened.jpg)

L。表示切替だけのSGP差分は両 `pprc` 先頭の `0x00000003`。Disableの保存では押した行の表示マスクと `prth`／`pptd` の該当欄が変わった。ノート26件と曲線230件、Part／PartRef本体の参照、他20ファイルは全試験で保持した。別プロセスの0〜4608 tick、48 kHz、172,800フレームのWAVは表示切替前後で全バイト一致した。DisableでPCMが変化し、Enable後は対照のWAVと全バイト一致した。Release CTestは145件成功。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-18/wide-reopened.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-06-18/accessibility.json) · [保存とWAVの検証](../../local/evidence/ui-fidelity/UIF-06-18/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-18/ctest-final.log)

## 受入と残項目

図08・09の共有表示、メニュー、確定と取消し、保存と復元を修正して受入。I。Mac版では右クリックのほかShift+F10とSpaceを使える。空のVariationを自動演奏の候補に含める処理は未実装。同一PChannelに置いたリンク済みの別PartRefへの伝播、CC表示、Windows版での追加実行と実音録音・聴取は未照合。次は図10のCreate New Partで独立Partを作成する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
