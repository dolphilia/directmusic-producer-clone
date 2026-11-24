# UIF-04-55 Output Statusの初期一覧とレベル

| 原版画像（O、1280×752 px） | 目視した状態 |
| --- | --- |
| `meter-32-output-shown.jpg` | SSBirdとBGNightの再生後、Viewから初めてOutput Statusを表示。Transport Controlsの直下に赤いAll Notes Offと、1 Oboe、4 Fantasia、11 Ocarinaの順に約52 px幅の角形ボタンが並ぶ。長い名称は右端で切れ、停止中の番号背景に黄色はない。 |
| `meter-35-output-night-meters.jpg` | BGNightの再生中、1と4の番号付近に同時に黄色が出る。11の背景は灰色のまま。 |

[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#output-status-の一覧とメーター) · [原版2枚のツールバー](../../local/evidence/ui-fidelity/UIF-04-55/original-toolbar.png)

L。macOS 15.6.1、Retina 2×のRelease、親窓1280×828 ptと900×828 pt。合成ProjectのBirdでPChannel 11、Nightで4、次に1を発音させた。4と1は左右に振り、途中で消えた後に3だけを発音させる。各音は同じループ付きDLS PCM。原版画像と同じ名称は、既存のOutput Statusの改名設定として試験用ファイルに入れた。変更前は発音順の11・4・1で、100 pt間隔・96 pt幅のボタンが横に並び、黄色はラベルの背景まで伸びた。一覧があると赤いアイコンは表示されなかった。[合成素材の生成元](../../local/evidence/ui-fidelity/UIF-04-55/fixture.cpp) · [変更前の初回表示](../../local/evidence/ui-fidelity/UIF-04-55/before-first-show.jpg)

変更後は52 pt間隔・51×22 ptのボタンを番号順に置く。ボタンとMute／Soloの対象はPChannel番号で結び付け、途中で追加しても既存ボタンの対象が変わらない。文字は枠内で切り、アクセシビリティには名称全体を出す。黄色は番号の背景に描く。最初に表示する際、非表示中に蓄積されたピークを破棄し、以降の更新で現在の発音レベルを反映する。左端の赤いAll Notes Offを既存のPanicと同じ停止処理に接続した。[変更後の停止時と再生中](../../local/evidence/ui-fidelity/UIF-04-55/macos-toolbar.png)

| 操作 | 照合結果 |
| --- | --- |
| 非表示でBirdとNightを再生し、停止後にViewから表示 | 両幅で1・4・11、黄色なし。FantasiaとOcarinaは枠内で切れ、アクセシビリティには全名が出た。 |
| Nightを先頭から再生 | 両幅で1と4の黄色を同じ画面に確認し、11は灰色。48 kHz／512 framesのCore Audio callbackで1と4のピークが同時に正、11は0。 |
| 遅れて3を発音 | 通常幅で19.349秒、900 ptで19.296秒に初めて診断が拾い、1・3・4・11の順へ。900 ptで1のボタンによるMuteと解除、停止後の非表示と再表示も確認。 |
| 赤いAll Notes Offで停止 | 両幅で再生停止・出力ピーク0、4ボタンを保持。 |

Macの黄色はAudioPath入力前のPCMピークを元にしている。原版のメーターの換算式と、原版のチャンネル名の由来は今回の資料から未確定。Macの名前はOutput Statusの既存設定を参照する。右クリックによる一覧消去と、チャンネル名の編集結果を他の画面へ反映する操作は後続で扱う。音響録音と聴取は未実施。PRO、SGP 2本、DLPは全バイト一致。Release CTest 145件成功。初期一覧とレベル表示を修正して受入。[900 ptの同時発音](../../local/evidence/ui-fidelity/UIF-04-55/narrow-playing-both.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-55/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-55/verification.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-55/ctest-release.log)
