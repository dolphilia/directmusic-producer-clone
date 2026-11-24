# UIF-04-25 明示したImmediate／Quick Response

## 原版と境界一覧

O。SEG-10の図16〜18と録音表の第4試行を確認した。A-PrimaryはImmediate／Quick Response、C-PickupはBarline／After Prepare Timeで保存済み。Transition OptionsでUse Segment’s Defaultを外すと、図16の境界一覧にはImmediateからEnd of Segment Queueまで9項目が出る。図17のImmediate／Quick Responseを確定し、Aの3.488秒に要求すると、原版の報告ではC本体が3.755秒に始まった。図18ではAの位置線が第3小節線の手前に残り、MIDI 67と73は検出されなかった。[原版の明示指定と録音表](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md#transition-options-での明示指定) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-25/original.sha256)

L。修正前のMacの一覧は8項目。Segment EndがAlign項目の前にあり、Align to Segment Endという表記で、End of Segment Queueの項目がなかった。順序とラベルを図16に揃え、End of Segment Queueを既存のPrimary Queueに接続した。1280 ptと900 ptで9項目とBarlineの選択行を確認した。通常幅はクリック、900 ptと別起動はUp 3回とReturnでImmediateを選び、Quick Responseを指定してOKで確定した。同じプロセス内で設定画面を開き直し、ImmediateとQuick Response、Use Segment’s Defaultオフ、Align Options無効、Transition Segment／PatternがNoneであることを確認した。Macの一覧を開くと下にAlign Optionsの最終行が見える。[修正前の一覧](../../local/evidence/ui-fidelity/UIF-04-25/before-list.jpg) · [図16・17との比較](../../local/evidence/ui-fidelity/UIF-04-25/options-comparison.png) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-04-25/accessibility.json)

別のProjectコピーでEnd of Segment Queue／Quick Responseを指定し、Aの再生中にCを予約した。Status Barに`Primary Queue: C-Pickup`が出て、Aの自然終了時の16.000秒でCが始まった。これは追加した一覧項目から既存の経路へ到達することの確認。原版のQueueの発音挙動はこの図の範囲外。[Queue待機](../../local/evidence/ui-fidelity/UIF-04-25/queue-waiting.jpg) · [Cの開始](../../local/evidence/ui-fidelity/UIF-04-25/queue-started.jpg) · [callbackと保存値の独立検査](../../local/evidence/ui-fidelity/UIF-04-25/verification.json)

## Immediateの切替位置と発音

UIF-04-24の4/4、120 BPM、Repeat 0、Start 0のProjectを3組複製した。AとCのBoundaryタブで保存設定を確認し、Aの子窓を最大化して先頭再生した。Cの論理ノードを1回クリックするとTransportの選択はC、再生と子窓はAのまま。先頭再生のクリック要求から3.488〜3.489秒後にTransitionを要求した。Cへの切替後もAの子窓を保ち、即時停止後もAの赤い位置線が切替位置に残った。[図18との画面比較](../../local/evidence/ui-fidelity/UIF-04-25/transition-comparison.png) · [クリック要求時刻](../../local/evidence/ui-fidelity/UIF-04-25/click-timing.json)

| 試行 | Aの発音からC本体先頭まで | Aの位置線 | CのMIDI 60の立ち上がり |
| --- | ---: | ---: | ---: |
| 1280 pt | 3.488秒 | 5358 ticks | 3.988秒 |
| 900 pt | 3.488秒 | 5358 ticks | 3.988秒 |
| 別起動 | 3.509秒 | 5390 ticks | 4.009秒 |

3試行の48 kHz・16 bit・ステレオWAVでAのMIDI 50から無音区間を挟んでCのMIDI 60が鳴った。無音区間は切替から24,000サンプル。通常幅の演奏SMFではPPQ 768、AのNote Offが5358 ticks、CのMIDI 60のNote Onが6126 ticks、Note Offが6317 ticks。MIDI 67・73のNote Onは0件。Aの位置線は画素とcallbackで一致し、停止後のピークは0だった。Macの切替は原版報告値より約0.25〜0.27秒早い。原版録音の生データはチェックアウトに含まれておらず、操作要求と発音の間の差の内訳は未確定。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-25/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-25/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-25/reopen.wav) · [演奏SMF](../../local/evidence/ui-fidelity/UIF-04-25/main.mid)

3試行ともPROと両SGPがUIF-04-24の入力とバイト一致し、Aの`segh`は`0x20`、Cは`0x2420`だった。図16〜18の一覧、操作、切替位置と発音を修正して受入。Release CTest 145件成功。ZIPの展開物は検証したアプリと内容が一致した。実音の録音・聴取と物理MIDIは未検証。次は図19・20で同じImmediateのAfter Prepare Timeを扱う。[保存物と証拠のSHA-256](../../local/evidence/ui-fidelity/UIF-04-25/results.sha256) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-25/ctest-release.log) · [ReleaseとZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-25/release.sha256)
