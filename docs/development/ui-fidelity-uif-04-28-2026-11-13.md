# UIF-04-28 明示したBarline／Quick Responseの早い要求

## 原版と設定

O。SEG-10の図24・25と録音表の第7試行を確認した。図21と同じBarline／Quick Responseを明示し、Aの2.538秒に切替を要求すると、C本体は4.005秒から始まった。図24では第2小節内をAの位置線が進み、図25では第3小節線に残る。MIDI 67と73はそれぞれAの持続音に重なった。録音と保存物の生データはチェックアウトに含まれていない。[原版の図と録音表](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md#transition-options-での明示指定) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-28/original.sha256)

L。UIF-04-27と同じRelease、4/4、120 BPM、Repeat 0、Start 0のProjectを使った。Aの保存設定はImmediate／Quick Response、CはBarline／After Prepare Time。Transition OptionsではUse Segment’s Defaultを外し、Barline／Quick Responseを明示した。マーカーはオフ、Transition SegmentとPatternはNone。通常幅と別起動はクリック、900 ptでは境界をReturnで確定し、Timingの上矢印でQuick Responseへ選択とフォーカスを移した。3試行のPROと両SGPは入力とバイト一致し、`segh`はAが`0x20`、Cが`0x2420`だった。[設定と操作の記録](../../local/evidence/ui-fidelity/UIF-04-28/accessibility.json) · [保存物と収録のSHA-256](../../local/evidence/ui-fidelity/UIF-04-28/results.sha256)

## 待機と再演奏

1280 pt、900 pt、別起動でAの子窓を最大化して先頭再生し、Cの論理ノードを単クリックした。先頭再生のクリック要求から2.539秒後にTransitionのクリックを要求した。待機中にAの位置線は第2小節内を進み、Status Barに`Transition queued: C-Pickup`が出た。3試行とも同じ再生回の4.000秒でCへ切り替わり、Aの位置線は第3小節線の6144 ticksに残った。即時停止後も同じ位置で、Core Audio callbackピークは0。通常幅と別起動の位置線はx=926 px、900 ptではx=850 pxだった。[待機と切替の画面比較](../../local/evidence/ui-fidelity/UIF-04-28/transition-comparison.png) · [クリック要求時刻](../../local/evidence/ui-fidelity/UIF-04-28/click-timing.json)

| 事象 | Aの発音からの時刻 | 通常幅の演奏SMF |
| --- | ---: | ---: |
| CのMIDI 67がAのMIDI 50に重なる | 3.375秒 | 5184 ticks |
| CのMIDI 73がAのMIDI 50に重なる | 3.875秒 | 5952 ticks |
| C本体先頭、AのMIDI 50が停止 | 4.000秒 | 6144 ticks |
| C本体のMIDI 60 | 4.500秒 | 6912 ticks |

3本の48 kHz・16 bit・ステレオWAVで、両ピックアップの各50 ms窓にAの持続音の基音も確認した。通常幅の演奏SMFはPPQ 768で、ピックアップのNote Offは5280と6048 ticks。UIF-04-27よりクリック要求を0.936秒早めると、演奏SMFにMIDI 67のNote OnとNote Offが加わった。切替tick、位置線、本体音の開始時刻は前回の測定と一致した。Macの切替時刻は原版の報告値より5 ms早い。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-28/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-28/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-28/reopen.wav) · [演奏SMF](../../local/evidence/ui-fidelity/UIF-04-28/main.mid) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-28/verification.json)

図24・25の操作と発音は現行Releaseで受入。Release CTest 145件成功。実音の録音・聴取と物理MIDIは未検証。次は図26・27のBarline／After Prepare Timeの明示指定を照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-28/ctest-release.log) · [検証したReleaseとZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-28/release.sha256)
