# UIF-06-24 同じPChannelの既存PartRefを選ぶ

## 原版の操作とダイアログ

O。図24は312×162 px。PChannel 11には3表示があり、`PChannel has multiple Part References` と `Choose Existing PartRef...` が出る。図25は328×149 pxで、表題は `Select PartRef to display`。白い一覧に `Pattern`、`Bird Edit` の順で2件あり、初期画像では選択色が付いていない。右側に `OK` と `Cancel`。原版試行はCancelで行数を保持し、Bird Editを10へ下げた図26で画面順は10・11・11・12、保存した `prfc` は11・12・10だった。本文と図24〜26をコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のSHA-256と照合した。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md#行の移動と同じ-pchannel-にある複数の参照) · [図24](../../legacy/windows/docs/analysis/original-gui/figures/partf-24-multiple-partrefs.jpg) · [図25](../../legacy/windows/docs/analysis/original-gui/figures/partf-25-partref-choices.jpg) · [図26](../../legacy/windows/docs/analysis/original-gui/figures/partf-26-move-to-10.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-24/reference.sha256)

D。原版DLLの資源226にはOK、Cancel、一覧、ラベルがあり、文字列 `0x17fa` はボタンの切替文言、`0x17fd` は空名に使う `Unnamed`。`0x410b68`〜`0x410bb8` はPartRefをリスト順で走査し、そのPChannelに一致した参照を1件ずつ追加する。選択行があるときだけ `0x410ae6`〜`0x410b07` が候補を返し、親の `0x41080e`〜`0x41083c` はOKと有効な参照が揃ったときだけ表示を追加する。追加が成功すると `0x40ff5b` 以降でPChannelを1進める。11が有効で12が使用中の今回も次欄を12とした。[原版資源226](../../local/evidence/ui-fidelity/UIF-06-19/midi-resources.txt#L4996) · [原版処理](../../local/evidence/ui-fidelity/UIF-06-15/midi-disasm.txt#L22966)

## macOS Release版の照合

L。UIF-06-23の作業版から、F11のPartタブで13を13→12→11と下げ、`Bird Edit` に改名した。画面はBird Editを先頭に11・11・11・12。修正前は複数参照の状態文だけが表示され、`Display Existing PartRef` が無効だった。修正版はその欄を `Choose Existing PartRef...` に切り替え、独立した2参照だけを保存順で出した。macOS 15.6.1の1280／900 pt試行で、親は312×163 pt、子は328×149 pt。Retina画像は624×326／656×298 px。子の最初は未選択でOKにフォーカスし、TabでCancelと一覧に移る。リンク用の既存ダイアログも開き、初期行の選択と従来の候補表記を確認した。[修正前](../../local/evidence/ui-fidelity/UIF-06-24/baseline-multiple.jpg) · [11の3表示](../../local/evidence/ui-fidelity/UIF-06-24/wide-cochannel.jpg) · [選択ダイアログ](../../local/evidence/ui-fidelity/UIF-06-24/wide-picker.jpg) · [リンク用一覧](../../local/evidence/ui-fidelity/UIF-06-24/wide-link-regression.jpg)

L。1280 ptでは未選択のOKと、Bird Editを選んでからのCancelを試した。900 ptではTab・Spaceで候補を開き、Patternを矢印で選んでEsc。どれも親のPChannel 11と `Choose Existing PartRef...` のフォーカスへ戻り、親を閉じても4行と22ファイルを全バイト保持した。そのコピーでBird Editを10に下げると、両幅で画面順10・11・11・12、保存順11・12・10になった。別起動後に同じ順を確認した。[Cancel後の親](../../local/evidence/ui-fidelity/UIF-06-24/wide-cancel-parent.jpg) · [900 ptの取消し後](../../local/evidence/ui-fidelity/UIF-06-24/narrow-cancelled.jpg) · [Partタブの10](../../local/evidence/ui-fidelity/UIF-06-24/wide-part10.jpg) · [10に移した別起動](../../local/evidence/ui-fidelity/UIF-06-24/narrow-moved10-reopened.jpg)

L。追加の試行は別コピーで行った。1280 ptはクリックとOKでPattern、900 ptはTab、矢印、ReturnでBird Editを確定した。親はどちらも使用中の12に進み、PChannel欄の数字が選択された。Patternを選ぶとその参照の表示は2→3、Bird Editを選ぶとその参照の表示は1→2。SGPの差は選択した `pref` 末尾の `LIST pprl` 92バイトとRIFF長さ。新しい `pprc` は72バイトでVariation 1、表示モード1。従来の表示値、3参照とPart GUID、27／0／28ノート、両方の230曲線を保持した。Undo／Redoと両幅の別起動も照合した。[Patternの選択](../../local/evidence/ui-fidelity/UIF-06-24/wide-confirm-choice.jpg) · [確定後の12](../../local/evidence/ui-fidelity/UIF-06-24/wide-confirm-parent.jpg) · [Pattern追加の再読込](../../local/evidence/ui-fidelity/UIF-06-24/wide-confirm-reopened.jpg) · [Bird Edit追加の再読込](../../local/evidence/ui-fidelity/UIF-06-24/narrow-confirm-reopened.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-06-24/accessibility.json)

L。各保存のPRO差分はSSBirdの更新日時とサイズの欄だけで、他20ファイルを保持した。0〜4608 tickの48 kHz WAVはすべて172,800フレームで、同じ11に置いた比較用版と追加後が全バイト一致。10に移した保存版のWAVは両幅で一致し、11の比較用版とはPCMが変わった。Release CTestは145件成功。[保存とWAVの検証](../../local/evidence/ui-fidelity/UIF-06-24/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-24/ctest-final.log)

## 受入と残項目

複数参照の候補、未選択のOKと取消し、親への復帰、選択した参照への表示追加、移動後の2種類の順序を修正して受入。原版の候補確定と次番号はDLLの処理を根拠とした。原版の保存実物、今回の確定の動的比較、実音は未照合。次は図27〜29で、空の12のVariationを切り替えてノートの表示と保存を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
