# UIF-08-30　Farm Demoで再開したNightをAll Stopで止める

原版の図25・26を目視し、Farm Demo実機資料は累計28/39点。macOS Releaseの1280／900 ptで、再開したNightにAll Stopを1回実行した。演奏の停止と選択の保持、AudioPathの余韻が減衰した後の無音を照合し、Script Designer経由の停止を修正して受け入れた。[照合結果](../../local/evidence/ui-fidelity/UIF-08-30/verification.json)

## 原版の観測

O。図25・26は464×285 pxのFarm Demo専用窓で、再開したNightの演奏中にAll Stopを押した後と、時間をおいた後を記録する。2枚ともポインターはAll Stop上にあり、赤いボタンと緑のNightが残る。本文は停止後の短い余韻と、操作完了から1.8〜4.8秒の左右無音を記録する。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とバイト一致した。[図25](../../legacy/windows/docs/analysis/original-gui/figures/farm-25-allstop-during-night.jpg) · [図26](../../legacy/windows/docs/analysis/original-gui/figures/farm-26-allstop-later.jpg) · [原版の停止後の録音記録](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#end-と停止後の音) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-08-30/reference/windows-reference.sha256)

## Scriptによる停止と余韻

D・I・L。配布版 `dmAllStop` は、Nightの再開時にセットされた `PlayFlag=1` を使って引数なしの `BGNight.stop` を呼ぶ。修正前の通常幅では `Stop BGNight` が実行され、演奏時計が止まったフレームからWAVは無音だった。本体を再生中のScript Segmentを指定して止める場合に、発音とイベント進行を即時停止し、すでにAudioPathに入った信号を減衰させるよう変更した。余韻の長さは演奏時のAudioPathと停止時の信号で決まる。合成入力の回帰では、停止後に新たなDLSサンプル処理が増えず自然終了時と同じAudioPathの減衰が得られること、Panicで残った余韻を止められること、通常のTransport Stopで無音になることを確認した。[修正前のWAV](../../local/evidence/ui-fidelity/UIF-08-30/baseline/wide-night-all-stop.wav) · [停止処理](../../modules/engine/src/renderer.cpp) · [AudioPathの回帰試験](../../tests/transport_tests.cpp)

## 両幅での停止とPCM

L。配布Projectを別プロセスで開き、Night → Predawn → Dawn → End → 約8.8秒後にNight再開 → All Stopを実行した。再開後のIntroからNight本体へ進み、本体の約0.955／0.917秒で停止。直後は演奏時計が止まり、ステータスは `No primary`、Routine一覧は `dmAllStop` の選択を保持した。クリック完了から約5.1秒後にも両方の表示が続き、発音は消えていた。Message Windowに `dmAllStop — Stop BGNight` が各1件残った。[1280 ptの停止直後](../../local/evidence/ui-fidelity/UIF-08-30/wide-stop-first.jpg) · [900 ptの停止後](../../local/evidence/ui-fidelity/UIF-08-30/narrow-stop-late.jpg) · [900 ptの実行履歴](../../local/evidence/ui-fidelity/UIF-08-30/narrow-messages.txt)

L・D。48 kHz／16-bitステレオWAVでは、再開したNightの停止直前までのPCMが前ケースの停止しない実機WAVとバイト一致し、同じ素材を止めずにオフライン演奏した対照との差は左右とも最大1 LSBだった。停止後に残ったPCMは1280 ptで63,888フレーム（1.331秒）、900 ptで62,792フレーム（1.308秒）。Core Audioで演奏時計が停止した時点を基準に1.8〜4.8秒を切り出すと左右ともゼロで、同じ時刻の停止しない対照には両幅で発音があった。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-30/wide-night-all-stop.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-30/narrow-night-all-stop.wav) · [前ケースの実機対照](ui-fidelity-uif-08-29-2026-11-19.md#再開区間のpcm) · [独立PCM照合](../../local/evidence/ui-fidelity/UIF-08-30/verify.py)

両プロセスは通常終了し、各21入力ファイルのSHA-256と更新時刻を保持。Debug／ReleaseのCTestは各147件成功。原版専用窓の押下表示、余韻の正確な長さとWindows録音との直接比較、スピーカー出力の録音・聴取は保留。次は図05の背景なしでのEndを照合する。[Debug CTest](../../local/evidence/ui-fidelity/UIF-08-30/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-30/ctest-release.log) · [計画書](../plans/macos-original-gui-refinement-plan.md)
