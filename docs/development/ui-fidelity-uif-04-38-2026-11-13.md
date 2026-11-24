# UIF-04-38 Primaryの再生中にSecondary枠1を開始

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-21-primary-segment1.jpg` | 停止中のPrimaryはSegment1。最大化した子窓に4/4の格子と第3小節のWave。枠1はBGNight、枠2はSSBirdで、両方の開始ボタンは緑。 |
| O・`out-23-night-secondary.jpg` | PrimaryはSegment1のまま。枠1のコンボは灰色、開始ボタンは暗赤色の停止アイコンに変わる。枠2は緑。Primaryの位置線は第4小節内、Elapsedは7.008秒。 |

原版の2枚は1280×752 px。本文は枠1をBarlineで確定した後に開始したと記録している。要求時刻と発音開始フレームは資料から確定できない。[原版の開始・停止操作](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#primary-と-secondary-の開始停止) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-38/original.sha256)

L。比較用に4/4・120 BPM・20小節のHostを作り、Waveの2 Partのうち第1 Partの第3小節頭に0.5秒の440 Hz波形を置いた。Cue AとCue Bはそれぞれ24秒の220 Hz／660 Hz波形。原版のSegment1、BGNight、SSBirdに対応する合成素材で、FarmGameの音源とVariation構成は別物。Macの1280 ptと900 ptで、親窓内のHostを最大化し、枠1にCue A／Barline、枠2にCue B／Segment’s Defaultを割り当てた。[合成Projectの生成コード](../../local/evidence/ui-fidelity/UIF-04-38/fixture.cpp)

両幅で、停止中は両枠の候補と緑の開始アイコンを確認。Hostを先頭から再生して枠1を押すと、コンボが無効になり、待機中は時計アイコン、発音後は暗赤色の停止アイコンに切り替わった。枠2は選択と緑の開始アイコンを保持した。Hostの選択・最大化表示・位置線は継続し、Core Audioの同じ再生中にElapsedと位置tickが進み続けた。画像から抽出した赤い位置線の左端は、Primaryのみ→待機→発音中で通常幅299→334→851 pt、900 ptで299→333→639 pt。後者の発音中画面のElapsedは7.584秒。暗赤色の停止アイコンも両幅の画像で確認した。[原版とMacの画面比較](../../local/evidence/ui-fidelity/UIF-04-38/comparison.png) · [待機中](../../local/evidence/ui-fidelity/UIF-04-38/main-request.jpg) · [900 ptの発音中](../../local/evidence/ui-fidelity/UIF-04-38/narrow-playing.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-38/ax.json)

両幅の別プロセスで、待機中のSecondary発音フレームは0。Cue Aは48 kHzの96,000フレーム目（第2小節頭の2.000秒）で開始した。Cue Aが活動中に第3小節のPrimaryのWave 24,000フレームを確認し、枠2の再生インスタンスは出なかった。PROと参照ファイル計7点のSHA-256は一致。Release CTestは145件成功した。実音の録音・聴取は未実施。[画像と開始フレームの検査](../../local/evidence/ui-fidelity/UIF-04-38/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-38/ctest-release.log) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-38/release.sha256)

UIF-04-38を受入。製品コードの変更はない。Macは待機を独立表示しており、原版の待機中の外観は未観測。Float、追加のTransportボタン、Wave行の描画、Status Barの案内に外観・文言の差が残る。次は枠2を重ねて開始し、両枠の停止表示と操作案内を照合する。
