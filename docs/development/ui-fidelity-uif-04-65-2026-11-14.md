# UIF-04-65 Metronome Optionsの初期値と取消し

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `opt-06-metronome-dialog.jpg` | Beat OneはVelocity 117を選択、C 3 - Kick Drum 1。Other Beatsは100、C# 3 - Side Stick。PChannel 10、Count-In Bars 0、Record Only。 |
| `opt-07-metronome-note-list.jpg` | 現在のC 3を先頭に、B 2、A# 2、A 2などが打楽器名付きで降順。本文ではEscでリストだけが閉じた。 |
| `opt-11-all-playback-preview.jpg`、`opt-13-metronome-reopen.jpg` | 2小節・All Playbackの未確定状態と、Cancel後に開き直した0小節・Record Only。 |
| `opt-17-metronome-on.jpg` | 左クリックでボタンが沈み、Status Barに有効／無効と右クリック設定の案内を表示。 |

[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#メトロノームの設定と表示) · [原版の初期値](../../legacy/windows/docs/analysis/original-gui/figures/opt-06-metronome-dialog.jpg) · [原版のリスト](../../legacy/windows/docs/analysis/original-gui/figures/opt-07-metronome-note-list.jpg) · [原版のオン表示](../../legacy/windows/docs/analysis/original-gui/figures/opt-17-metronome-on.jpg)

L。macOS 15.6.1、Retina 2×、Releaseの1280×828 ptと900×828 ptで、UIF-04-64の合成ProjectのBirdを使用した。変更前は数値欄の文字が白い背景に埋もれ、スピンがなく、初期フォーカスはOKだった。原版に近い366×249 ptのダイアログに数値欄と上下スピン、見出し枠、ラジオを置き、初期フォーカスで117を全選択するようにした。音名の表示からMIDI番号を外し、Timelineと共通の打楽器名を使う。表示できる7行は選択音から降順に並び、MIDIノート0〜127はスクロールで選べる。[変更前の画面](../../local/evidence/ui-fidelity/UIF-04-65/before-dialog.jpg) · [原版とMacの比較](../../local/evidence/ui-fidelity/UIF-04-65/comparison.png)

両幅で右クリックから開き、117／100、Kick Drum 1／Side Stick、PChannel 10、0小節・Record Onlyを確認した。Beat OneのリストをEscで閉じるとダイアログと値を保持し、Note valueへフォーカスが戻った。スピンで2にしてAll Playbackを選び、Cancelから開き直すと0とRecord Onlyに戻った。左クリックでアイコンが押し込まれ、Status Barに原版と同じ案内が出た。Macではキーボードフォーカスでも案内を表示する。900 ptでは浮動ツールバーの右クリックから同じダイアログを開閉できた。[900 ptでの初期値](../../local/evidence/ui-fidelity/UIF-04-65/narrow-initial.jpg) · [900 ptの取消し後](../../local/evidence/ui-fidelity/UIF-04-65/narrow-reopen.jpg) · [Macのオン表示](../../local/evidence/ui-fidelity/UIF-04-65/main-on.jpg)

取消し後のBirdはカウントインなしで3.600秒まで再生し、48 kHzのCore Audio callbackでDLS出力53,280 framesを確認した。OKでBeat Oneの118／B 2 - Kick Drum 2、PChannel 11、1小節・Record Onlyを確定し、別起動でも同じ値を読み出した。PRO、SGP 2本、DLPは全バイト一致。Release CTest 145件成功。Macのタイトルバー、スクロールバーと文字の描画に原版との差が残る。クリック音単体の録音・聴取と物理MIDIは未検証。初期表示、リストのEsc、Cancel、押し込みと案内を修正して受入。[別起動の設定](../../local/evidence/ui-fidelity/UIF-04-65/reopen-commit.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-65/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-65/verification.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-65/ctest-release.log)
