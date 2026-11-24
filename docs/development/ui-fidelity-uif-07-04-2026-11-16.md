# UIF-07-04 Insert直後のGroove Level Properties

## 原版と変更前

O。図14を目視した。391×200 pxのモデルレス `Groove Level Properties` にGrooveタブ1枚がある。左のEmbellishment一覧は上からIntro、Fill、Break、End、Custom、Noneで、Noneが青い。下のCustom Embellishmentの数値欄とスピンは灰色。右上のGroove Levelには1と±0のスピン欄があり、その下のNoneチェックはオフ。右下のRepeat Patternには `Random (default)` が表示される。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#groove-level-と繰り返し) · [図14](../../legacy/windows/docs/analysis/original-gui/figures/evt-14-groove-insert.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-04/original.sha256)

L。UIF-07-03の空小節の保存版Project2を幅別に複製した。同ケースのReleaseでInsert直後を採取した画像には、Grooveを含む5タブ、縦に並ぶNone、Level 1、±0がある。Embellishmentはコンボで、Repeat Patternは下方にスクロールすると現れる。Custom Embellishment欄はなかった。[前回の比較入力](ui-fidelity-uif-07-03-2026-11-16.md#原版と比較入力) · [変更前のInsert直後](../../local/evidence/ui-fidelity/UIF-07-03/narrow-insert-dispatch.jpg)

## 初期配置と操作

I・L。Grooveタブ1枚とし、既存の一覧・スピン・チェック・コンボの描画を使って、左にEmbellishment、右にGroove LevelとRepeat Patternを配置した。Groove LevelのチェックをNoneと表示し、読み上げ名は `No Groove Level` とした。391×200 ptで初期値を一画面に収めた。別形式の既存値を表示できるようにし、従来の `End and Intro` と時刻欄には一覧とページのスクロールで到達できる。900 ptの別起動で時刻欄 `2:1:0` を確認した。[Grooveページの実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L4055) · [浮動窓の寸法](../../apps/desktop/src/Main.cpp#L765) · [900 ptのInsert直後](../../local/evidence/ui-fidelity/UIF-07-04/narrow-insert-full.jpg) · [従来の時刻欄](../../local/evidence/ui-fidelity/UIF-07-04/narrow-position-scroll.txt)

L。macOS 15.6.1、Retina 2×のReleaseで、1280 ptはメニューの↓／Return、900 ptはクリックでInsertを実行した。両幅で一覧のNoneが選択され、Level 1、±0、チェックのオフ、無効なCustom Embellishment、Randomを確認した。第2小節に `1` が白字で出て小節全体の選択と `2:1:0` を保持した。1280 ptは閉じるボタン、900 ptはCmd＋Wで窓を閉じ、Timelineに復帰してI／Oで横ズームした。画像の一部は本体と浮動窓の合成で、初期値と選択はアクセシビリティ記録でも照合した。[1280 ptのInsert直後](../../local/evidence/ui-fidelity/UIF-07-04/wide-insert.txt) · [1280 ptの閉じた直後](../../local/evidence/ui-fidelity/UIF-07-04/wide-closed.jpg) · [900 ptのフォーカス復帰](../../local/evidence/ui-fidelity/UIF-07-04/narrow-closed.txt)

## 保存・別起動と判定

L・D。両幅で初期値を保存し、Undoで第2小節が空になること、再保存したSegment1.sgpが挿入前と全バイト一致することを確認した。Redo後の保存は両幅とも最初の挿入後と全バイト一致。RIFFの差はGroup 1の `cmnd` に増えた3072 clocksの1件、計12バイトだった。0始まりの小節1・拍0、Embellishment 0、Level 1、範囲0、繰り返し0。既存の9トラック、Groove Trackのヘッダー、Segment2の内容と更新時刻を保持した。PROは最終保存時にSegment1参照のサイズと更新時刻のみ変化した。Undo直後の採取はSegment単体の保存までを確認し、対照コピーではProject保存を別操作として確認して参照のサイズも1418バイトへ戻った。[Undo後の空小節](../../local/evidence/ui-fidelity/UIF-07-04/narrow-undone-menu.txt) · [対照コピーのProject保存](../../local/evidence/ui-fidelity/UIF-07-04/undo-settle-project-stats.json) · [RIFFとファイル照合](../../local/evidence/ui-fidelity/UIF-07-04/verification.json)

L。別PIDでProject2を開き直し、両幅で第2小節のGroovesを選んでF11を押し、None、1、±0、Randomと無効欄を再確認した。1280 ptではLevel欄にフォーカスして↑／↓で2→1に戻せた。Releaseビルドと `command_codec`、`transport_cues` を含むCTest 145件が成功した。比較中のTransport起動回数は0だった。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-04/wide-reopened-properties.txt) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-04/narrow-reopened-properties.txt) · [Levelのキー操作](../../local/evidence/ui-fidelity/UIF-07-04/wide-reopened-level-up.txt) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-04/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-04/ctest-release.log)

図14を目視し、GrooveとLyric資料は累計4/21。Insert直後の配置と初期値、フォーカスと保存・別起動を修正して受入。Customの選択と番号編集は未実装。タイトルバーと字形、原版の初期フォーカスやキー順は保留。次は図18でRepeat Patternの一覧を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-18-groove-repeat-options.jpg)
