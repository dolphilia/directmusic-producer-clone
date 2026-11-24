# UIF-06-54 第1小節の2回の折返しと収録テンポ

## 原版と比較用Project

O。SEG-14の図13〜18を個別に目視した。図13はRepeat 0でMusic Timeの端点が無効。図14はRepeat 2、Music Timeで開始1:1:1:0・終了2:1:1:0、InfiniteとClock Time Loopingはオフ。図15はPatternのResetオフ。図16と17では赤い1が2回目の折返し後と第3小節に残る。表示は順にElapsed／Offset 1.264／0.063秒と2.482／1.281秒。図18のResetをオンにした直後の再開では、本文によると両表示でキー72。原版の記録では5.4秒・9音で、SMFは768、1,536 tickにもテンポイベントを含む。本文と6図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致。原版のSMF・SGP実物と監査JSONは作業ツリーと調査2コミットで未取得。[図13〜18と収録記録](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-order.md#第1小節を実際に2回ループさせた比較) · [資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-54/reference.sha256)

D。UIF-06-53の保存版を複製した。SSBirdは7小節、PChannel 13、1小節のPatternとPart、100 BPM・1/4・4グリッド、Resetオフ・両表示。比較用の2音は固定音高、velocity 96で、Repeat 0時点の保存値にすでに0〜768 tickの範囲がある。Macの無効なLoop End欄には2が残り、図13で見える値は1。両幅でTreeの内側のSSBirdからF11でLoopを開き、Repeat 0で端点とリセット操作が無効であることを確認。上スピン2回でRepeat 2にし、終了Barに2を入力してTabで確定した。両端のBar／Beat／Grid／TickとClock Time・Infiniteのオフを確認した。[前回の保存版](ui-fidelity-uif-06-53-2026-11-15.md#保存と判定) · [Loop設定の3画面](../../local/evidence/ui-fidelity/UIF-06-54/loop-tabs.jpg)

## MIDIの差と修正

L。変更前のReleaseで単独1と両表示へ戻した初回を収録した。第1小節を3回、第2〜7小節を各1回、チャンネル13のキー84で9音。Elapsedは5.400秒で、折返し後と第3小節は赤い1。SMFのテンポは先頭の100 BPMの1件だった。[変更前のSMF](../../local/evidence/ui-fidelity/UIF-06-54/baseline-off-first.mid)

D。実際のSegmentの折返しを、レンダラー番号と音声フレームでMIDI収録へ通知するようにした。同じフレームの時計更新を取り込んでから、収録のテンポを決めるレンダラー自身の折返しで、再開位置のテンポを1件書く。別レンダラーの折返しだけが到着したフレームは現在のテンポをそのまま使う。既存のMIDI収録テストで、一定テンポの再送、境界で値も変わる場合の1件化、他レンダラーの折返し、音符と終端を照合した。[折返しの通知](../../modules/engine/src/renderer.cpp#L2916) · [収録のテンポ処理](../../apps/desktop/src/playback/MidiPerformanceCapture.cpp#L63) · [収録回帰試験](../../tests/midi_file_tests.cpp#L95)

## 両幅での4試行と保存

L。1280／900 ptで、それぞれ同じプロセス内でResetオフの単独1、両表示に戻した初回・再開、単独試聴を挟まずResetをオンにした両表示の順で収録。Resetオフの3回は第1小節への2回目の折返しと第3小節で赤い1、最後のResetオンでは両地点とも赤い2。オフの両表示初回のアクセシビリティ採取は、1280 ptで1.291／0.091秒と2.411／1.211秒、900 ptで1.333／0.133秒と2.443／1.243秒。各地点でElapsedとOffsetは1.200秒差、2回の折返しに相当する。Macは採取時刻が原版の図と異なり、同じ小節と折返し状態で比較した。[1280 ptの2回目の折返し](../../local/evidence/ui-fidelity/UIF-06-54/wide-off-first-folded.jpg) · [900 ptの第3小節](../../local/evidence/ui-fidelity/UIF-06-54/narrow-off-first-after.jpg) · [Resetオンの赤い2](../../local/evidence/ui-fidelity/UIF-06-54/narrow-on-after-toggle-after.jpg)

L・D。修正版の8本は全て、四分音符768 tick、Note Onは192＋768×n（n＝0〜8）、Note Offは192 tick後。全てのSMFが0・768・1,536 tickで600,000 µs／四分音符を1件ずつ持つ。Resetオフの6本はキー84で、テンポ2件を除くと変更前と全イベント・終端が一致。Resetオンの2本はキー72。同じ操作の収録は両幅で全バイト一致した。SMF終端は6,912 tickで、Transportの自然終了は元の位置5,376 tick、経過5.400秒・折返し2回。全試行とも自然終了表示で赤い番号と収録ファイル名が消えた。48 kHzのCore Audio callbackと収録ドロップ0を確認。比較用入力のDLS発音フレームは0で、実音の録音・聴取と物理MIDIは未実施。[独立照合](../../local/evidence/ui-fidelity/UIF-06-54/verification.json) · [照合スクリプト](../../local/evidence/ui-fidelity/UIF-06-54/verify.py) · [修正版のSMF](../../local/evidence/ui-fidelity/UIF-06-54/wide-off-first.mid)

L・D。保存後の別プロセスで、Repeat 2、0〜768 tick、Music Time、Resetオン、Variation 1・2の両表示を確認した。両幅のSGPは全バイト一致し、複製元からの差は `segh` のRepeatと `ptnh` のReset各1バイト。PROはSSBird参照の更新時刻だけが変わり、残り20ファイルは一致した。Release CTestは145件成功。[900 ptの別起動のLoop](../../local/evidence/ui-fidelity/UIF-06-54/narrow-reopened-loop.jpg) · [別起動のReset](../../local/evidence/ui-fidelity/UIF-06-54/narrow-reopened-pattern.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-54/ctest-final.log)

## 判定

単独試聴資料は累計23／35図。2回の折返し、Resetの切替、SMFの3件のテンポと保存・別起動を修正して受入。Loop浮動窓下部の余白、Repeat 0で無効になった終了Barの表示値、原版SMF実物との全イベント比較は相違または保留。次は図24・25で自然終了時の赤い番号の消灯を照合し、既読の図19〜23で単独試聴の条件をそろえる。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
