# UIF-06-13 Pattern PartのVariations

## 原版と入力

O。SEG-14のPart下部・再生順・単独試聴の3資料から計5枚を個別に目視した。Partタブ右上のVariations枠で、Lock IDはNone、下段のPlayはin random order。Playの一覧は欄の下に開き、in random order、in order from first、in order from random、with no repeats、by shufflingの順。別の図ではin order from firstを選んだ状態と、1小節のPartで開き直した状態を確認した。[Partタブ](../../legacy/windows/docs/analysis/original-gui/figures/patcc-30-part-properties.jpg) · [Play一覧](../../legacy/windows/docs/analysis/original-gui/figures/patcc-32-variation-order.jpg) · [Playの選択直前](../../legacy/windows/docs/analysis/original-gui/figures/varplay-03-play-order-menu.jpg) · [選択直後](../../legacy/windows/docs/analysis/original-gui/figures/varplay-04-ordered-first.jpg) · [1小節版](../../legacy/windows/docs/analysis/original-gui/figures/varorder-06-play-order.jpg)

D。Lock IDの一覧を開いた画像は今回の5枚に含まれない。同梱Helpでは、最初のグループを `1-create` で作成し、作成済みの番号を選択できる。SDKは同じ `prfc` 内の `bVariationLockID` と `bRandomVariation` を定義している。0はロックなし、Playの0は順番、1はランダムに対応する。[原版HelpのVariation Locking](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/variationlocking.htm) · [原版HelpのPart Properties](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/partproperties.htm) · [MicrosoftのPartRef仕様](https://learn.microsoft.com/fr-fr/previous-versions/ms807981%28v%3Dmsdn.10%29) · [SDKのPlay列挙値](https://documentation.help/DirectMusic/dmusvariationttypes.htm)

L。UIF-06-12で取得台帳と照合したSSBirdの3参照版を複製。1280 ptはPChannel 13をロックなし・ランダムにそろえ、900 ptは同じ番号を持つPChannel 11のうちBird Otherを対象とした。900 pt版では対照の11にLock ID 1を、別の12に未定義のPlay値137を用意した。派生入力と原版資料のハッシュを保存した。[SSBirdの来歴](ui-fidelity-uif-06-12-2026-11-15.md#原版と入力) · [入力作成](../../local/evidence/ui-fidelity/UIF-06-13/prepare.py) · [原版資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-13/reference.sha256)

## macOS Release版での表示と操作

L・I。修正前はPartタブから子窓へ移れば数値を編集できた。391 × 200 ptのPartタブにVariations枠を置き、Lock IDとPlayを欄の下から開く一覧につないだ。Playの一覧は107 × 57 pt、各行11 ptで5項目が一度に表示される。Lock IDは使用中の番号と最小の空き番号を表示し、作成確定後に番号だけを表示する。[修正前](../../local/evidence/ui-fidelity/UIF-06-13/baseline.jpg) · [1280 ptのPartタブ](../../local/evidence/ui-fidelity/UIF-06-13/wide-initial.jpg) · [Play一覧](../../local/evidence/ui-fidelity/UIF-06-13/wide-play-menu.jpg) · [900 ptのLock一覧](../../local/evidence/ui-fidelity/UIF-06-13/narrow-lock-menu.jpg)

L。1280 ptでは両一覧で矢印を押してからEscで閉じ、元の値と各欄へのフォーカス復帰を確認した。SSBirdとPROを含む22ファイルのハッシュが入力と一致。続けてLock 1の作成とPlayのin order from firstを確定し、個別にUndo／Redoしても同じPartRefを表示した。900 ptでは `2-create` をEscで取り消し、既存のLock 1に参加。Playを変更し、Noneでの解除とUndoを確認した。別のPChannel 12へ移ると保存値 `Unknown (137)` が表示された。[1280 ptの確定](../../local/evidence/ui-fidelity/UIF-06-13/wide-committed.jpg) · [取消し後のハッシュ](../../local/evidence/ui-fidelity/UIF-06-13/wide-cancelled-files.sha256) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-06-13/accessibility.json)

## 保存・別起動と残項目

L。両幅とも別プロセスでLock 1とin order from firstを復元。900 ptでは同番号のもう一方の参照を選び、Lock 1とby shufflingを確認した。両SGPとも入力差分は対象 `prfc` 内の2バイトだけ。Part本体、他参照、Group・Flags、PROの各参照と他20ファイルを保持し、PROはSSBirdの更新時刻を反映した。別のProject2でPChannel 2にPartを追加し、初期のNoneとin random orderが0と1で保存されたこと、既存のPChannel 1の順番再生を保持したことを確認した。Release CTest 145件成功。[1280 ptの復元](../../local/evidence/ui-fidelity/UIF-06-13/wide-reopened.jpg) · [900 ptの復元](../../local/evidence/ui-fidelity/UIF-06-13/narrow-reopened.jpg) · [新規Part](../../local/evidence/ui-fidelity/UIF-06-13/new-default.jpg) · [独立検証](../../local/evidence/ui-fidelity/UIF-06-13/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-13/ctest-release.log)

UIF-06-13はVariationsの表示・選択・保存を修正して受入。Lock一覧の文言と作成手順はHelpに基づく。Lock IDやPlay、Resetが実際のVariation選択と発音に及ぼす効果は、識別用の入力を使う再生のケースに引き継ぐ。次はUIF-06-14でDefault Play ModeとChord Levelを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
