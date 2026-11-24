# UIF-04-57 4枠が揃った後のMute／Solo

| 原版画像（O、1280×752 px） | 目視した状態 |
| --- | --- |
| `meter-59-stable-muted.jpg` | 1・3・4・11の4枠。1は沈み、4の番号に黄色。再生中でElapsed 4.060秒。 |
| `meter-60-stable-oboe-restored.jpg` | 同じ第1ボタンでMuteを解除し、1と4の番号に黄色。Elapsed 5.321秒。 |
| `meter-62-stable-fantasia-solo.jpg` | 第3ボタンの4をダブルクリック。1・3・11のラベルが淡色で、4の黄色は継続。Elapsed 6.677秒。 |
| `meter-63-stable-solo-cleared.jpg` | 同じ第3ボタンを再ダブルクリック。4枠とも黒いラベルへ復帰し、4の黄色は継続。Elapsed 7.992秒。 |

原版はBGNightの再演奏中に操作し、ボタンの位置は変わらなかった。この操作と同時に出力音声を収録した記録はない。[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#ミュートとソロ) · [原版4枚の操作部](../../local/evidence/ui-fidelity/UIF-04-57/original-toolbar.png)

L。macOS 15.6.1、Retina 2×のRelease。通常幅1280×828 pt（2560×1656 px）と、別プロセスの900×828 pt（1800×1656 px）で照合した。前ケースの合成Projectをもとに、Birdで11、Nightの最初の再生で1・3・4を登録した。Nightでは4を持続音、1と3を0.6秒間隔の反復音にし、MuteとSoloの解除後に次のNote Onを区別できるようにした。チャンネル名は試験用設定から読み込み、同じReleaseバイナリで両幅を操作した。[合成素材の生成元](../../local/evidence/ui-fidelity/UIF-04-57/fixture.cpp) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-57/release.sha256)

| 操作 | Macでの照合 |
| --- | --- |
| 1の単クリック | 両幅で第1ボタンのみ沈み、ラベルが白くなった。1のメーターは0、4の黄色と発音は継続。 |
| 1の再クリック | 枠と文字は有効表示に戻り、次のNote Onで1のメーターも復帰。通常幅はElapsed 7.157秒で解除、7.552秒で正のピークを観測。900 ptは2.592秒で解除、2.795秒で正のピークを観測。 |
| 4のダブルクリック | 第3ボタンの4のみ有効。1・3・11は白いラベルになり、診断のピークはすべて0。4のピークと出力は継続。 |
| 4の再ダブルクリック | 4枠が有効表示へ戻り、4は鳴り続けた。次のNote Onで1と3のメーターも復帰。900 ptでは、同じ4にフォーカスした状態のOption＋SpaceでもSoloと解除を確認。 |

両幅で、4枠の番号順と52 pt間隔を保持した。4操作を含むNightの再演奏は同一のTransport実行で、48 kHz／512 framesの診断上でElapsedとtickが単調に進んだ。画面は各状態の文字と黄色を照合し、Mute解除直後の通常幅の画像では1の次の発音を待っている状態も確認した。Macでは消音で終了した保持音は解除だけでは再開せず、次のNote Onから鳴る。原版の解除から発音復帰までの間隔は静止画から特定できない。[Macの4操作](../../local/evidence/ui-fidelity/UIF-04-57/macos-toolbar.png) · [通常幅のMute解除直後](../../local/evidence/ui-fidelity/UIF-04-57/main-mute-cleared.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-57/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-57/verification.txt)

UIF-04-55とUIF-04-56の実装で照合し、今回のコード変更なしで受入。PRO、SGP 2本、DLPは全バイト一致。Release CTest 145件成功。音響録音・聴取と物理MIDIは今回未検証。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-57/ctest-release.log)
