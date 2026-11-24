# UIF-06-55 ループ付き試聴の自然終了とVariation番号

## 原版と入力

O。SEG-14の図24・25を個別に目視した。両方とも緑の再生ボタン、空のMIDI出力欄、Offset 0.000秒、先頭のカーソル。図24はElapsed 5.418秒で赤い2が残り、図25は5.406秒で赤い番号が消えている。本文は別の回の自然終了を記録しており、自然終了から採取までの時間、消灯した時刻、赤が残る条件は未計測。既読の図19〜23は、単独試聴から両表示へ戻す手順と選択番号の参照にした。本文と図19〜25は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致。原版の全採取画像、SGP・SMF実物、監査JSONは手元と調査2コミットで未取得。[赤い2が残った図24](../../legacy/windows/docs/analysis/original-gui/figures/varorder-24-stop-red.jpg) · [消灯した図25](../../legacy/windows/docs/analysis/original-gui/figures/varorder-25-stop-clear.jpg) · [原版の記述](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-order.md#第1小節を実際に2回ループさせた比較) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-55/reference.sha256)

D。UIF-06-54の保存版を幅ごとに複製した。7小節・100 BPM・1/4、PChannel 13の1小節Pattern。Music Timeの0〜768 tick・Repeat 2、InfiniteとClock Time Loopingはオフ。固定音高・velocity 96、両表示、Resetオンから始めた。両幅のLoopとPatternタブで設定を読み取った。[入力の来歴](ui-fidelity-uif-06-54-2026-11-15.md#両幅での4試行と保存) · [900 ptのLoop](../../local/evidence/ui-fidelity/UIF-06-55/narrow-loop.jpg)

## 自然終了前後の採取

L。1280／900 ptでそれぞれ、Resetオンの単独1・両表示に戻した初回と再開、Resetオフの単独1・両表示に戻した初回と再開をGUIで試した。各回をPlay From Startから自然終了させ、同じ幅では同じプロセス内で順に行った。第7小節、終了付近、最初に停止を読めた時点、収録完了後の2点を採取した。別起動の各1回を含め、14回でアクセシビリティ観測98点、うち停止43点。最初の停止観測に画像を伴う10回と、次の観測で画像を取得した4回で消灯を目視した。[1280 ptの第7小節](../../local/evidence/ui-fidelity/UIF-06-55/wide-on-both-last-bar.jpg) · [最初の停止観測](../../local/evidence/ui-fidelity/UIF-06-55/wide-on-both-boundary-3.jpg) · [両幅の操作欄の比較](../../local/evidence/ui-fidelity/UIF-06-55/transport-and-variation.jpg)

L。再生中はStop ImmediatelyとStop at Boundary、ファイル名と赤い番号が表示された。各回の最後の再生観測は画面のElapsed 5.323〜5.397秒。最初の停止観測は全14回でPlay From StartとPlay、空のMIDI出力名、Elapsed 5.400秒、Offset 0.000秒、赤い番号なし。編集カーソルは先頭に戻り、収録後の2点でも同じ状態だった。最後の再生観測から最初の停止観測までのツール応答間隔は63〜96 ms。これはGUIの観測間隔で、消灯時刻の実測値にはできない。音声側のモニターは独立した200 ms周期で、採取時刻の裏付けと自然終了の確認に使った。[1280 ptの観測列](../../local/evidence/ui-fidelity/UIF-06-55/wide-on-both-trace.json) · [900 ptの観測列](../../local/evidence/ui-fidelity/UIF-06-55/narrow-cold-reopen-trace.json) · [900 ptの停止画面](../../local/evidence/ui-fidelity/UIF-06-55/narrow-cold-reopen-first-stopped-visible.jpg)

## 再開と保存

| Reset | 操作 | 第7小節の赤い番号 | チャンネル13のキー |
| --- | --- | ---: | ---: |
| オン | 単独1、両表示の初回、再開 | 1 → 2 → 2 | 84 → 72 → 72 |
| オフ | 単独1、両表示の初回、再開 | 1 → 1 → 1 | 84 → 84 → 84 |
| オフ | 別起動の両表示の初回 | 2 | 72 |

L・D。14本は各9音。Note Onは192＋768×n（n＝0〜8）、Note Offは192 tick後。テンポは0・768・1,536 tickの100 BPM。キーごとにUIF-06-54の修正版SMFと全バイト一致し、5.400秒・折返し2回で自然終了した。48 kHzのCore Audio callbackと収録ドロップ0を確認した。比較用入力のDLS発音フレームは0で、実音の録音・聴取と物理MIDIは未実施。[全試行の独立照合](../../local/evidence/ui-fidelity/UIF-06-55/verification.json) · [照合スクリプト](../../local/evidence/ui-fidelity/UIF-06-55/verify.py)

L・D。両表示に戻してSave Projectし、別起動でRepeat 2、端点0〜768 tick、Resetオフ、表示マスク3を確認した。両幅のSGPは全バイト一致し、複製元との差は `ptnh` のResetフラグの1バイト。PROの差はSSBird参照の更新時刻のみで、他の20ファイルは複製元と一致した。Release CTestは145件成功。[別起動のReset](../../local/evidence/ui-fidelity/UIF-06-55/narrow-reopened-pattern.jpg) · [別起動初回のSMF](../../local/evidence/ui-fidelity/UIF-06-55/narrow-cold-reopen.mid) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-55/ctest-release.log)

## 判定

単独試聴資料は累計25／35図。図25相当の自然終了、停止後の再演奏、保存・別起動を現行実装で受入。図24の停止後にも赤い2が残る状態は今回の観測に現れず、残留条件と消灯時刻の照合を保留する。次は図26〜28でVariation Choicesの表、行選択、右クリックメニューを照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
