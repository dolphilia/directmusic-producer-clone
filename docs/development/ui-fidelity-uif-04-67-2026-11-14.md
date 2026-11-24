# UIF-04-67 カウントイン中の停止とメトロノーム無効時の再生

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `opt-51-click-test-mid.jpg` | 待機中は赤い停止ボタンと先頭の位置線。Output StatusはAll Notes Offだけ。Elapsed 4.650秒、Offset 0。 |
| `opt-53-count-stop-before-entry.jpg`、`opt-54-still-stopped-after-count.jpg` | 即時停止で緑の開始ボタンに戻る。先頭の位置線、Elapsed 4.650秒、Offset −1.125秒を予定時刻後も保持。 |
| `opt-57-disabled-first.jpg` | メトロノーム無効、2小節・All Playbackのまま通常試聴すると、先頭から進みElapsed 1.721秒、Offset 1.434秒。 |
| `opt-63-restore-record-only.jpg` | Count-In Bars 0、Record Onlyに復元。 |

[原版の停止と無効化](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#midi-と出力表示の照合) · [原版の待機中画面](../../legacy/windows/docs/analysis/original-gui/figures/opt-51-click-test-mid.jpg) · [原版の停止後画面](../../legacy/windows/docs/analysis/original-gui/figures/opt-54-still-stopped-after-count.jpg)

L。macOS 15.6.1、Retina 2×、Releaseの1280×828 ptと900×828 ptで、前回と同じ4/4・100 BPM・20小節の合成Segment1を使用した。変更前は待機中にPChannel 10が追加され、即時停止後のOffsetは0だった。メトロノームをオフにした次の通常試聴にも待機が入った。[合成素材の生成元](../../local/evidence/ui-fidelity/UIF-04-66/fixture.cpp) · [変更前の無効時の開始](../../local/evidence/ui-fidelity/UIF-04-67/before-off-start.jpg)

先行クリックは指定PChannelのAudioPathへ送ったまま、Output Statusの一覧とレベルへの登録から外した。本編中のメトロノームは従来通りメーターに反映する。即時停止時に音声レンダラーが保持したカウントインの残り時間を負のOffsetに表示する。これは原版の負値の観測に基づくMac側の解釈（I）。原版内部での算出方法は資料から確定できない。保存する設定値は保持し、メトロノーム無効時に開始する再生にはカウントインを適用しないようにした。[Output Statusの比較](../../local/evidence/ui-fidelity/UIF-04-67/output-comparison.png) · [時刻欄の比較](../../local/evidence/ui-fidelity/UIF-04-67/timing-comparison.png)

両幅で一覧を消去してから再生した。待機中にOutput StatusはAll Notes Offだけを表示し、48 kHzのCore Audio callbackでは先行クリックの非無音出力と、Wave未開始を確認した。即時停止時のOffsetは通常幅で−1.248秒、狭幅で−1.269秒。編集位置と本編tickは0のまま、予定の4.800秒を過ぎても本編は始まらず、負のOffsetを保持した。開始前のElapsedが0の試行なのでMacの停止後も0。原版の4.650秒は直前の別演奏の値。停止時刻の差は比較記録に残す。[通常幅の停止直後](../../local/evidence/ui-fidelity/UIF-04-67/main-stop.jpg) · [予定時刻後](../../local/evidence/ui-fidelity/UIF-04-67/main-still.jpg) · [900 ptの停止直後](../../local/evidence/ui-fidelity/UIF-04-67/narrow-stop.jpg)

左クリックで無効にしても2小節・All Playbackを保持した。再生は最初のcallback診断ですでに本編へ進み、Waveが本編4.800秒で鳴ったときにPChannel 1だけが登録された。0小節・Record Onlyへ戻して通常終了し、別プロセスで無効状態と設定を確認した。Projectと素材のSHA-256は一致。Release CTest 145件、core ASan／UBSan 144件成功。実音の録音・聴取と物理MIDIは未検証。出力一覧、途中停止と無効時の再生を修正して受入。SMFの時刻は次のケースで扱う。[無効時の通常再生](../../local/evidence/ui-fidelity/UIF-04-67/main-off-start.jpg) · [別起動の設定](../../local/evidence/ui-fidelity/UIF-04-67/reopen-restored.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-67/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-67/verification.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-67/ctest-release.log) · [ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-67/ctest-core-asan.log)
