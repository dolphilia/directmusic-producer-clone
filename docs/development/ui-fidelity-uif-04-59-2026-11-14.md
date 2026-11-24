# UIF-04-59 一覧消去後の再登録とView切替

| 原版画像（O、1280×752 px） | 目視した状態 |
| --- | --- |
| `meter-69-bird-only-ready.jpg` | 停止中のSSBirdを選択。赤いAll Notes Offだけが残り、Offsetは0。 |
| `meter-70-bird-only-output.jpg` | Elapsed 1.378秒で再生中。11 Ocarinaが唯一の枠で、番号付近に黄色。 |
| `meter-71-bird-level.jpg` | 同じ再生中の2.231秒。11の枠が残り、黄色が消える。 |
| `meter-72-bird-output-end.jpg` | 自然終了。Elapsed 3.608秒、Offset 0。11の枠を保持。 |
| `meter-74-output-hidden.jpg` | ViewでOutput Statusを隠し、TreeとTimelineの上端が約30 px上がる。 |
| `meter-76-output-preserved.jpg` | 再表示すると11の枠が戻る。Elapsed 3.608秒、Offset 0、Timelineは先頭のまま。 |

[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#all-notes-off-と一覧の消去) · [原版6枚の操作部](../../local/evidence/ui-fidelity/UIF-04-59/original-toolbar.png)

L。macOS 15.6.1、Retina 2×のRelease。1280×828 pt（2560×1656 px）と、別プロセスの900×828 pt（1800×1656 px）で比較した。前ケースと同じReleaseを用いた。合成のBirdを100 BPM、3.600秒にし、PChannel 11の単音を序盤から鳴らし、後半に休止区間を設けた。名前のOcarinaは試験用設定から読み込んだ。合成素材の発音内容と拍子は画面に写る原版のSSBirdと異なる。[入力の生成元](../../local/evidence/ui-fidelity/UIF-04-59/fixture.cpp) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-59/release.sha256)

| 操作 | 両幅での照合 |
| --- | --- |
| BirdとNightで4枠を登録し、停止中に一覧消去。Birdを選択 | 1・3・4・11を消去。Birdを開いて選択した時点では赤いアイコンだけが残り、Offsetは0。 |
| Birdを先頭から再生 | 11だけが登録され黄色に点灯。48 kHz／512 framesのCore Audio診断で、通常幅0.203秒、900 ptで0.213秒に最初の正のメーター値と1声を観測。 |
| 同じ再生中の消灯 | 両幅とも1.824秒に11のメーターと発音数が0になった。画面でも約2.3秒の再生中に11の枠があり、黄色は消えていた。AudioPathの残響でcallback出力の微小なピークはその後も減衰。 |
| 自然終了、Viewで非表示と再表示 | Elapsed 3.600秒、Offset 0で停止し、Timelineは先頭へ。隠すとTreeとTimelineの上端が30 pt上がり、再表示で元の位置と11の枠が戻った。再生回数、終了tick 4608、編集位置0とスクロール位置0を保持。 |

画面の黄色をピクセル検査し、再生中の点灯と消灯をCore Audio診断に突き合わせた。非表示と再表示は同じ自然終了の後に行い、再演奏はなかった。PRO、SGP 2本、DLPは全バイト一致。Release CTest 145件成功。既存実装で6状態を照合して受入。音響録音・聴取と物理MIDIは今回未検証。[通常幅の6状態](../../local/evidence/ui-fidelity/UIF-04-59/main-toolbar.png) · [900 ptの6状態](../../local/evidence/ui-fidelity/UIF-04-59/narrow-toolbar.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-59/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-59/verification.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-59/ctest-release.log)
