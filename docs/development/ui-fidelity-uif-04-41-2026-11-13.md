# UIF-04-41 Primaryの通常停止とSecondary設定の保持

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-28-stop-primary-and-secondary.jpg`（1280×752 px） | PrimaryとSecondary枠1の開始アイコンが緑。枠1のコンボには割り当て済みのBGNightが表示される。赤い位置線は第20小節内で止まり、Elapsedは38.916秒、Offsetは38.872秒。枠2も開始可能。 |
| O・`out-30-verify-slot1-option.jpg`（448×240 px） | 枠1の設定を再表示してもPerformance BoundaryはBarline。Align Optionsは無効で、Quick ResponseとCut Offが選択されている。 |

実機記録では、Primary再生中に枠1を再開してからPrimaryのStop Immediateをクリックしている。停止要求と停止確定の時間差や、停止後の出力PCMは原版資料にない。[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#primary-と-secondary-の開始停止) · [原版2枚の比較](../../local/evidence/ui-fidelity/UIF-04-41/originals.jpg) · [原版画像のSHA-256](../../local/evidence/ui-fidelity/UIF-04-41/original.sha256)

L。macOS 15.6.1の同じRelease実行ファイルを1280 ptと900 ptの別プロセスで操作した。UIF-04-40と同じ合成Projectで、120 BPM・4/4・20小節のHostを開始。枠1のCue A（220 Hz、24秒）をBarlineで開始し、小節線で停止させ、Primaryが動いている間にもう一度開始した。Core Audioの時系列で、同じPrimaryの再生IDの中で枠1が待機、活動、停止、再待機を経て、別の再生IDで活動したことを確認した。枠2は割当済みの停止状態にした。[通常幅の再開時](../../local/evidence/ui-fidelity/UIF-04-41/main-restarted.jpg) · [900 ptの再開時](../../local/evidence/ui-fidelity/UIF-04-41/narrow-restarted.jpg) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-41/release.sha256)

PrimaryのStop Immediatelyをクリックすると、Primaryと枠1の緑の開始アイコン、枠1の有効なコンボが復帰した。赤い位置線は第4小節に残った。通常幅ではElapsed 6.368秒・Offset 6.367秒・tick 9781、900 ptではElapsed／Offset 6.304秒・tick 9683。以後のCore Audioの観測で停止位置と編集カーソルが同じtickに留まり、Primaryは手動停止、Secondaryの演奏／待機と発音voiceは0だった。停止後に枠1を右クリックするとBarline、無効なAlign Options、Quick ResponseとCut Offを保持していた。[停止と設定の比較](../../local/evidence/ui-fidelity/UIF-04-41/macos-comparison.jpg) · [画面の操作記録](../../local/evidence/ui-fidelity/UIF-04-41/ax.json)

アプリ出力のWAVを独立に読み、停止直前の両幅で220 Hzを検出した。収録開始からのフレーム差で推定した停止位置から約15 msまで解放音が残り、その後、収録終了まで両チャンネルが0だった。無音は通常幅で38,193フレーム（約796 ms）、900 ptで36,145フレーム（約753 ms）。停止後に取得したCore Audioの各スナップショットでも直近ブロックのピークは0。合成Projectと参照ファイル計7点のSHA-256はUIF-04-40と一致。Release CTestは145件成功。実音の録音・聴取は未実施。[数値と素材ハッシュ](../../local/evidence/ui-fidelity/UIF-04-41/verification.json) · [通常幅WAV](../../local/evidence/ui-fidelity/UIF-04-41/main.wav) · [900 pt WAV](../../local/evidence/ui-fidelity/UIF-04-41/narrow.wav) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-41/ctest-release.log)

UIF-04-41を受入。製品コードの変更はない。停止位置には操作時刻と素材の差があり、Macの画像には収録完了の文言とmacOSの設定ダイアログ枠が残る。原版資料のCtrl+クリックによるPrimary単独停止は、今回の通常クリックとは別の操作で、原版の動作もMacでの対応操作もこのケースでは照合していない。MacのStop Immediatelyのツールチップにはこの案内がない。次はMIDI収録先を指定する前後の画面を照合する。
