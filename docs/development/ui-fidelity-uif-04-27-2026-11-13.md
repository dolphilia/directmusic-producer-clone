# UIF-04-27 明示したBarline／Quick Responseの遅い要求

## 原版と比較条件

O。SEG-10の図21〜23と録音表の第6試行を確認した。保存済みのA-PrimaryはImmediate／Quick Response、C-PickupはBarline／After Prepare Time。図21ではUse Segment’s Defaultを外し、Barline／Quick Responseを明示している。Aの3.474秒に切替を要求し、C本体は4.005秒から始まった。MIDI 73がAの持続音に重なり、MIDI 67は検出されなかった。図22のAの位置線は第3小節の手前、図23では第3小節線に残る。原版の録音と保存物の生データはチェックアウトに含まれていない。[原版の図と録音表](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md#transition-options-での明示指定) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-27/original.sha256)

L。UIF-04-26のReleaseとProjectを使った。4/4、120 BPM、Repeat 0、Start 0。Transition OptionsでUse Segment’s Defaultを外し、Barlineを選び、After Prepare TimeからQuick Responseに切り替えて確定した。1280 ptと別起動ではクリック、900 ptでは境界のReturnとTimingの上矢印を使い、Quick Responseへフォーカスが移ることを確認した。同じプロセス内でダイアログを開き直し、Barline／Quick Response、マーカーオフ、Transition SegmentとPatternがNoneであることを確認した。3試行でPROと両SGPは入力とバイト一致し、`segh`はAが`0x20`、Cが`0x2420`だった。[設定の画面比較](../../local/evidence/ui-fidelity/UIF-04-27/options-comparison.png) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-04-27/accessibility.json) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-04-27/results.sha256)

## 待機と再演奏

Aの子窓を最大化して先頭再生し、Cの論理ノードを単クリックした。3試行とも先頭再生のクリック要求から3.475秒後にTransitionのクリックを要求した。切替待機中もAの位置線は第2小節内を進み、MacのStatus Barに`Transition queued: C-Pickup`が表示された。Cが同じ再生回の4.000秒に始まると、Aの位置線は6144 ticksの第3小節線で止まった。通常幅・別起動では画像上のx=926 px、900 ptではx=850 px。Stop Immediatelyの後も同位置で、Core Audio callbackピークは0だった。[待機と切替の画面比較](../../local/evidence/ui-fidelity/UIF-04-27/transition-comparison.png) · [クリック要求時刻](../../local/evidence/ui-fidelity/UIF-04-27/click-timing.json) · [通常幅のcallback記録](../../local/evidence/ui-fidelity/UIF-04-27/main-series.jsonl)

| 事象 | Aの発音からの時刻 | 通常幅の演奏SMF |
| --- | ---: | ---: |
| CのMIDI 67の予定位置 | 3.375秒、3試行とも検出なし | Note Onなし |
| CのMIDI 73がAのMIDI 50に重なる | 3.875秒 | 5952 ticks |
| C本体先頭、AのMIDI 50が停止 | 4.000秒 | 6144 ticks |
| C本体のMIDI 60 | 4.500秒 | 6912 ticks |

3本の48 kHz・16 bit・ステレオWAVで、3.875秒からの50 ms窓にMIDI 50と73の基音を同時に確認した。C本体のMIDI 60は切替から24,000サンプル後に始まった。通常幅の演奏SMFはPPQ 768。MIDI 73のNote Offは6048 ticks、MIDI 60のNote Offは7103 ticks。Macの切替時刻と原版の報告値との差は5 msだった。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-27/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-27/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-27/reopen.wav) · [演奏SMF](../../local/evidence/ui-fidelity/UIF-04-27/main.mid) · [画素・音声・保存値の独立検査](../../local/evidence/ui-fidelity/UIF-04-27/verification.json)

図21〜23の操作と発音は現行Releaseで受入。Release CTest 145件成功。実音の録音・聴取と物理MIDIは未検証。次は同じ指定で、図24・25の早い要求を照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-27/ctest-release.log) · [検証したReleaseとZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-27/release.sha256)
