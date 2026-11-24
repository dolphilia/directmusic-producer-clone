# UIF-04-22 切替元だけがBarlineの既定Transition

## 原版の観測と比較条件

O。SEG-10の図7・8と録音表の第1試行を確認した。A-PrimaryはBarline／Quick Response、C-PickupはImmediate／Quick Response。Use Segment’s DefaultをオンにしてAの3.477秒付近で切替を要求すると、C本体の開始はAの3.730秒。Aの赤い位置線は第3小節の手前に残り、CのピックアップMIDI 67・73は検出されなかった。原版のSGPとWASAPI録音はチェックアウトに含まれていない。[原版の設定と録音表](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md#保存済みの設定を使う切替) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-22/original.sha256)

L。UIF-04-20の4/4・120 BPM・Repeat 0の素材を複製し、Aの論理ノードのBoundaryでBarlineを選んでProjectを保存した。CはImmediateのまま。両方でQuick Response、Start at next markerオフを確認し、Transition OptionsはUse Segment’s Defaultオン、Transition SegmentとPatternはNoneとした。通常幅1280 pt、900 pt、別起動で同じ保存物を開いた。[素材の照合](ui-fidelity-uif-04-20-2026-11-13.md) · [Boundaryの比較](../../local/evidence/ui-fidelity/UIF-04-22/boundary-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-22/accessibility.json)

SGPの `segh` の変更はAの `0x20` → `0x2020`。Cは `0x20`、両文書ともTimingビット0。原版の記録値はA `0x2000`、C `0x0`。Mac素材にあった共通ビット `0x20` を保持し、境界・Timingビットが原版の記録と一致することを確認した。音符・Band・GUIDは保持され、PROの差は子文書の参照日時。3試行のPROとSGPは互いにバイト一致した。[独立検査](../../local/evidence/ui-fidelity/UIF-04-22/verification.json) · [保存物と収録のSHA-256](../../local/evidence/ui-fidelity/UIF-04-22/results.sha256)

## 切替位置と発音

Play From Startのクリック要求から3.478秒後にTransitionのクリックを要求した。間にCの論理ノードを1回クリックし、Aの子窓を表示したままTransportをCに切り替えた。以下の時刻はAの発音を原点とする。切替後もAの位置線は同じtickに留まり、Stop Immediately後に無音を確認した。[切替後の画面比較](../../local/evidence/ui-fidelity/UIF-04-22/transition-comparison.png) · [クリック要求の相対時刻](../../local/evidence/ui-fidelity/UIF-04-22/click-timing.json)

| 試行 | C本体先頭 | Aの位置線 | CのMIDI 60の立ち上がり |
| --- | ---: | ---: | ---: |
| 通常幅 | 3.488秒 | 5358 ticks | 3.988秒 |
| 900 pt | 3.488秒 | 5358 ticks | 3.988秒 |
| 別起動 | 3.467秒 | 5325 ticks | 3.967秒 |

3試行ともCは第3小節線の4.000秒より前に始まった。48 kHz・16 bit・ステレオWAVでAのMIDI 50とCのMIDI 60の基音を確認した。ピックアップ2音の予定区間ではAの持続音が続き、切替からCのMIDI 60までは0.500秒間無音。通常幅の演奏SMFはPPQ 768で、AのMIDI 50のNote Offが5358 ticks、CのMIDI 60のNote Onが6126 ticks、ピックアップのNote Onは0件。WAV、SMF、画面の赤い線、Core Audio callbackの切替位置を照合した。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-22/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-22/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-22/reopen.wav) · [演奏SMF](../../local/evidence/ui-fidelity/UIF-04-22/main.mid)

原版よりC本体が約0.24〜0.26秒早く始まった。クリック処理時間と再生開始の基準が異なり、Windows側の生ログがないため、差の内訳は未確定。図7・8の境界の選択と発音を現行実装で受入。Release CTest 145件成功。今回のWAVはMacの代替音源による出力収録。実音の録音・聴取と物理MIDIは未実施。次は図9〜11の切替先だけがBarlineの試行を扱う。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-22/ctest-release.log) · [検証したReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-22/release.sha256)
