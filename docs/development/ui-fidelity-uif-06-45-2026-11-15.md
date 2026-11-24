# UIF-06-45 単独試聴の引継ぎとPatternのReset

## 原版と比較用Segment

O。図19〜23を個別に目視した。19はResetオンの単独1、20は両表示に戻した赤い2。21はResetオフの単独1、22は両表示に戻した赤い1。23は単独2のあと両表示に戻した赤い2。本文の収録表では、単独1のキー84はオフで引き継がれ、オンでは両表示に戻すとキー72になる。単独2のあとに両表示で再生するとオン／オフとも72。1回の再生では折返し2回を含めて同じキーが9回、`192 + 768 × n` tickに出た。本文と5図のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。原版の保存SGPと収録MIDI実物は手元と調査2コミットで未取得。[原版の比較表と5図](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-order.md#第1小節を実際に2回ループさせた比較) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-45/reference.sha256)

D。UIF-06-42のFarmGameProjectから比較用のSSBirdを派生させた。Segmentは7小節、PatternとPartは1小節、100 BPM、1/4・4グリッド。13だけを残し、マーカーとCCを除去し、第2グリッドに長さ192 tickの固定キー84と72をそれぞれVariation 1、2として設定した。Tempo、TimeSig、Chordの1CM7、Band1、内蔵AudioPathを引き継いだ。両表示、Lock ID None、`in order from first`、Music Time Loop 0〜768 tick・Repeat 2で、Resetオフ版とオン版を用意した。[派生手順](../../local/evidence/ui-fidelity/UIF-06-45/prepare.py) · [Resetオフ版](../../local/evidence/ui-fidelity/UIF-06-45/wide-off/SSBird.sgp) · [Resetオン版](../../local/evidence/ui-fidelity/UIF-06-45/wide-cold/SSBird.sgp)

## 実装と照合

L。修正前の両表示・Resetオフの初回も折返しは2回で、Note On時刻は原版の記録と一致した。キーは最初の3音が84、その後が72、84、72、84、72、84で、Patternの反復に合わせて選択が交互になった。[修正前のMIDI](../../local/evidence/ui-fidelity/UIF-06-45/before-both-off.mid) · [修正前の折返し表示](../../local/evidence/ui-fidelity/UIF-06-45/before-both-off-folded-pt.jpg)

D・I。観測したLock ID Noneの順番再生を対象とし、内蔵Patternの試聴で採用されたVariationを、文書とPartRefごとに実行中の状態として保持した。候補に残る選択はPatternの反復でも用い、Resetオフで次の試聴に引き継ぐ。Resetオンで新たに開始する場合は前回の選択を使わない。原版で観測した候補1・2の初回を再現するため、保持した選択がない場合は有効な候補の先頭の次を使う方式とした。この初期化規則は観測に基づく近似で、候補が3件以上の原版挙動は未照合。選択の記憶は実際の再生開始が成功したときに更新する。[内蔵Patternの試聴準備](../../apps/desktop/src/playback/SegmentPlayback.cpp#L501) · [試聴の選択規則](../../apps/desktop/src/playback/StylePlayback.cpp#L175) · [再生開始時の記憶](../../apps/desktop/src/Main.cpp#L1543)

L。1280／900 ptの両幅で、同じプロセスの中で単独試聴、自然終了、両表示への復帰を行った。各行の前後で表示と赤い番号を採取し、SMFのチャンネル13を照合した。履歴のない初回はオフ／オンとも赤い2とキー72。オフで単独1から両表示へ戻した直後にResetをオンへ変更した試行も、赤い2とキー72になった。オン保存版の初回は幅ごとに別プロセスで確認した。[1280 ptのオフ・単独1のあと](../../local/evidence/ui-fidelity/UIF-06-45/wide-off-after1-folded-pt.jpg) · [1280 ptのオン・単独1のあと](../../local/evidence/ui-fidelity/UIF-06-45/wide-on-after1-folded-pt.jpg) · [900 ptのオフ・単独2のあと](../../local/evidence/ui-fidelity/UIF-06-45/narrow-off-after2-folded-pt.jpg) · [900 ptのオン版の別起動初回](../../local/evidence/ui-fidelity/UIF-06-45/narrow-on-cold-folded-pt.jpg)

| Reset | 単独試聴でのキー | 両表示へ戻した後のキー |
| --- | ---: | ---: |
| オフ | 84 | 84 |
| オフ | 72 | 72 |
| オン | 84 | 72 |
| オン | 72 | 72 |

L・D。修正後22本のMIDIは、各試行に同じキーで9件のNote Onと、192 tick後のNote Offを含み、同じ操作では両幅で全バイト一致した。モニターで折返し2回、自然終了5.400秒・5,376 tick、出力名の消失、48 kHzのCore Audio callbackと収録ドロップ0を確認した。MacのSMFのテンポイベントは先頭の100 BPMのみで、原版記録の768、1,536 tickの同一テンポ再送とは差が残る。原版の反復部分では後続小節にも音符と斜線が見え、Macでは灰色の範囲と空のCC要約が見える。この比較用SegmentではDLS発音フレームは0で、実音の録音・聴取と物理MIDIは未実施。[折返しとイベント列](../../local/evidence/ui-fidelity/UIF-06-45/verification.json) · [900 ptのモニター](../../local/evidence/ui-fidelity/UIF-06-45/narrow-on-cold-take-monitor.json)

D。試聴操作を保存せず終了し、比較に使った5コピーはそれぞれ22ファイルの内容が初期状態と一致した。既存の内蔵Pattern試験に、前回選択の保持、Reset、再生中の再準備、履歴なしの選択を追加した。同じ試験の通常再生で2つのVariationを順に演奏すること、DLSと左右のPCMを確認するチェックも成功した。Release CTestは145件成功。[既存試験への追加](../../tests/segment_ref_tests.cpp#L576) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-06-45/build-final.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-45/ctest-release.log)

## 判定

観測した順番再生で、単独試聴の引継ぎ、Reset、2回の折返しとMIDIを修正して受入。候補が3件以上の初期化、テンポの再送、反復範囲の描画は追加照合に残す。UIF-06-43の6小節の保留は、17小節へ延ばした試行と合わせて次のケースで再検証する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
