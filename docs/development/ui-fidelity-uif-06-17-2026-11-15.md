# UIF-06-17 Add New Part Displayで既存PartRefを追加表示

## 原版の図03〜07と保存内容

O。原版5.3.0.900のSSBirdで、図03はPattern行ヘッダーの右クリックメニューと `Ctrl+Shift+Ins`、図04はPChannel 12のSFXと無効なDisplay Existing PartRef、図05は下スピンで11に移ったOcarinaと有効なボタンを示す。図06では確定直後もダイアログが開いて12に戻り、図07では閉じたあとに上下の別々のノートが見える。原版記録の保存結果はPartとPartRefが各1件、`pprc` が2件で先頭DWORDは上段8、下段1。入力の26ノートは同じだった。本文と5枚のSHA-256を `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md#既存の-part-を別の行に表示) · [図のハッシュ](../../local/evidence/ui-fidelity/UIF-06-17/reference.sha256)

D。原版HelpはPChannel名が読み取り専用で、同一PartRefの各表示がノート、カーブ、Partのプロパティを共有し、異なるVariationを表示できると説明する。Mac版では同じPartRefの `LIST pprl` を順に読み、表示ごとに最初のVariationとノート色を取得する。追加時は既存の表示設定を保持し、Variation 1の72バイトの `pprc` を含む表示を末尾に加える。表示設定を持たないSegmentでは現在の1行を先に記録する。[原版Helpのダイアログ](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/addnewpartdisplaydialogbox.htm) · [原版Helpの追加表示](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/creatingadditionalpartdisplays.htm) · [形式の読み書き](../../modules/formats/src/style.cpp)

## macOS Release版での操作

L。取得台帳とSHA-256が一致したSSBird.sgpを含むFarmGameProjectのコピーを1280 ptと900 ptで使用した。修正前の汎用ダイアログから、原版の312 × 162 pxに近い312 × 163 ptの配置へ変更した。両幅でPartヘッダーから右クリックとOption+Shift+Returnで開いた。900 ptではShift+F10のメニューも確認した。1280 ptでは下スピンをクリックし、12 / SFX、`PChannel is unused` から11 / Ocarina、`PChannel has one Part Reference` へ切り替わった。900 ptでは下キーとTabでDisplay Existing PartRefに移り、Spaceで実行した。Escで確定前に閉じた比較用コピーの22ファイルは全バイト一致。[修正前](../../local/evidence/ui-fidelity/UIF-06-17/baseline.jpg) · [12の未使用](../../local/evidence/ui-fidelity/UIF-06-17/wide-unused.jpg) · [11の参照1件](../../local/evidence/ui-fidelity/UIF-06-17/wide-occupied.jpg) · [900 ptのキー操作](../../local/evidence/ui-fidelity/UIF-06-17/narrow-key-occupied.jpg)

L。両幅で追加後もダイアログが開いたまま12に戻り、閉じると上段のVariation 4と下段のVariation 1に異なるノートが見えた。1280 ptでUndoは上段1行、Redoは2行を復元した。両幅ともSave FileとSave Projectで保存し、プロセスを閉じて開き直した。どちらも同じ順序とVariationで2行が復元した。[追加直後](../../local/evidence/ui-fidelity/UIF-06-17/wide-added-open.jpg) · [Undo](../../local/evidence/ui-fidelity/UIF-06-17/wide-undo.jpg) · [1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-17/wide-reopened.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-17/narrow-reopened.jpg)

L。GUIが保存した両方のSGPは全バイト一致した。追加の `LIST pprl` 92バイトを除いて親RIFFの長さを戻すと入力と全バイト一致する。Part、PartRef、ノート26件、曲線230件と既存表示のデータを保持。PROの変更はSSBirdのサイズと更新時刻で、他の20ファイルは入力と一致した。修正版Releaseで追加前後のSGPから0〜4608 tickを書き出した48 kHz、172,800フレームの非無音WAVも全バイト一致した。Release CTestは145件成功。[保存とWAVの検証](../../local/evidence/ui-fidelity/UIF-06-17/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-17/ctest-release.log)

## 受入と残項目

既存PartRefが1件のPChannelへの追加表示を修正して受入。I。macOSのタイトルバーとOption+Shift+Returnを使用し、同じ参照の複数表示は別起動時に展開する。図05で有効なCreate New PartはMac版では未使用PChannelで有効。Link To Existing Partと同一PChannelの複数PartRefからの選択、CC欄の `AT(M), ModWh` 表記、2行間のVariation操作と保存、各表示の色編集は後続。物理Insertキーの送信と原版の追加実行、実音録音・聴取は未照合。[図05](../../legacy/windows/docs/analysis/original-gui/figures/partf-05-one-partref.jpg) · [次の照合](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)

UIF-06-18で図07のノート位置とSSBirdの保存値を比較し、原版画面の順序は上段Variation 1、下段Variation 4と判定した。保存順は8／1であり、当時のMac比較画像の上下は保存順を表示している。現行版では画面順を修正済み。[表示順の再照合](ui-fidelity-uif-06-18-2026-11-15.md#原版の図と保存順)
