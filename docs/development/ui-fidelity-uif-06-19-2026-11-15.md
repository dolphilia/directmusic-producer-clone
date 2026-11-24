# UIF-06-19 Create New Partで独立したPartを作成

## 原版の図と作成条件

O。図10では12 / SFXを作ると、PChannel 11の直下に空の鍵盤、灰色のVariation番号、Var Switch Point、No CC Tracksが展開され、追加行まで縦に移動する。Add New Part Displayは開いたまま13 / 13、PChannel is unusedを表示し、Create New Partにフォーカスがある。図04の未使用12と図05の使用中11で同ボタンが有効なのを再確認した。本文と図04・05・10のSHA-256を `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md#独立-part-とリンク済み-partref-を追加) · [図10](../../legacy/windows/docs/analysis/original-gui/figures/partf-10-create-part.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-19/reference.sha256)

D。Helpは候補のPChannelに新規Partを作り、同じダイアログから続けて作成できると説明する。DLLのダイアログ資源209ではCreate New Partが既定ボタン（ID 1）。`0x40fb8b`〜`0x40fc2d` ではCreateが使用数の分岐を通らずに新しいPartRefとPartを割り当てる。`0x40f880` と `0x40ff5b` 以降は開くときに最大の使用番号から候補を取り、確定後は数値を1つ進める。PartはPatternの拍子と長さを受け継ぎ、選択肢は32件とも `0x7fffffff`。新規ピアノロールは表示マスク `0xffffffff`、展開モード0で初期化される。保存用の `prfc` は論理番号とPChannelの両方に番号を入れ、`ppfd` は0。新規Partの初期化とデザイン保存は `0x40fc34`、`0x4225a8`〜`0x4225f4`、`0x42e8bb`〜`0x42e916`、`0x42359e`、`0x42199f` を確認した。[原版Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/toinsertanewindependentpartinapattern.htm) · [ダイアログ資源](../../local/evidence/ui-fidelity/UIF-06-19/midi-resources.txt) · [静的確認](../../local/evidence/ui-fidelity/UIF-06-15/midi-disasm.txt)

## macOS Release版の照合

L。UIF-06-18で保存したSSBird（PChannel 11にVariation 1・2の表示が2行）をコピーした。従来版は使用中の11でCreateが無効、12の作成直後も行は折りたたまれていた。修正版1280 ptでは右クリックから開き、スピンで11・12の両方で有効なことを確認してから12をクリックで作成した。900 ptではOption+Shift+Returnで開き、Escで書き込みなしに閉じた。開き直してTabとSpaceで12を作成した。両幅ともダイアログに候補13とCreateのフォーカスが残り、閉じた直後の縦位置は0から169／267 ptに移動して、12の灰色のVariation 32個、空の鍵盤とNo CC Tracksが見えた。[修正前](../../local/evidence/ui-fidelity/UIF-06-19/baseline-collapsed.jpg) · [既存番号での有効状態](../../local/evidence/ui-fidelity/UIF-06-19/wide-occupied.jpg) · [作成直後の候補13](../../local/evidence/ui-fidelity/UIF-06-19/wide-added-open.jpg) · [1280 ptの自動スクロール](../../local/evidence/ui-fidelity/UIF-06-19/wide-added.jpg) · [900 ptの自動スクロール](../../local/evidence/ui-fidelity/UIF-06-19/narrow-added.jpg)

L。1280 ptではUndoで12の行を除き、Redoで展開状態を戻した。900 ptの別試行では12を作った後で11を選び、Returnで別Partを作成。同じPChannel 11に空の独立行が加わり、ダイアログは使用中の12を次候補に表示した。保存でPartのGUIDが3件すべて異なることを確認し、同番号への追加をUndoして2件の比較版に戻した。両幅で別起動して11の2表示と12の展開状態を復元。900 ptで12だけにノートを1つ入力し、保存差分が新しいPartのノートだけであることを確認した。Undo後は12の空の保存状態に戻った。[Redo](../../local/evidence/ui-fidelity/UIF-06-19/wide-redo.jpg) · [使用中の次候補12](../../local/evidence/ui-fidelity/UIF-06-19/occupied-next.jpg) · [同じ11に追加](../../local/evidence/ui-fidelity/UIF-06-19/occupied-added.jpg) · [1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-19/wide-reopened-final.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-19/narrow-reopened.jpg) · [独立したノート入力](../../local/evidence/ui-fidelity/UIF-06-19/narrow-isolated-note.jpg)

L。両幅で保存されたPChannel 12の `prth` は1/4・拍内4分割・8小節。ノートと曲線は空、PartRefの `ppfd` は0、`pprc` はマスク全ビットと展開モード0。新しいPartとそのPartRefを取り除き、RIFFの長さを補正すると入力のSGPに全バイト一致した。元の26ノート、230曲線、2つの `pprc` のマスク3／3およびProject内の他20ファイルを保持した。空のPartを加えた各版から0〜4608 tickを書き出した48 kHz、172,800フレームの非無音WAVは入力と全バイト一致。Release CTestは145件成功。[保存とWAVの検証](../../local/evidence/ui-fidelity/UIF-06-19/verification.json) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-06-19/accessibility.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-19/ctest-release.log)

## 受入と残項目

Create New Partの有効条件、独立Part、展開、スクロール、次番号、保存と別起動を修正して受入。I。Macの数値欄は既存のPChannel入力範囲を使う。原版の上限999とブロードキャスト名入力、原版保存物とのバイト単位の照合は未実施。ピアノロール右側の描画範囲と既存11のCC名には差が残る。次は図11・12のLink To Existing Partを照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
