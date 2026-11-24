# UIF-04-24 切替先がBarline／After Prepare Timeの既定Transition

## 原版の観測と設定の保存

O。SEG-10の図12〜15と録音表の第3試行を目視した。原版ではC-PickupのBoundaryでQuick Responseをクリックし、下矢印でAfter Prepare Timeへフォーカスと選択を移した。図12・13では下側のラベルが見切れている。Cの`segh`は`0x2000`から`0x2400`に変わった。A-Primaryを再生し、3.483秒に既定のTransitionを要求すると、図14では第3小節内をAの位置線が進み、図15では第4小節線に残った。C本体の報告時刻は6.010秒。MIDI 67と73がそれぞれAのMIDI 50に重なった。[原版の記録](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md#保存済みの設定を使う切替) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-24/original.sha256)

L。UIF-04-23のProjectを複製し、AをImmediate／Quick Response、CをBarlineとした。CのQuick Responseをクリックして下矢印を押すと、After Prepare Timeがオンになり、アクセシビリティ上のフォーカスも移った。MacではAfter Prepare Timeのラベル全体が見える。Save Project後、Cの`segh`のTimingビット`0x0400`だけが変わり、`0x2020`から`0x2420`になった。AのSGPは入力と全バイト一致。PROの変更は子文書の参照日時。1280 pt、900 pt、別起動の3試行でPROと両SGPは互いにバイト一致した。[Timingの画面比較](../../local/evidence/ui-fidelity/UIF-04-24/timing-comparison.png) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-04-24/accessibility.json) · [保存値の独立検査](../../local/evidence/ui-fidelity/UIF-04-24/verification.json)

## 待機、切替、発音

L。TransportからのAfter Prepare Timeで、準備期限を過ぎた最初のGrid／Beat／Barlineを選ぶようにした。期限前の境界に対するピックアップは発音しない。I。準備時間は既存のSecondaryと同じ1秒を使い、1秒より長いピックアップがあるときはその長さまで延ばす。回帰試験では第3小節線を通過する間のAの継続、両ピックアップ、次の小節線での切替をサンプル位置で確認した。Immediateなどの準備付き切替は後続の範囲。[既存の準備時間の判断](reconstruction-gui-bookmarks-2026-11-12.md) · [再生側の実装](../../modules/engine/src/renderer.cpp) · [回帰試験](../../tests/transport_tests.cpp)

3試行とも4/4、120 BPM、Repeat 0、Start 0。Use Segment’s Defaultをオンにし、Transition SegmentとPatternはNone。Aの子窓を最大化して先頭再生し、Cの論理ノードを単クリックしてから、先頭再生のクリック要求の3.484〜3.485秒後にTransitionを要求した。4.960〜4.992秒の第3小節内ではAの再生と位置線が進み、MacのStatus Barは`Transition queued: C-Pickup`を表示した。Cの開始時にAの線は9216 ticksに留まり、即時停止後も同じ位置だった。通常幅と別起動の画像ではx=1118 px、900 ptではx=1004 px。停止後のCore Audio callbackピークは0。[待機と切替の画面比較](../../local/evidence/ui-fidelity/UIF-04-24/transition-comparison.png) · [クリック要求時刻](../../local/evidence/ui-fidelity/UIF-04-24/click-timing.json) · [通常幅のcallback記録](../../local/evidence/ui-fidelity/UIF-04-24/main-series.jsonl)

| 事象 | Aの発音からの時刻 | 通常幅の演奏SMF |
| --- | ---: | ---: |
| CのMIDI 67とAのMIDI 50が重なる | 5.375秒 | 8256 ticks |
| CのMIDI 73とAのMIDI 50が重なる | 5.875秒 | 9024 ticks |
| C本体先頭、AのMIDI 50が停止 | 6.000秒 | 9216 ticks |
| C本体のMIDI 60 | 6.500秒 | 9984 ticks |

3試行の48 kHz・16 bit・ステレオWAVで各ピックアップとAの持続音の基音を同じ50 ms窓に検出した。第3小節線に向けた早い2区間ではAの持続音だけを検出した。MacのC本体開始と原版の報告値には10 msの差がある。原版の録音と保存物の生データはチェックアウトに含まれていない。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-24/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-24/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-24/reopen.wav) · [演奏SMF](../../local/evidence/ui-fidelity/UIF-04-24/main.mid)

図12〜15の範囲を修正して受入。Release CTest 145件、core ASan／UBSan 144件成功。ZIP展開後の内容は検証したアプリと一致した。音響録音・聴取と物理MIDIは未検証。次は図16〜18で、保存済みのBarline／After Prepare Timeに対する試聴時のImmediate／Quick Responseの明示指定を扱う。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-24/ctest-release.log) · [core ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-24/ctest-core-asan.log) · [ReleaseとZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-24/release.sha256)
