# UIF-04-56 Output Statusの追加と初回のMute／Solo

| 原版画像（O、1280×752 px） | 目視した状態 |
| --- | --- |
| `meter-37-output-muted-later.jpg` | 1・4・11の3枠。1は沈んだ枠で、4の番号には黄色。Transportは再生中、Elapsed 3.510秒。 |
| `meter-39-output-fantasia-solo.jpg` | 1・3・4・11。3の枠は第2位置に入り、4と11は右へ約52 px移動。4だけが黒いラベルと黄色を保持し、他の枠は淡色。Elapsed 6.194秒。 |
| `meter-43-output-stopped.jpg` | 停止表示、Elapsed 7.895秒。4枠が残り、3のみ黒いラベル。他は淡色で、黄色はない。 |
| `meter-44-clear-pizz-solo.jpg` | 停止中に同じ3を再ダブルクリックした後。全枠が黒いラベルに戻り、Elapsedは7.895秒のまま。 |

原版本文では、3の挿入をまたいで第2ボタンを操作した。資料は画面とTransportの観測で、演奏中のMute／Soloと同時に音声を収録した記録はない。[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#output-status-の一覧とメーター) · [原版4枚の操作部](../../local/evidence/ui-fidelity/UIF-04-56/original-toolbar.png)

L。macOS 15.6.1、Retina 2×のRelease。1280×828 pt（2560×1656 px）と、別プロセスの900×828 pt（1800×1656 px）で、前ケースから延長した合成素材を再生。Birdで11を登録し、Nightでは4と1を先に鳴らし、14.400秒で3のNote Onを送る。チャンネル名は試験用設定に登録し、素材のDLS PCMは48 kHz。変更前は4のSolo中に3のNote Onを通過しても3の枠が出なかった。[合成素材の生成元](../../local/evidence/ui-fidelity/UIF-04-56/fixture.cpp) · [変更前の枠](../../local/evidence/ui-fidelity/UIF-04-56/before-active-solo.jpg)

消音されるNote Onでもチャンネルを記録し、レベルと実際の発音は消音したままにした。ダブルクリックは各ボタンで最初のクリックを受け取った場合に判定する。ボタンが挿入で移動し、同じ画面座標で別のボタンがクリックを受けても、先のクリックをそのボタンの操作には使わない。表示は沈んだ枠、明るい灰色の面と白いラベル、ポインタ下の淡い青を反映し、Solo時は有効な枠として描画する。52 pt間隔とキーボードフォーカスの点線を使用した。[変更後の操作部](../../local/evidence/ui-fidelity/UIF-04-56/macos-toolbar.png)

| 操作 | Macでの照合 |
| --- | --- |
| 1を単クリック | 両幅で1のメーターが消え、4は黄色のまま。再生を続け、Core Audio callbackで1のピーク0と4の正のピークを同時に確認。 |
| 第2位置で4をSoloにして、3のNote Onを通過 | 通常幅では14.443秒に診断で3を初検出。1・3・4・11へ移り、4の黄色と発音は継続。3は白いラベルでレベル0。900 ptではSolo前に3の追加を確認し、14.453秒に3と4の両方が発音した。 |
| 4があった第2位置をダブルクリック | 両幅で3がSoloになり、4のピークは0。900 ptでは3の保持音が続いた。通常幅では3のNote Onが既に消音されていたため、その音の途中からは発音しなかった。 |
| 即時停止、3を再ダブルクリック | 停止位置は通常幅23.851秒、900 ptで24.352秒。両幅で4枠と3のSoloを保持し、出力ピークは0。再ダブルクリックでSoloが解除され、1の手動Muteは保持。1を単クリックして全枠を有効に戻した。停止位置は一定。 |
| キーボードと再演奏 | 通常幅で3にフォーカスしてOption＋SpaceでSolo。先頭から再演奏し、他のチャンネルは消音状態を保持。 |

MacはSoloの解除時にそれ以前の手動Muteを復元する。原版の最終画像は全枠が有効で、最終操作直前の1の手動Mute設定は資料から確定できない。合成素材の発音時刻と音色は原版のBGNightと異なる。音響録音・聴取と物理MIDIは今回未検証。PRO、SGP 2本、DLPは全バイト一致。既存の`transport_mutes`にSolo中の未登録チャンネルとその無音の検証を追加し、Release CTest 145件成功。追加位置とMute／Soloを修正して受入。[900 ptの停止時](../../local/evidence/ui-fidelity/UIF-04-56/narrow-stopped-solo.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-56/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-56/verification.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-56/ctest-release.log)
