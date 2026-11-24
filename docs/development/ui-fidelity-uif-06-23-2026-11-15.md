# UIF-06-23 折りたたんだPattern Partの見出しドラッグ

## 原版の操作

O。図18・19は1280×752 pxで、折りたたんだPartを上から11、11、12、13と並べる。Patternの4行は高さ約22 pxずつ。図18では13が選択され、第6小節の概要に赤いノートと `Note 00:03.000` がある。13の見出し `(221,279)` から先頭11の `(221,210)` へドラッグした後も4行の順は同じ。図19では先頭11の時間領域が淡黄色になり、13のノート概要は青、Note欄は空になった。`Offset 00:00:03.283` は両図で同じ。本文と図18・19をコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のSHA-256と照合した。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md#行の移動と同じ-pchannel-にある複数の参照) · [図18](../../legacy/windows/docs/analysis/original-gui/figures/partf-18-before-drag.jpg) · [図19](../../legacy/windows/docs/analysis/original-gui/figures/partf-19-after-drag.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-23/reference.sha256)

## macOS Release版の照合

L。UIF-06-22の保存版を開き、13の第6小節のノートをクリックしてから4行を折りたたんだ。macOS 15.6.1、1280／900 ptでRetina撮影は2560×1656／1800×1460 px。修正前は24 ptの4行で、13から先頭11にドラッグしても13が選ばれたまま。F11のPartタブは13を示した。ノート概要は選択中も青だった。[修正前の4行](../../local/evidence/ui-fidelity/UIF-06-23/baseline-collapsed.jpg) · [修正前の解放直後](../../local/evidence/ui-fidelity/UIF-06-23/baseline-after-drag.jpg) · [修正前のPartタブ](../../local/evidence/ui-fidelity/UIF-06-23/baseline-target-part.jpg)

L。折りたたみ行を22 pt、ノート概要を1 ptとし、選択中のノートにはPartの選択色を使う。両幅で押下前は13の時間領域が淡黄色、ノート概要は赤、Note欄は `00:03.000`。13の見出しから先頭11の見出しへドラッグすると、淡黄色は先頭11だけに移り、13のノートは青に戻ってNote欄が空になった。4行の位置と並びは同じ。`Offset 00:00:03.062` は最初にノートをクリックした位置に対応し、ドラッグ前後で一致した。[1280 ptの押下前](../../local/evidence/ui-fidelity/UIF-06-23/wide-before.jpg) · [1280 ptの解放後](../../local/evidence/ui-fidelity/UIF-06-23/wide-after.jpg) · [900 ptの押下前](../../local/evidence/ui-fidelity/UIF-06-23/narrow-before.jpg) · [900 ptの解放後](../../local/evidence/ui-fidelity/UIF-06-23/narrow-after.jpg)

L。解放後もTimelineがキーフォーカスを持ち、Shift+F10でPatternのメニュー、F11のPartタブでPChannel 11を確認した。浮動プロパティを閉じて13の見出しから行外の空白へドラッグすると、13が選ばれ、順序とOffsetを保持。その後の13から11へのドラッグは再度成功した。[Shift+F10](../../local/evidence/ui-fidelity/UIF-06-23/wide-key-menu.jpg) · [対象のPartタブ](../../local/evidence/ui-fidelity/UIF-06-23/narrow-target-part.jpg) · [行外での解放](../../local/evidence/ui-fidelity/UIF-06-23/wide-outside.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-06-23/accessibility.json)

L。ドラッグと折りたたみだけでは作業コピー22ファイルは全バイト一致。900 ptはProjectの再保存後も22ファイルが一致した。1280 ptでSSBirdを明示的に再保存すると、SGPは全バイト一致し、変更はPROのSSBird更新日時欄だけだった。保存した3参照は11、12、13の順で、GUID、PChannel 11の2表示を含む4つの `pprc`、27／0／28ノート、11と13の各230曲線を保持。別起動して再び折りたたむと同じ4行を確認できた。Release CTestは145件成功。[保存と画素の検証](../../local/evidence/ui-fidelity/UIF-06-23/verification.json) · [1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-23/wide-reopened.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-23/narrow-reopened.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-23/ctest-final.log)

## 受入と残項目

折りたたみ行の見出し間のドラッグ、解放先の選択、順序の保持とフォーカスを修正して受入。比較は原版の2枚と操作記録に基づく。Macの今回の開始Offsetは原版と異なり、両方とも操作中の値を保持した。原版の押下中の表示と再実行は未照合。Macで浮動プロパティを閉じた直後の逆方向の1試行では選択が切り替わらず、入力が届いた条件は未特定。次は図24〜26の同じPChannelにある複数参照の選択を扱う。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
