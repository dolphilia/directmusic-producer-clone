# UIF-04-23 切替先だけがBarlineの既定Transition

## 原版と比較条件

O。SEG-10の図9〜11と録音表の第2試行を確認した。A-PrimaryはImmediate／Quick Response、C-PickupはBarline／Quick Response。Use Segment’s Defaultをオンにし、Aの3.478秒で切替を要求すると、C本体は4.005秒の第3小節頭から始まった。図11ではAの赤い位置線が第3小節線に残る。録音記録ではMIDI 73がAのMIDI 50と重なり、MIDI 67は検出されなかった。原版の保存物とWASAPI録音の生データはチェックアウトに含まれていない。[原版の図と録音表](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-23/original.sha256)

L。UIF-04-22の比較用Projectを複製した。両文書のBoundaryタブで設定を入れ替え、Save Projectで保存した。4/4、120 BPM、Repeat 0、Start 0。Transition SegmentとPatternはNone。SGPのRIFFを独立検査し、Aの `segh` は `0x2020` → `0x20`、Cは `0x20` → `0x2020`。既存の共通ビット `0x20` を保持し、他のSGPチャンク、音符、Band、GUIDは一致した。PROの変更は子文書の参照日時。1280 pt、900 pt、別起動の3試行でPROとSGPがバイト一致した。[Boundaryの比較](../../local/evidence/ui-fidelity/UIF-04-23/boundary-comparison.png) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-23/verification.json) · [保存物と収録のSHA-256](../../local/evidence/ui-fidelity/UIF-04-23/results.sha256)

## 実装と再演奏

L。Transportからの直接切替で、次の境界までに間に合うピックアップを切替元の音と重ねるようにした。切替先の初期Bandを使い、発音位置を過ぎた音は飛ばす。切替時は継続中のピックアップの音源状態を本体へ渡す。待機中の取消しではピックアップを解放する。回帰試験では切替線をまたぐ音の継続と、待機中の取消し後に元の音だけが続くことを確認した。I。対象はStart 0のGrid／Beat／Barlineによる直接切替。再生中の共有テンポ・共有拍子で境界までの時間が変動する間は、既存の境界判定に従って本体を切り替える。[再生側の実装](../../modules/engine/src/renderer.cpp) · [回帰試験](../../tests/transport_tests.cpp)

両子窓を開いてAを最大化し、Play From Startで再生した。Cの論理ノードを単クリックするとAの表示と再生が続き、Transportの選択がCになった。先頭再生のクリック要求から3.479秒でTransitionのクリックを要求した。3試行とも同じ再生回の4.000秒にC本体へ移った。Aの位置線は6144 ticksの第3小節線に残り、Stop Immediately後も通常幅・別起動でx=926 px、900 ptでx=850 pxだった。停止後のcallbackピークは0。[画面比較](../../local/evidence/ui-fidelity/UIF-04-23/transition-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-23/accessibility.json) · [クリック要求時刻](../../local/evidence/ui-fidelity/UIF-04-23/click-timing.json)

| 事象 | Aの発音からの時刻 | 演奏SMFのtick |
| --- | ---: | ---: |
| CのMIDI 67の予定位置 | 3.375秒、3試行とも検出なし | Note Onなし |
| CのMIDI 73がAのMIDI 50に重なる | 3.875秒 | 5952 |
| C本体先頭、AのMIDI 50が停止 | 4.000秒 | 6144 |
| C本体のMIDI 60 | 4.500秒 | 6912 |

3本の48 kHz・16 bit・ステレオWAVで、3.875秒からの50 ms窓にMIDI 50と73の基音が同時に現れた。MIDI 60は切替から24,000サンプル後に始まった。通常幅のPPQ 768の演奏SMFでは、AはPChannel 1のOrgan 1、CはPChannel 3のPiano 1。MIDI 73のNote Offは6048 ticks、MIDI 60のNote Offは7103 ticks。原版の報告値との差は切替先頭で5 msだった。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-23/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-23/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-23/reopen.wav) · [演奏SMF](../../local/evidence/ui-fidelity/UIF-04-23/main.mid)

図9〜11の範囲を修正して受入。Release CTest 145件、core ASan／UBSan 144件成功。ZIPの展開物は検証したアプリとファイル内容が一致した。Macの代替音源とCore Audio callbackの出力を確認した。実音の録音・聴取と物理MIDIは未実施。次は図12〜15で切替先のBarline／After Prepare Timeを扱う。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-23/ctest-release.log) · [core ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-23/ctest-core-asan.log) · [ReleaseとZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-23/release.sha256) · [変更ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-04-23/source.sha256)
