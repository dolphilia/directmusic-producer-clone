# UIF-04-29 明示したBarline／After Prepare Time

## 原版と設定

O。SEG-10の図26・27と録音表の第8試行を確認した。図26ではUse Segment’s Defaultを外し、Barline／After Prepare Timeを明示している。Aの3.468秒で切替を要求すると、C本体は6.005秒から始まり、Aの位置線は第4小節線に残った。CのMIDI 67と73はそれぞれAの持続音に重なった。原版の録音と保存物の生データはチェックアウトに含まれていない。[原版の図と録音表](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md#transition-options-での明示指定) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-29/original.sha256)

L。UIF-04-28と同じRelease、4/4、120 BPM、Repeat 0、Start 0のProjectを使った。Aの保存設定はImmediate／Quick Response、CはBarline／After Prepare Time。Transition OptionsではUse Segment’s Defaultを外し、BarlineのままQuick ResponseからAfter Prepare Timeへ切り替えた。通常幅と別起動はクリック、900 ptは下矢印で選択し、フォーカスも移った。OKで確定し、設定画面を開き直して明示指定、マーカーオフ、Transition SegmentとPatternのNoneを確認した。3試行のPROと両SGPは入力とバイト一致し、`segh`はAが`0x20`、Cが`0x2420`だった。[設定の画面比較](../../local/evidence/ui-fidelity/UIF-04-29/options-comparison.png) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-04-29/accessibility.json) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-04-29/results.sha256)

## 待機と再演奏

1280 pt、900 pt、別起動でAの子窓を最大化して先頭再生し、Cの論理ノードを単クリックした。先頭再生のクリック要求から3.468〜3.469秒後にTransitionのクリックを要求した。Aは第3小節線を通過し、4.960〜4.981秒の第3小節内でも再生と位置線が進んだ。Status Barには`Transition queued: C-Pickup`が出た。Cは同じ再生回の6.000秒に始まり、Aの位置線は9216 ticksの第4小節線に残った。通常幅と別起動ではx=1118 px、900 ptではx=1004 px。即時停止後も位置線は同じ位置で、Core Audio callbackピークは0だった。[待機と切替の画面比較](../../local/evidence/ui-fidelity/UIF-04-29/transition-comparison.png) · [クリック要求時刻](../../local/evidence/ui-fidelity/UIF-04-29/click-timing.json)

| 事象 | Aの発音からの時刻 | 通常幅の演奏SMF |
| --- | ---: | ---: |
| CのMIDI 67がAのMIDI 50に重なる | 5.375秒 | 8256 ticks |
| CのMIDI 73がAのMIDI 50に重なる | 5.875秒 | 9024 ticks |
| C本体先頭、AのMIDI 50が停止 | 6.000秒 | 9216 ticks |
| C本体のMIDI 60 | 6.500秒 | 9984 ticks |

3本の48 kHz・16 bit・ステレオWAVで、各ピックアップの50 ms窓にAの持続音の基音も確認した。第3小節線に対応する3.375秒と3.875秒の窓ではAの持続音だけを検出した。通常幅の演奏SMFはPPQ 768で、ピックアップのNote Offは8352と9120 ticks。近い時刻にQuick Responseで要求したUIF-04-27と比べ、切替と本体音は1小節分の2.000秒後になった。Macの切替は原版の報告値より5 ms早い。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-29/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-29/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-29/reopen.wav) · [演奏SMF](../../local/evidence/ui-fidelity/UIF-04-29/main.mid) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-29/verification.json)

図26・27の操作と発音は現行Releaseで受入。Release CTest 145件成功。実音の録音・聴取と物理MIDIは未検証。次は図28のStop Immediately後の状態と先頭からの再演奏を照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-29/ctest-release.log) · [検証したReleaseとZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-29/release.sha256)
