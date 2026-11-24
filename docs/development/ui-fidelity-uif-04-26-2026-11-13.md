# UIF-04-26 明示したImmediate／After Prepare Time

## 原版と設定

O。SEG-10の図19・20と録音表の第5試行を確認した。A-PrimaryはImmediate／Quick Response、C-PickupはBarline／After Prepare Timeで保存済み。Use Segment’s Defaultを外したTransition Optionsで、ImmediateのままTimingをAfter Prepare Timeに変えている。Aの3.455秒で切替を要求し、Cの本体は4.590秒に開始した。MIDI 67と73はそれぞれAの持続音と重なり、Aの位置線は第3小節内に残った。[原版の図と録音表](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md#transition-options-での明示指定) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-26/original.sha256)

L。UIF-04-25と同じ4/4、120 BPM、Repeat 0、Start 0のProjectを3組複製した。Transition SegmentとPatternはNone、マーカーはオフ。Immediate／Quick ResponseからTimingを切り替え、通常幅はクリック、900 ptではラジオにフォーカスして下矢印でAfter Prepare Timeを選んだ。OK後に設定画面を開き直し、選択を確認した。900 ptの初回はアクセシビリティ操作でQuick Responseにフォーカスが移らず、下矢印が境界をGridに変えたため比較から除外した。実際のラジオをクリックしてフォーカスを確認した再試行では、境界はImmediateのままAfter Prepare Timeへ選択とフォーカスが移った。3試行のPROと両SGPは入力とバイト一致し、`segh`はAが`0x20`、Cが`0x2420`のままだった。[設定の画面比較](../../local/evidence/ui-fidelity/UIF-04-26/options-comparison.png) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-04-26/accessibility.json) · [保存値の検査](../../local/evidence/ui-fidelity/UIF-04-26/verification.json)

## 待機と再演奏

L。Immediate／After Prepare Timeで切替を予約できるようにした。I。既存の準備時間と同じ1秒を採用し、ピックアップが長い場合は全体が入る長さを確保する。準備期限とピックアップは音声の出力フレームで管理し、Cの本体は期限のフレームで開始する。予約の反映が遅れた場合もピックアップに必要な時間を確保する。回帰試験で、2音の開始、切替をまたぐ音の継続、停止による予約解除を確認した。[準備時間の判断](reconstruction-gui-bookmarks-2026-11-12.md) · [再生側の実装](../../modules/engine/src/renderer.cpp) · [回帰試験](../../tests/transport_tests.cpp)

Aの子窓を最大化して先頭再生し、Cの論理ノードを単クリックした。先頭再生のクリック要求から3.455〜3.456秒後にTransitionを要求した。3試行とも第3小節線を越えてAが再生を続け、待機中はStatus Barに`Transition queued: C-Pickup`が表示された。Cの開始後と即時停止後に、Aの赤い位置線が切替位置に留まった。通常幅と別起動ではx=970 px、900 ptではx=884 px。停止後のCore Audio callbackピークは0だった。[待機と切替の画面比較](../../local/evidence/ui-fidelity/UIF-04-26/transition-comparison.png) · [クリック要求時刻](../../local/evidence/ui-fidelity/UIF-04-26/click-timing.json)

| 試行 | Aの発音からC本体先頭まで | Aの位置線 | CのMIDI 60の立ち上がり |
| --- | ---: | ---: | ---: |
| 1280 pt | 4.445秒 | 6828 ticks | 4.945秒 |
| 900 pt | 4.445秒 | 6828 ticks | 4.945秒 |
| 別起動 | 4.456秒 | 6844 ticks | 4.956秒 |

3本の48 kHz・16 bit・ステレオWAVで、切替の0.625秒前にMIDI 67、0.125秒前にMIDI 73がAのMIDI 50に重なった。通常幅の演奏SMFはPPQ 768。MIDI 67と73のNote Onは5868、6636 ticks。AのNote Offは6828 ticks、C本体のMIDI 60のNote Onは7596 ticks。Macの切替時刻は原版の報告値より0.134〜0.145秒早い。原版の生WAVがチェックアウトに含まれておらず、差の内訳は未確定。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-26/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-26/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-26/reopen.wav) · [演奏SMF](../../local/evidence/ui-fidelity/UIF-04-26/main.mid)

図19・20の操作と発音を修正して受入。Release CTest 145件、core ASan／UBSan 144件成功。ZIPの展開物と検証したアプリのファイル内容は一致した。実音の録音・聴取と物理MIDIは未検証。次は図21〜23のBarline／Quick Responseを遅い要求時刻で照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-26/ctest-release.log) · [core ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-26/ctest-core-asan.log) · [ReleaseとZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-26/release.sha256)
