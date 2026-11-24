# UIF-04-58 All Notes Offと一覧の消去

| 原版画像（O、1280×752 px） | 目視した状態 |
| --- | --- |
| `meter-64-all-notes-off.jpg` | 赤いアイコンの左クリック後。Transportは停止、Elapsed 8.448秒。1・3・4・11の4枠と赤いアイコンが残り、黄色はない。Status Barには両クリックの案内。 |
| `meter-68-remove-status-buttons.jpg` | 右クリック後。ツールバーがアイコン1個分まで縮み、赤いアイコンだけが残る。停止表示、Elapsed 17.779秒。前の図とは別の時点。 |

本文には左クリック直後と次の撮影で8.448秒を保持したとある。右クリックの図に表示された17.779秒は別の観測値で、消去前後を同時点で記録した資料は今回の2枚にない。[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#all-notes-off-と一覧の消去) · [原版2枚のツールバー](../../local/evidence/ui-fidelity/UIF-04-58/original-toolbar.png)

L。macOS 15.6.1、Retina 2×のRelease。通常幅1280×828 pt（2560×1656 px）と、別プロセスの900×828 pt（1800×1656 px）で照合。前ケースの合成Projectを複製し、BirdとNightで4枠を登録した後、Nightを先頭から再演奏した。変更前は左クリックで停止して4枠を保持できた。右クリックでも4枠が残り、アイコンの案内は左クリック分だけだった。[入力の生成元](../../local/evidence/ui-fidelity/UIF-04-57/fixture.cpp) · [変更前の右クリック後](../../local/evidence/ui-fidelity/UIF-04-58/before-right.jpg)

赤いアイコンのクリック範囲を原版に近い51×22 ptにした。左クリックは既存のPanicを呼び出し、保持していたメーターのピーク表示を消す。右クリックはオーディオコールバックと同期して一覧の計測状態を消去し、ツールバーをアイコン1個分まで縮める。設定に保存された名称は再登録時に読み直す。Status Barに原版の案内文を表示し、Macではキーボードフォーカス中にも表示する。フォーカス中のDelete／Backspaceで一覧を消せるようにした。[変更後のツールバー](../../local/evidence/ui-fidelity/UIF-04-58/macos-toolbar.png)

| 操作 | Macでの照合 |
| --- | --- |
| Night再生中に左クリック | 両幅で4枠を保持。停止位置は通常幅1.163秒、900 ptで1.173秒。48 kHz／512 framesのCore Audio診断で発音数、出力ピーク、全メーターが0。 |
| 停止中に右クリック | 両幅で赤いアイコンだけになり、Elapsed、Offset、tickは左クリック直後の値を保持。通常幅では空の状態でもう一度右クリックし、空のまま保持。 |
| Birdを選び、発音させる | 選択時は空のまま。再生中に11 Ocarinaだけが再登録され、正のピークを確認。900 ptでは自然終了後にアイコンをフォーカスしてBackspaceでも消去。 |

Macでは一覧を消すと、その枠に付いた一時的なMute／Soloも解除される。原版の2枚は停止中に一覧を消す場面で、Mute／Soloを設定したまま消去した結果や再生中の右クリックは未観測。既存の`transport_mutes`に、消去後のMute／Soloと直接・ハッシュの両方の番号が再登録される検証を追加した。PRO、SGP 2本、DLPは全バイト一致。Release CTest 145件成功。音響録音・聴取と物理MIDIは今回未検証。停止と一覧消去を修正して受入。[900 ptの消去後](../../local/evidence/ui-fidelity/UIF-04-58/narrow-right.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-58/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-58/verification.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-58/ctest-release.log)
