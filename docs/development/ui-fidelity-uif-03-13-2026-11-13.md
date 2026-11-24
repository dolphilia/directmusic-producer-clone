# UIF-03-13 空のCC行とAdd New CC Track

## 原版の根拠と受入条件

- O。5.3.0.900、96 DPI、1280×752 px、4/4、約150 px／小節、停止中。第1 Partを展開すると鍵盤の下に `CC`、時間領域の左端に `No CC Tracks`、右端に小さな四角いボタンがある。右クリックでは `Add New CC Track...` だけが有効。メニューの `Draw Curve` と `Properties` には `Ins` と `F11` が並ぶ。[初期状態](../../legacy/windows/docs/analysis/original-gui/figures/cc-06-expand-first.jpg) · [空行メニュー](../../legacy/windows/docs/analysis/original-gui/figures/cc-07-empty-menu.jpg)
- O。382×146 pxのダイアログは左に説明と `PBend - create`、右に縦並びのOKとCancel。種別の先頭はPBend、Mono AT、Poly AT、RPN、NRPN、続いて番号順。RPNを選んだ状態では `RPN/NRPN Type`、上下ボタン、値0に対応する `Pitch Bend Range` が下段に現れる。Cancel後は淡黄色の空行に戻り、開き直すと初期選択に戻る。[原版の手順](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md#空の-cc-と種別追加) · [図06〜11](../../local/evidence/ui-fidelity/UIF-03-13/original.jpg)
- L。変更前のMacでは空行の右端に＋を描き、空行のメニューは3項目。追加ダイアログはJUCE AlertWindowで、PBendでも無効な数値欄が見え、RPNを選ぶと項目名は `RPN 0 - create`、上下ボタンはなかった。[変更前の空行](../../local/evidence/ui-fidelity/UIF-03-13/before-empty.jpg) · [初期状態](../../local/evidence/ui-fidelity/UIF-03-13/before-dialog.jpg) · [RPN](../../local/evidence/ui-fidelity/UIF-03-13/before-rpn.jpg)

1. 第1 Partを展開し、空行のラベル、右端の形と位置、右クリックメニューの順序と有効状態を1280 ptと900 ptで照合する。
2. 初期のコンボ、種別一覧の先頭、RPN／NRPN欄の表示とスピン、RPN 0の説明を確認する。CancelとEsc後に同じPartの空行に戻り、再表示でPBendに戻ることを確かめる。
3. 空行の確認と取消しの後に保存し、ProjectとSGPを入力と比較する。既存のOK経路は別の検証用コピーで保存とUndoを照合する。

## 実装とReleaseでの照合

macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、2段のツールバーで照合した。UIF-03-01のPChannel 1／2／10の3 Partと4音を含むProjectを複製し、4/4、停止中、150 pt／小節、第1 Partのみ展開。原版のWindows作業ディレクトリにあった素材はcheckoutに含まれていない。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-13/prepare.py) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-03-13/input.sha256)

空のCC行は22 ptで、左の `CC` を薄紫の欄に描き、時間領域には `No CC Tracks` を置いた。右端の17×16 ptのボタンは四角い開閉記号を使う。空行では無効で、レーンがあると展開できる。空行を右クリックすると10項目が原版の順序で並び、`Add New CC Track...` だけを選べる。表示したメニューの枠は255×251 ptで、原版の切り出しは255×253 px。両幅で空行とメニューの入口を確認した。[Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp) · [1280 ptの空行](../../local/evidence/ui-fidelity/UIF-03-13/main-empty.jpg) · [メニューの切り出し](../../local/evidence/ui-fidelity/UIF-03-13/main-menu-crop.png) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-03-13/narrow-menu.jpg)

追加ダイアログを382×146 ptとし、説明とコンボを左、OK／Cancelを右に縦並びにした。初期フォーカスは `PBend - create`。種別一覧は244×206 ptで、PBendからCC11までの17行を12 pt間隔で表示する。原版図09は245×206 px。両幅で先頭17行の表示と順序を照合し、EndでCC127まで進めることを確認した。コンボとスピンの描画は、それぞれBoundaryとSegment Lengthの部品を共通化して使った。[ダイアログの実装](../../apps/desktop/src/editors/SegmentCreation.cpp) · [種別一覧](../../local/evidence/ui-fidelity/UIF-03-13/main-types.jpg) · [一覧の末尾](../../local/evidence/ui-fidelity/UIF-03-13/main-types-end.jpg)

RPN／NRPNを選んだときだけ数値欄と上下ボタンが現れる。1280 ptでキー操作からRPNを選び、スピンで0→1→0と変更すると `Pitch Bend Range` が表示→非表示→表示となった。900 ptではNRPNを選び、16384を入力するとOKが無効になった。一覧をEscで閉じると元の選択を保持し、一覧のクリックでRPNを選べた。CancelとダイアログのEscでは同じPartの淡黄色の空行に戻り、開き直すと `PBend - create` と非表示の数値欄に戻った。[RPNの表示](../../local/evidence/ui-fidelity/UIF-03-13/main-rpn-crop.png) · [900 ptのCancel後](../../local/evidence/ui-fidelity/UIF-03-13/narrow-escape.jpg) · [操作のアクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-13/accessibility.json)

取消し後の保存は入力と全バイト一致した。900 ptの検証用コピーでOKからPBendを追加すると、SGPに第1 Partの `qCCL` だけが加わり、4音の `evtl` とその他のRIFFリーフは一致した。Ctrl+Z後の保存は入力と全バイト一致。確定時のSGPは別プロセスでもPBendを復元し、追加ダイアログの初期表示は `PBend` になった。Projectと2文書は両幅で最後に入力と一致した。ReleaseビルドとCTest 144件が成功し、候補ZIP内の実行ファイルは検証候補と一致した。[保存値の検査](../../local/evidence/ui-fidelity/UIF-03-13/verification.json) · [別起動](../../local/evidence/ui-fidelity/UIF-03-13/reopen-pbend.jpg) · [CTest](../../local/evidence/ui-fidelity/UIF-03-13/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-13/release-archive.sha256)

### 受入と残差

空行・メニュー・初期選択・RPN欄・Cancelを受入。MacのダイアログにはmacOSのタイトルバー、種別一覧には現行Mac版のスクロールバーが残る。Computer Useのダイアログ画像は背後の本体ごと縮小して合成されたため、枠寸法は実装と採取サイズ、欄の状態はアクセシビリティ記録で照合した。原版の一覧でのキー入力と空の右端ボタンの押下は未観測。追加はレーンの宣言のみで、曲線の作成・発音はこのケースで試していない。[ダイアログの採取画像](../../local/evidence/ui-fidelity/UIF-03-13/main-dialog.jpg)

### SEG-08の資料確認

本文と全34画像を確認した。図06〜11を本ケースに使用し、図16〜17はPBendの要約・展開、図18〜31は描画・ハンドル・Properties、図34〜46はExpressionの追加・開閉・選択、図50〜62は取消し・保存・再起動の根拠とした。押下中のプレビュー、複数曲線の選択、上下限、音への効果は原版で追試対象とされている。[図版1](../../local/evidence/ui-fidelity/UIF-03-13/original-1.jpg) · [図版2](../../local/evidence/ui-fidelity/UIF-03-13/original-2.jpg) · [図版3](../../local/evidence/ui-fidelity/UIF-03-13/original-3.jpg) · [図版4](../../local/evidence/ui-fidelity/UIF-03-13/original-4.jpg) · [図版5](../../local/evidence/ui-fidelity/UIF-03-13/original-5.jpg) · [図版6](../../local/evidence/ui-fidelity/UIF-03-13/original-6.jpg) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-13/original.sha256)
