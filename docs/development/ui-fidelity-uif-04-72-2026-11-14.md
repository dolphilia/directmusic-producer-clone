# UIF-04-72 Adjust Latencyの既定値とAudioPath切替

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `opt-94-set-to-default.jpg`、`opt-97-latency-confirmed.jpg` | Set to Defaultで55 msに戻り、ダイアログは開いたまま。65 msを確定して開き直すと65 ms、Persistはオフ。 |
| `opt-99-audiopath-choices.jpg`、`opt-100-mono-selected.jpg`、`opt-101-mono-latency.jpg` | リストはNo Default Audiopath、Standard 3D (Dry)、Standard Mono、Standard Stereo、Standard Stereo & Reverb。Monoへ切り替えると55 ms、Persistオフ。 |
| `opt-103-persist-enabled.jpg`、`opt-107-persist-readback.jpg` | Monoで65 msとPersistを設定。Stereo & Reverbへ切り替えて開くと65 msとチェックを保持。 |
| `opt-109-persist-restore-off.jpg`、`opt-113-no-default-performance.jpg` | 55 ms・Persistオフへ復元。No Default Audiopathでも設定を開ける。 |

[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#adjust-latency-と-audiopath-の切替) · [原版の遅延欄](../../local/evidence/ui-fidelity/UIF-04-72/original-latency.png) · [AudioPath選択](../../local/evidence/ui-fidelity/UIF-04-72/original-path.png)

変更前のMac版は10 msを確定してMonoへ切り替えても10 msを表示し、Persistの選択欄がなかった。Persist to all AudiopathsをAdjust Latencyに追加した。オフで別の既定AudioPathを選ぶと、その時点でオフセットが既定に戻る。オンで切り替えると値を保持する。以前の設定にPersist属性がない場合はオフとして読む。No Default Audiopathでも設定画面を開ける。[変更前のMono](../../local/evidence/ui-fidelity/UIF-04-72/before-mono.jpg) · [変更後の比較](../../local/evidence/ui-fidelity/UIF-04-72/macos-latency.png) · [画面と設定保存](../../apps/desktop/src/appearance/TransportOptions.cpp) · [AudioPathの切替](../../apps/desktop/src/Main.cpp)

原版の既定は55 ms。旧Windows実装資料ではDirectMusicポートのWriteLatencyを調整している。Mac版では外部MIDIの送出時刻に加える符号付きオフセットを設定し、Set to Defaultで0 msに戻す。Core Audio output latencyは機器が報告するサンプル数をレートで換算する。検証機の表示は全条件で1346 samples／48 kHzの28.0 msだった。Mac側の0 msと原版の55 msの対応は、それぞれの既定に戻る操作の近似（I）。[旧Windows実装の調査](../../legacy/windows/docs/analysis/ui-performance-options-2026-10-10.md) · [MacのMIDI送出](../../modules/engine/src/midi_devices.cpp)

| macOS 15.6.1のRelease | 確認結果 |
| --- | --- |
| 1280×828 pt | 10 msからSet to Defaultで0 msに戻り、画面は開いたまま。10 msをOKで確定して読み戻した。Stereo & ReverbからMonoへ切り替えるとPersistオフで0 ms。Monoで10 msとPersistオンを確定するとStereo & Reverbでも保持した。0 ms・オフへ戻し、No Default Audiopathからも設定を開けた。 |
| 900×828 ptと別起動 | 10 ms・オンへの編集中にEscを押すと0 ms・オフを復元。65 ms・オンを確定するとMonoと別起動で保持し、No Default Audiopathでも65 msを表示した。Persistだけをオフにすると現在のMonoでは65 msを保持し、次のStereo & Reverbへの切替で0 msに戻った。 |
| 仮想Core MIDI Thru | 各条件でNote On／Offを7組ずつ照合。送信要求から受信までの中央値は初期0 msで40.2 ms、Monoで65 msを保持中は106.1 ms、切替で0 msへ戻した後は42.7 ms。要求から仮想受信までの計測には入力処理とCore Audio callbackの待ちを含む。 |

9枚を照合し、既定復帰、PersistとAudioPath切替、設定の復元を修正して受入。素材2本のSHA-256は一致。Release CTest 145件、core ASan／UBSan 144件、Core MIDI probe 22段階が成功した。物理MIDIと実音の録音・聴取は未検証。[No Default Audiopath](../../local/evidence/ui-fidelity/UIF-04-72/main-no-path.jpg) · [900 ptでの65 ms](../../local/evidence/ui-fidelity/UIF-04-72/narrow-mono-retained.jpg) · [別起動のMono](../../local/evidence/ui-fidelity/UIF-04-72/reopen-mono.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-72/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-72/verification.json) · [Core MIDI probe](../../local/evidence/ui-fidelity/UIF-04-72/core-midi/report.json)
