# UIF-06-90 ChordMap Designerの入口とSignpost未登録の表示

## 原版と比較入力

O。図01は946×536 pxの親ウィンドウで、Segment2の先頭にStyle1、121.00、Band1が見える。Style1の子にはBands、Motifs、Patternsがある。図05は1280×752 pxで、TreeのChordmap1.cdpの子を選んだ状態。左は4/4、拍と小節の格子、B M・A# Mから始まるパレットがある空のChord Path。右は灰色地のSignpost表で、列は矢印、C1、C2、SP、1〜7、A〜F。第1行はC1が青、SPに斜体の `<new>` がある。上部のテンポ欄は121.00を灰色で表示する。本文と関連するPattern・Styleの記録、図01・05のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-compose-chords.md#chordmap-の候補不足) · [図01](../../legacy/windows/docs/analysis/original-gui/figures/compose-01-session.jpg) · [図05](../../legacy/windows/docs/analysis/original-gui/figures/compose-05-chordmap-editor.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-90/reference.sha256)

L・I。原版の凍結Project2がMacの作業ツリーにないため、UIF-06-89の保存済みProject2を複製し、UIF-06-08でGUIから作った16小節・1音の内蔵PatternをSegment1に加えた。Segment2には既存のStyle作成・割当処理を使い、121 BPMのStyle1とBand1を先頭に配置した。Band1の名前と楽器は一致し、Mac版のSegment側の複製には別GUIDが付く。Chordmap1.cdpの節点とSignpostコードはいずれも0件。合成後の5ファイルを比較の基準にした。[前回の入力](ui-fidelity-uif-06-89-2026-11-16.md#保存値と判定) · [Patternの作成記録](ui-fidelity-uif-06-08-2026-11-15.md#macos-release版の修正と操作) · [Style割当の原版記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md#原版で観測した-style-track) · [比較入力の生成](../../local/evidence/ui-fidelity/UIF-06-90/fixture.cpp)

## Designerの表示とSegmentへの復帰

L。変更前の通常幅でも、子ノードのダブルクリックで左右2ペインとSignpostの1行を表示した。SP列の表示は `(new)` で、見出し帯は灰色の余白まで白く、テンポ欄は空だった。SP列を斜体の `<new>` とし、見出しを各列の枠と中央揃えに変更した。幅をC1・C2・SPで40 pt、矢印・グループ列で17 ptとし、灰色地を列の外にも続けた。パレットの文字と左余白を調整した。Designerを開いたときは直前のSegmentのテンポを灰色で表示する。[変更前](../../local/evidence/ui-fidelity/UIF-06-90/baseline-designer.jpg) · [表とパレットの実装](../../apps/desktop/src/editors/ChordMapEditor.cpp#L42) · [テンポ表示の実装](../../apps/desktop/src/Main.cpp#L3105)

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×。Segment1で第2小節の `^F` を選んでからSegment2に切り替え、Style1の枝を展開してStyles行を選んだ状態を採取した。Chordmap1.cdpを展開し、子のChordmap1をダブルクリックすると、空のChord Pathと、C1の青いセル・SPの `<new>` を持つ1行が表示された。900 ptでもF列まで同時に見え、左ペインの横送りは0→24→0で復帰した。両幅でテンポ欄の121.00を灰色で表示した。[狭幅のSegment2](../../local/evidence/ui-fidelity/UIF-06-90/narrow-session-overview.png) · [通常幅のDesigner](../../local/evidence/ui-fidelity/UIF-06-90/wide-designer-overview.png) · [狭幅のDesigner](../../local/evidence/ui-fidelity/UIF-06-90/narrow-designer-overview.png) · [横送り](../../local/evidence/ui-fidelity/UIF-06-90/narrow-path-right.txt)

L。Designerの子窓を閉じるとSegment2が通常枠で前面になり、TreeのSegment2にフォーカスが戻った。Treeから開いていたSegment1へ戻ると、横位置0と選択済みの第2小節、各幅の編集位置 `2:1:195`／`2:1:368` が復元された。セルを選び直さずF11を押すとF・Cadenceオンが表示された。再最大化した画面でもChordmap1の参照と `2DbM`、Signpostの選択を確認した。[Segment2への復帰](../../local/evidence/ui-fidelity/UIF-06-90/narrow-return-segment2.txt) · [Segment1でのF11](../../local/evidence/ui-fidelity/UIF-06-90/narrow-return-signpost.txt) · [再最大化後の選択](../../local/evidence/ui-fidelity/UIF-06-90/narrow-parent-after.jpg)

## 保存値と判定

L。比較の前後で、変更前と修正後の各コピーについて、PRO、CDP、2本のSGP、STPの全バイトと更新時刻が一致した。独立したRIFF読取で、空の `cmap`・`spsq`、Chordmap参照のGUID、Segment1の既存9トラックと16小節・1音のPattern、Segment2のStyle1参照・121 BPM・Band1の楽器を確認した。Release CTestは145件成功した。[独立照合の結果](../../local/evidence/ui-fidelity/UIF-06-90/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-90/ctest-release.log)

図01・05を目視し、資料は2／17枚。入口と空の2ペイン、表の列・選択・文言、テンポの表示および閲覧からの復帰を修正して受入。原版のツールバーの配置、Chord Pathの右下の拡大・縮小ボタン、文字や枠の細部、子窓を閉じたときの枠、原版生ファイルとの直接比較は保留。次ケースはこの5ファイルを使い、図07の候補不足警告を照合する。[資料台帳](../plans/macos-original-gui-source-register.md)
