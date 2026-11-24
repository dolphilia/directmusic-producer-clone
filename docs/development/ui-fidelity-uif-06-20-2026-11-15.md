# UIF-06-20 Link To Existing Partで同じPartへの参照を追加

## 原版の図と保存条件

O。図11の `Link To Existing Part` は、左に `Select existing part` と白い候補欄、右に `OK` と `Cancel` がある。元のPChannel 11には上下2表示があるが、候補欄の先頭は青選択の `Pattern: Pattern(11)` 1件で、次に `Pattern: Pattern(12)` が並ぶ。図12では11を選んで親を閉じると、空の12の下にL13が展開され、元のノートと `AT(M), ModWh` が見える。原版記録はL11の表示と、保存した11・13が同じPart GUIDを参照し、両方の `ppfd` が1だったことも報告する。本文と図11・12を `4eb821833a48bb37c34deb042c9e6c895f0d994c` のSHA-256と照合した。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md#独立-part-とリンク済み-partref-を追加) · [図11](../../legacy/windows/docs/analysis/original-gui/figures/partf-11-link-choices.jpg) · [図12](../../legacy/windows/docs/analysis/original-gui/figures/partf-12-linked-13.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-20/reference.sha256)

D。同梱Helpによると、リンクしたPartRefはノート、Variationの切替点、CCを同じPartから取り、PChannelや再生時のVariation選択は参照ごとに持てる。DLLのダイアログ資源243で表題とコントロールを確認した。`0x410929`〜`0x410984` では候補からPart GUIDを取り、選んだ参照にリンクフラグを立ててPartを特定する。`0x40fc97`〜`0x40fca7` では新規参照にもフラグを立て、同じPartを割り当てた後で新しいPChannelを設定する。保存時に `0x42199f`〜`0x4219bd` が参照のフラグを `ppfd` へ渡す。[原版Helpのリンク](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/linkingparts.htm) · [原版Helpの操作手順](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/toinsertanewlinkedpartinapattern.htm) · [ダイアログ資源](../../local/evidence/ui-fidelity/UIF-06-19/midi-resources.txt#L5866) · [静的確認](../../local/evidence/ui-fidelity/UIF-06-15/midi-disasm.txt)

## macOS Release版の照合

L。UIF-06-19のSSBirdを起点とした。PChannel 11にVariation 1・2の表示が2行、12に空のPartがある。修正前はAdd New Part Displayの候補13でLinkが無効だった。修正後は1280／900 ptとも候補が11・12の2件だけで、11が初期選択。Downで12を選べ、1280 ptではCancelをクリック、900 ptではEscで取消した。親の13とLinkボタンにフォーカスが戻り、親をEscで閉じてもProject内の全22ファイルが比較用コピーに一致した。1280 ptでは候補からTabでOKへ進んでクリック、900 ptではOption+Shift+Return、Tab、Spaceで一覧を開き、矢印とReturnで11を確定した。[修正前](../../local/evidence/ui-fidelity/UIF-06-20/baseline-parent.jpg) · [1280 ptの候補](../../local/evidence/ui-fidelity/UIF-06-20/wide-choices-final.jpg) · [TabでOK](../../local/evidence/ui-fidelity/UIF-06-20/wide-tab.jpg) · [900 ptの候補](../../local/evidence/ui-fidelity/UIF-06-20/narrow-choices.jpg) · [900 ptの取消し直後](../../local/evidence/ui-fidelity/UIF-06-20/narrow-cancel-parent.jpg)

L。両幅とも確定後は親に戻り、候補14とLinkのフォーカスが残った。親を閉じると縦位置が0から411／509 ptへ移動し、空の12と `No CC Tracks`、L13のVariation 1のノートと `AT(M), ModWh` が見えた。CC名はPartに保存された `crve` の種類から表示する。元のファイルには32バイトのレコード230件があり、種類と番号の組は4/1と5/0だった。1280 ptでUndoすると13とL表示が消え、Redoで復帰。両幅の別起動で11の2行と13をそれぞれスクロールして確認した。[確定直後の候補14](../../local/evidence/ui-fidelity/UIF-06-20/wide-linked-parent.jpg) · [1280 ptのL13](../../local/evidence/ui-fidelity/UIF-06-20/wide-linked.jpg) · [900 ptのL13](../../local/evidence/ui-fidelity/UIF-06-20/narrow-linked.jpg) · [Redo](../../local/evidence/ui-fidelity/UIF-06-20/wide-redo.jpg) · [別起動のL11](../../local/evidence/ui-fidelity/UIF-06-20/wide-reopened-source.jpg) · [別起動のL13](../../local/evidence/ui-fidelity/UIF-06-20/narrow-reopened.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-06-20/accessibility.json)

L。両幅で保存したSGPは全バイト一致。Partは2件のままで、参照は11・12・13の3件。11と13のGUIDは同一、12は独立したGUID。`ppfd` は順に1／0／1、`pprc` のマスクは3・3／全ビット／1。13の `pprc` は展開モード0だった。13の参照を除き11のリンクビットとRIFFの長さを元に戻すと、入力SGPに全バイト一致した。元の26ノートと230曲線を含む2件のPart、およびProject内の他20ファイルを保持した。PROの差分はSSBirdのサイズと更新日時の欄だけだった。[バイトと画面の検証結果](../../local/evidence/ui-fidelity/UIF-06-20/verification.json)

L。通常のSegment再生準備で、入力は11の7ノート、リンク後は11と13に各7ノートを割り当てた。SSBirdの0〜4608 tickを48 kHzで書き出した非無音WAVは3本とも172,800フレームで全バイト一致した。このWAVで既存出力の保持を確認し、13の実音と原版の音は未照合。Release CTestは145件成功。[再生準備の記録](../../local/evidence/ui-fidelity/UIF-06-20/route-probe.log) · [WAVの照合](../../local/evidence/ui-fidelity/UIF-06-20/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-20/ctest-final.log)

## 受入と残項目

候補の件数と初期選択、確定・取消し、親へのフォーカス復帰、L表示と追加行へのスクロール、共有データの保存と別起動を修正して受入。I。13の表示マスク1は図12と後続の挿入記録から採用した。原版でリンクした直後の保存物は手元にない。候補は現在の内蔵Pattern Track内に限り、Helpにある別Patternからのリンクは後続。Macのタイトルバーを使い、ピアノロールの右側の描画範囲と鍵盤の音色名には差が残る。原版の動的比較、リンク中の編集、リンク解除、CCそのものの編集は未照合。次は図13・14を扱う。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
