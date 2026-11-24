# GUI-04C Synth Statusの原版照合

2026-11-12（日本時間）。コミット `e48dba8d07ba373fe14b3741fbc44f5b54025c6b` の原版撮影を基に、Transport Controlsの下に並ぶCPU・Voicesの現在値、ピークと時刻、Memory Use、Latency、Resetを揃えた。[原版のSynth Status](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-21-show-synth.jpg) · [撮影条件と追試](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#synth-status-と表示の切替)

## Macでの計測

- CPUはcallbackの処理時間を実際のブロック時間で割った値。Voicesはブロック末尾のPrimary・Secondary・試聴等の有効voice数。ピーク時刻はデバイス起動からの出力フレームを秒に換算する。Resetは次のcallbackでそのブロックを起点にピークを更新し、デバイスの再構成でも計測を開始し直す。
- Memory Useは各レンダラーが読み込んだ再生プランのデコード済みDLS／Wave PCMと、WaveストリームのPCMキャッシュのバイト数。共有素材は同一レンダラー内で一度数える。読み込み済みの参照先を含み、待機中の更新や退役したプラン、他の処理のメモリは集計範囲外。計数はプランの準備側で行い、callbackは採用済みの値を公開する。
- Latencyは出力機器が報告したサンプル数の換算値。以前のBuffer表示はLatencyのツールチップに移した。Voiceのピークはブロックごとの値なので、同じブロック内で開始・終了した短音は含まれない場合がある。[音声計測](../../modules/engine/src/audio_player.cpp) · [再生プランのPCM集計](../../modules/engine/src/renderer.cpp)

## Releaseでの照合

実Core Audioで48 kHz、512 frames。PChannel 5と10に同じループ付きDLS Wave（4,800 samples）を割り当て、音高と左右のパンを変えた作業用Projectを使った。`View > Synth Status` を開き、先頭から再生して8秒後に第2音を重ね、即時停止、Reset、短い再演奏と停止を行った。

| 画面の状態 | Voicesの現在／ピーク | 結果 |
| --- | --- | --- |
| 初期停止 | 0／0 | Memory Use 18.8 KiB、Latency 170.7 ms |
| 単音 | 1／1 | 第1音の時刻を記録。callbackのDLS出力を確認 |
| 重奏 | 2／2 | 第2音でピーク時刻が8秒進んだ |
| 即時停止 | 0／2 | callback出力は0。ピークと時刻は保持 |
| Reset | 0／0 | 旧ピークを消去。CPUピークはReset後のcallbackから更新 |
| 再演奏と停止 | 1／1 → 0／1 | Reset後の新しい時刻でピークを更新。停止後の出力は0 |

診断値を別に読み、全状態のPCM集計が19,200 bytesで、48 kHzの8,192 samplesが170.7 msに対応することを確認した。Project・Segment・DLSのSHA-256は操作前後で一致。`transport_publication` では共有PCM、Stereo Waveへ切り替えたときの値、callbackでの確保・破棄が0件であることを照合した。Debug／ReleaseのCTestは各141件、core ASan／UBSanは140件成功。今回の演奏確認はCore Audio callbackで採取した。音響録音・聴取とPChannel別の操作は後続工程で確認する。[試験入力と計測](../../local/evidence/gui04c-synth/) · [検査結果](../../local/evidence/gui04c-synth/verified.json) · [次の受入](../plans/original-gui-fidelity-plan.md#補助表示と試聴設定の受入)
