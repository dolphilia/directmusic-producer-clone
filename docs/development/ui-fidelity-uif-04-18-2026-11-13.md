# UIF-04-18 4小節へ戻して右の2音を追加小節に復元

## 原版と比較条件

O。SEG-10・12の図26〜28を確認した。Number Measuresを5から4に下げると、上段の換算は `0:08:000`、無効なClocktime欄は0分10秒0ミリ秒・5 Measures。確定後は右の2音が同じ横位置で灰色の追加小節に戻る。原版のPlay From Startは8.001秒で自然終了し、Offset 0に戻った。原版の本文では末尾2音の発音が検出されず、初回と復帰後の4小節SGPはバイト一致。原版のSGPとWASAPI録音はチェックアウトに含まれていない。[原版の4小節への復帰](../../legacy/windows/docs/analysis/original-gui/seg-10-extra-bar-playback.md#clocktime-と末尾2音を本体に入れた比較) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-18/original.sha256)

L。UIF-04-17で保存した5小節・6音の素材を複製した。4/4、120 BPM、Repeat 0、Start 0、Immediate／After Prepare Time、PChannel 1、Band0のPiano 1。1280 ptと900 ptのReleaseと、保存後の別プロセスで照合した。[5小節の照合記録](ui-fidelity-uif-04-17-2026-11-13.md) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-18/input.sha256)

## 表示と保存

L。修正前は4に下げると、無効なClocktime欄も8秒・4 Measuresに変わった。修正後は小節指定で開いた時の下段を保持し、編集中は選択中のMeasuresと上段の時間換算を更新する。I。Clocktimeを初めて選ぶときは最新の小節数から換算し、すでに入力したClocktimeを持つ場合はその候補を保持する。[実装](../../apps/desktop/src/editors/SegmentCreation.cpp) · [Lengthの比較（左から原版、修正前、修正後）](../../local/evidence/ui-fidelity/UIF-04-18/length-comparison.png)

通常幅では下向きスピンとOK、900 ptではDownとReturnを使用した。両幅で上段に4と `0:08:000`、下段に10秒と5 Measuresを表示し、Extension bars 1とDisplay pick-up barオンを保持した。確定後のLengthは `4 Bars`。MIDI 69と71は同じ横位置にあり、ピアノロールの背景が本体の色から灰色に変わった。別起動でも4小節と灰色の追加小節を復元し、Lengthを開くとClocktime側の初期値は8秒・4 Measures。Clocktimeを選んで8秒を確認し、Cancelして小節指定を保持した。原版とはタイトルバー、子窓の枠、収録ツールバーの外観に差がある。[原版とMacの画面比較](../../local/evidence/ui-fidelity/UIF-04-18/screen-comparison.png) · [5小節と4小節のピアノロール](../../local/evidence/ui-fidelity/UIF-04-18/main-five-to-four.png) · [900 ptの入力](../../local/evidence/ui-fidelity/UIF-04-18/narrow-draft.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-18/accessibility.json)

SGPは `segh` の音楽長15360→12288 ticksだけが変わり、Start・Repeat・両ループ端点0、Boundary `0x400`、全トラックを保持した。右の2音は12672／13440 ticksに残った。両幅と別起動の無変更再保存後のSGPはUIF-04-11の4小節のSGPとバイト一致した。PROの差は子文書の参照日時だけだった。[独立検査](../../local/evidence/ui-fidelity/UIF-04-18/verification.json) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-04-18/results.sha256)

## 発音と自然終了

L。Play From StartのCore Audio出力を48 kHz・16 bit・ステレオWAVに収録した。3試行ともMIDI 67／60／63／65が −0.625／0.500／2.500／7.250秒に鳴った。8.250秒と8.750秒の前後で左右とも無音。ピックアップから本体終端までのPCMはUIF-04-12の小節指定のRepeat 0とサンプル一致した。通常幅の演奏SMFはPPQ 768で、4音のNote Onは0／1728／4800／12096 ticks、終端はピックアップの960 ticksを含む13248 ticks。12288 ticks・8.000秒で自然終了し、画面は先頭の位置線、緑の再生ボタン、Offset 0に戻った。Macの代替音源を使い、実音の録音・聴取と物理MIDIは未実施。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-18/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-18/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-18/reopen.wav) · [演奏SMF](../../local/evidence/ui-fidelity/UIF-04-18/main.mid)

図26〜28を修正して受入。Release CTest 145件が成功し、候補ZIP内の実行ファイルと検証したReleaseの一致を確認した。次は図29・30の子窓とProjectの閉鎖、保存確認、待機中のViewを照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-18/ctest-release.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-04-18/release.sha256)
