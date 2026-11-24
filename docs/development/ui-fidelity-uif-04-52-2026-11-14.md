# UIF-04-52 Synth Statusの現在値とピーク

| 原版画像（O、1280×752 px） | CPUとVoicesの表示 |
| --- | --- |
| `meter-17-synth-bird-idle.jpg` | 表示直後のCPU欄は空。Voices 0、Peak 0、時刻0。 |
| `meter-20-bird-playing-later.jpg` | SSBird再生中。Voices 1、Peak 1、時刻1.823秒。 |
| `meter-21-bird-ended.jpg` | 自然終了後にVoices 0。Peak 1と1.823秒は保持。 |
| `meter-23-night-playing.jpg` | BGNightの演奏に切り替えるとVoices 2、Peak 2。時刻は新しい演奏の0.581秒。 |
| `meter-24-night-playing-later.jpg` | Voices 6、Peak 6、時刻2.575秒。 |

5枚でMemory Useは3166K、Latencyは110、118、118、114、112 ms。原版のVoicesピークの時刻は、別文書で高いピークが出ると1.823秒から0.581秒へ戻った。撮影値から演奏ごとの経過時刻と判断した。CPUピークの時刻は後続の撮影を含めて挙動を判定する。[原版の値と操作](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#synth-status-の表示と値) · [原版5枚のツールバー](../../local/evidence/ui-fidelity/UIF-04-52/original-toolbar.png)

L。macOS 15.6.1、Retina 2×、Release、1280×828 ptと900×828 pt。UIF-04-51と同じ方式でDLSの共有サイン波を使い、Birdは100 BPMで1声、Nightは100 BPMで2声から6声へ増える合成素材にした。発音の開始は2330、742、3296 tick。変更前は自然終了後にピークを保持したが、Voicesの時刻はデバイス起動から計測され、Birdの初回は11.317秒だった。[素材の生成元](../../local/evidence/ui-fidelity/UIF-04-52/fixture.cpp) · [変更前のBird終了時](../../local/evidence/ui-fidelity/UIF-04-52/before-bird-ended.jpg)

VoicesはPrimary演奏時の経過時刻を使うよう変更した。現在値の計数は既存のcallback末尾の合計を使い、ピークを上回ったcallbackで時刻を更新する。Primaryの余韻は最後の演奏時刻、独立したSecondaryや試聴はデバイス時刻を使う実装とした。このケースで検証した時刻はPrimaryの通常再生。CPU欄は初回表示前に消去し、数値を受け取ると原版に沿う `00.0%` 形式で表示する。原版の空欄の継続時間は不明で、Macでは次の画面更新で値が入る。今回のMacの静止画は更新後を採取した。CPUピークはデバイス起動からの時刻、Memory UseとLatencyはMac側の計数と単位を使用する。[Macの現在値とピーク](../../local/evidence/ui-fidelity/UIF-04-52/macos-toolbar.jpg)

| 合成素材の状態 | Macの現在値／ピーク | Macのピーク時刻 |
| --- | --- | --- |
| 再生前 | 0／0 | 0.000秒 |
| Bird発音中 | 1／1 | 1.824秒 |
| Bird自然終了 | 0／1 | 1.824秒 |
| Nightの先行2声 | 2／2 | 0.587秒 |
| Nightの重奏 | 6／6 | 2.581秒 |
| Night自然終了 | 0／6 | 2.581秒 |
| Bird再演奏 | 1／6 | 2.581秒 |

両幅で同じ更新順を確認し、48 kHz・512 framesのCore Audio callbackで3つの更新時刻が各発音開始から1ブロック以内にあることを照合した。Birdは3.600秒、Nightは4.800秒で自然終了。通常幅のBird再演奏でも6声のピークと時刻を保持した。入力のPRO、SGP 2本、DLPは全バイト一致。Release CTestは145件成功。UIF-04-52は修正して受入。原版との差には素材、callbackの粒度、音声デバイスの違いがある。即時停止後の余韻とResetは後続で扱う。[画面の記録](../../local/evidence/ui-fidelity/UIF-04-52/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-52/verification.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-52/ctest-release.log)
