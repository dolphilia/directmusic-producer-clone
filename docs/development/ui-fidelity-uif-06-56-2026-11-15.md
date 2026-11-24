# UIF-06-56 Variation Choicesの表と行メニュー

## 原版と入力

O。SEG-14の図26〜28を個別に目視した。図26ではPChannel 13の音符と疑問符の入口から `Variation Choices: SSBird - Pattern (Pattern)` の子窓を開く。1〜32の行番号の隣に細い選択ボタンがあり、条件はFunctions、Root、Type、Destの4グループ。1・2行は明るく、3〜32行は網掛け。図27は選択ボタンを押した1行目の全セルが赤い。図28のメニューはEnable、Disable、Copy Row(s)、Paste Row(s)、IMA、DirectMusic、Propertiesの順で、DirectMusicにチェック、Paste Row(s)とPropertiesは無効。本文と3図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致した。原版の作業コピーと詳細な操作記録は手元と調査2コミットで未取得。[図26](../../legacy/windows/docs/analysis/original-gui/figures/varorder-26-choices.jpg) · [図27](../../legacy/windows/docs/analysis/original-gui/figures/varorder-27-choice-row.jpg) · [図28](../../legacy/windows/docs/analysis/original-gui/figures/varorder-28-choice-menu.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-56/reference.sha256)

D。UIF-06-55の1280／900 ptの保存版を複製した。PChannel 13のPartは `prth` の先頭2条件が `0x7fffffff`、残り30条件が `0x20000000`。2音の所属は1／2、音高84／72、開始と長さは各192 tick、強さ96。Segmentは7小節、Music Timeの端点0〜768 tick、Repeat 2、Resetオフ、表示マスク3。条件の生値はMacの比較用入力で確認した。[入力の来歴](ui-fidelity-uif-06-55-2026-11-15.md#再開と保存)

## 専用子窓とメニュー

L。修正前の1280 ptでは、音符と疑問符から汎用のPattern Track編集ページが開き、VariationとModeの列、条件のチェックマーク、16進入力欄が見えた。行の右クリックではメニューが開かなかった。[修正前の編集ページ](../../local/evidence/ui-fidelity/UIF-06-56/baseline-choices.jpg) · [修正前の右クリック](../../local/evidence/ui-fidelity/UIF-06-56/baseline-right-click.txt)

D。PChannelからの入口を専用子窓につなぎ、18 pt高の32行、薄い狭幅の選択ボタン、4グループの30セル、選択色、無効行の網掛けを描いた。Functionsの表示順は度数ごとに大文字、小文字、斜体の3列。各セルは従来の条件ビットを参照する。行メニューは既存のPart編集・Undoとアプリ内クリップボードにつないだ。Copy／Pasteの単位は選択した1行で、Propertiesは無効表示。IMA／DirectMusicの変換後の原版の表示と演奏は未照合。[子窓の入口](../../apps/desktop/src/Main.cpp#L3413) · [描画とメニュー](../../apps/desktop/src/editors/StyleEditor.cpp#L551)

L。両幅で同じタイトルの子窓を開き、全32行の番号・状態を読み取った。1280 ptで4グループを一画面に表示。900 ptでは横スクロールを76 pt動かし、選択を保持したままDestの最後の列を表示してから左端へ戻した。1行目の選択ボタンで同じ行のセル全体が赤くなった。続く右クリックで7項目と3区切り、DirectMusicにチェック、初期のPaste Row(s)とPropertiesが灰色。Esc後も1行目の赤が残った。900 ptではShift+F10からも同じメニューを開けた。1280 ptでは1行目のCopyでPasteが有効になり、3行目へ貼り付けると有効、Undoで網掛けに戻った。[1280 ptの表](../../local/evidence/ui-fidelity/UIF-06-56/wide-grid.jpg) · [1行目の選択](../../local/evidence/ui-fidelity/UIF-06-56/wide-row1.jpg) · [行メニュー](../../local/evidence/ui-fidelity/UIF-06-56/wide-context-crop.jpg) · [900 ptでDestまで移動](../../local/evidence/ui-fidelity/UIF-06-56/narrow-right-scroll.jpg)

## 保存・別起動と判定

L・D。子窓を閉じると元のSegmentに戻った。Macではウィンドウが通常サイズへ戻るため、検証では最大化の操作を行った。Save Project後の独立プロセスで条件の1・2と3〜32、Repeat 2、Music Timeの端点、Resetオフ、Variation 1・2の表示を確認した。各幅22ファイルは前回の保存版と全バイト一致し、2音と32条件もRIFFから独立に読んだ。Release CTestは145件成功。[閉じた直後のSegment](../../local/evidence/ui-fidelity/UIF-06-56/wide-returned.jpg) · [別起動した表](../../local/evidence/ui-fidelity/UIF-06-56/narrow-reopen-grid.jpg) · [独立照合](../../local/evidence/ui-fidelity/UIF-06-56/verification.json) · [照合スクリプト](../../local/evidence/ui-fidelity/UIF-06-56/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-56/ctest-release.log)

単独試聴資料は累計28／35図。専用子窓、32行、選択色、右クリックメニューとEsc、保存・別起動を修正して受入。網掛け・文字・メニュー余白の微差、子窓を閉じた後の最大化状態、IMAの動的照合は保留。次は図29〜32で行ドラッグ、条件セルの切替と戻し、選択した音符を保持してSegmentへ戻る操作を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
