# UIF-04-34 Secondaryの候補追加と2枠の割当

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-06-night-only-list.jpg` | BGNightを開いた後の枠1には `BGNight.sgp: BGNight` の1行。切り出しは150×15 px。 |
| O・`out-09-bird-list.jpg` | SSBirdも開いた後の枠2には `BGNight.sgp: BGNight`、`SSBird.sgp: SSBird` の順に2行。切り出しは150×28 px。 |
| O・`out-10-bird-slot2.jpg` | 枠1にBGNight、枠2にSSBird。両方の開始ボタンは緑で、枠2の文字にフォーカスがある。Primaryの別コンボはSSBird。 |

原版の親窓は1280×752 px。作業コピーがチェックアウトに含まれないため、UIF-04-33の合成Projectを複製し、Cue A／Cue BをBGNight／SSBirdに対応させた。原版の3枚からは、逆順に開いた場合の並びや割り当てを空にする操作は判別できない。[原版の記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#secondary-の表示候補選択) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-34/original.sha256)

L。変更前の候補一覧には先頭に `No secondary` が出ていた。候補のIDを1から振り、未割り当てをID 0として扱うことで、ドロップダウンには文書名だけを表示した。候補の行高をこのコンボだけ13 ptにした。Mac版で枠を空に戻せるよう、右クリックのClear assignmentと、フォーカス中のDelete／Backspaceを設けた。[候補と解除操作の実装](../../apps/desktop/src/appearance/SecondaryToolbar.cpp) · [変更前の一覧](../../local/evidence/ui-fidelity/UIF-04-34/before-second.jpg) · [原版と変更後の比較](../../local/evidence/ui-fidelity/UIF-04-34/comparison.png)

macOS 15.6.1のReleaseで、1280×828 ptと900×828 pt（Retina 2倍、画像2560×1656／1800×1656 px）を照合した。2枠とも空の状態からCue Aを開くと枠1の候補は1件。割り当て後にCue Bを開くと枠2にA、Bの順で2件となった。ポップアップの高さは1件で15 pt、2件で28 pt。Bを割り当てると枠2の文字に青いフォーカスが出て、両枠の開始ボタンは緑になった。通常幅でEscは枠2の空欄を保持し、解除操作はいずれも枠1を保持した。矢印とReturnでBを再割り当てでき、PrimaryをBからAに変えてもSecondaryのA・Bは維持された。[1候補](../../local/evidence/ui-fidelity/UIF-04-34/main-first.jpg) · [2候補](../../local/evidence/ui-fidelity/UIF-04-34/main-second.jpg) · [900 ptの両枠](../../local/evidence/ui-fidelity/UIF-04-34/narrow-assigned.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-34/ax.json)

900 ptで両枠を開始すると、Primaryは停止したまま、Core Audio callbackで枠1のCue Aと枠2のCue Bが同時に活動した。診断時は48 kHz、Secondaryの累積773,632サンプルフレーム、最終ブロックのピーク0.1524。別プロセスで以前のBookmark `Prepared Cues` を呼び戻し、PrimaryにHost、SecondaryにCue AとToolkitのChime Motifが復元されることも確認した。合成ProjectとBookmark入りコピーのPRO・参照ファイル計14点のSHA-256は一致。Release CTestは145件成功した。実音の録音・聴取は未実施。[Core Audio診断](../../local/evidence/ui-fidelity/UIF-04-34/narrow-playing-monitor.json) · [Bookmark復元](../../local/evidence/ui-fidelity/UIF-04-34/bookmark-recalled.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-34/ctest-release.log) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-34/release.sha256)

UIF-04-34を修正して受入。Floatボタンと割り当て解除の入口はMac版の差として記録した。次は枠1の開始ボタンの右クリックからSecondary Segment Audition Optionsを開き、初期表示と有効状態を照合する。
