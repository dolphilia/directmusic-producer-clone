# UIF-06-49 第4小節へのChord挿入と2C♯Mの保存

## 原版と入力

O。SEG-14の図21・22を個別に目視した。図21では空の第4小節を選び、Keep ConstantのMIDI Notes (M)にチェックがある。図22ではFunctionality (F)を選んだ行の第4小節に `2C#M` が入り、Chord/Scaleにルート `2C#`、名前 `M`、Sharpsと上から4・3・2・1の鍵盤がある。本文は、上スピン1回で変更し、保存した位置が2,304 tick、4段のルートが13と記録している。別のChord Trackの観測も、新規挿入直後を `2CM` と記録している。本文と今回の2図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のSHA-256と一致。原版の保存SGPと監査JSONは手元と調査2コミットで未取得。[図21](../../legacy/windows/docs/analysis/original-gui/figures/varplay-21-keep-functionality.jpg) · [図22](../../legacy/windows/docs/analysis/original-gui/figures/varplay-22-chord-change.jpg) · [今回の原版観測](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-playback.md#コード変更の有無と再生結果) · [挿入直後の原版観測](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md#追加と拍単位の挿入) · [資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-49/reference.sha256)

D。UIF-06-47の17小節・条件付きExit版を幅ごとに複製した。SSBirdは1/4、100 BPM。Chord Trackは先頭の1CM7だけで、PChannel 13の第4小節にVariation 1のEnterとVariation 2の条件付きExitがある。[入力の来歴](ui-fidelity-uif-06-47-2026-11-15.md)

## 挿入時の初期値とGUI照合

L。修正前の1280 ptでは、Fを選んだ後のInsertで1CM、上スピン1回で1C♯Mになった。保存SGPの新規Chordは全4段をまとめたSubChord 1件で、ルートは1だった。[修正前の挿入](../../local/evidence/ui-fidelity/UIF-06-49/baseline-insert-properties.jpg) · [修正前のスピン後](../../local/evidence/ui-fidelity/UIF-06-49/baseline-root-up.jpg) · [修正前の保存SGP](../../local/evidence/ui-fidelity/UIF-06-49/baseline/SSBird.sgp)

D・I。TimelineのInsert Chordで、2Cをルート12とし、メジャーのSubChordをレベル1〜4に1件ずつ生成するようにした。初期Scale Rootは0で、上スピンは既存の転調処理によりChord RootとScale Rootをそれぞれ1つ上げる。原版の当該保存版で得られた比較値は、時刻とChord Rootまで。[挿入処理](../../apps/desktop/src/editors/Timeline.cpp#L7040)

L。1280／900 ptで第4小節の空セルからKeep Constantを開き、Mの初期チェックを確認してFunctionality (F)を選んだ。同じ空セルのInsertから閉じていたPropertiesが開き、Chord/Scaleは2C、M、Sharps、4:1:0。上スピンを1回押すと4段ともC♯2がルートになり、Timelineの先頭に1CM7、第4小節に2C♯Mが表示された。Macの選択中のChord行は灰色を基調とし、PropertiesにはmacOSのタイトルバーと共通タブが並ぶ。原版の行の淡黄色と鍵盤横の試聴ボタンの配置には表示差が残る。[Mの初期メニュー](../../local/evidence/ui-fidelity/UIF-06-49/wide-menu-m.jpg) · [Fの設定](../../local/evidence/ui-fidelity/UIF-06-49/narrow-menu-f.jpg) · [挿入直後の2C](../../local/evidence/ui-fidelity/UIF-06-49/wide-insert-props.jpg) · [1280 ptのTimeline](../../local/evidence/ui-fidelity/UIF-06-49/wide-transposed.jpg) · [900 ptのChord/Scale](../../local/evidence/ui-fidelity/UIF-06-49/narrow-transposed-props.jpg)

## Undo・Redoと保存の独立照合

L・D。両幅でUndoを2回行い、2C♯M→2CM→空セルになった。Redoを2回行い、2CM→2C♯Mが戻った。Undoで空セルに戻したSGPは入力と全バイト一致し、2CMの3状態（挿入直後・上スピンのUndo後・挿入のRedo後）も全バイト一致した。最終版を別プロセスで開き、Fのチェックと4:1:0の2C♯M、Propertiesの4段を確認した。FはMacの文書別UI設定から復元した。[空セルに戻した状態](../../local/evidence/ui-fidelity/UIF-06-49/wide-undo-insert.jpg) · [再挿入のRedo](../../local/evidence/ui-fidelity/UIF-06-49/narrow-redo-insert.jpg) · [別起動のF](../../local/evidence/ui-fidelity/UIF-06-49/wide-reopen-menu.jpg) · [別起動のChord/Scale](../../local/evidence/ui-fidelity/UIF-06-49/narrow-reopen-props.jpg)

D。最終版の `cord/crdb` は名前M、2,304 tick、0起点の小節3・拍0。4件のChord Rootはすべて13、Scale Rootは1だった。SGPの差はChordリストの末尾に追加したレコード140バイトとその親チャンクのサイズ欄だけで、先頭の1CM7と、Patternのノート・曲線・マーカー・Part参照は全バイト一致した。同じ状態の両幅のSGPも全バイト一致。PROの差はSSBirdの時刻とサイズだけで、他の20文書は全バイト一致。Release CTestは145件成功。[独立照合](../../local/evidence/ui-fidelity/UIF-06-49/verification.json) · [照合スクリプト](../../local/evidence/ui-fidelity/UIF-06-49/verify.py) · [1280 ptの保存Project](../../local/evidence/ui-fidelity/UIF-06-49/wide/FarmGameProject.pro) · [900 ptの保存Project](../../local/evidence/ui-fidelity/UIF-06-49/narrow/FarmGameProject.pro) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-49/ctest-release.log)

## 判定

Fでの2CM挿入、上スピンによる2C♯Mへの変更、2段階のUndo／Redo、保存・別起動を修正して受入。再生順資料は累計22／29図。次は今回の `wide`・`narrow` の各Projectを入力に、図23〜26の先行試聴とExit有無の演奏差を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
