# UIF-08-33　Farm DemoのFileメニューとExit

図30・46を目視し、Farm Demo実機資料は累計34/39点。macOSのScript Designerでは、FileメニューをEscapeで閉じるとアクセシビリティ上のフォーカスが元のルーチン一覧へ戻らなかった。復帰を修正し、通常幅と狭い幅でマウスとキーによる終了まで確認した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-33/verification.json)

## 原版の入口と終了

O。図30は464×285 pxで、ポインターが専用窓左上のFileにあり、その直下にExitだけが開いている。図46は117×28 pxで、Alt+Fで開いたExitの部分が切り出されている。本文では素材ありの2回ともFile > Exitで閉じ、次の試験前と再試験の終了後に素材ありのFarm.exeが残っていないことを確認している。Escape後のフォーカスは撮影されていない。本文と2枚の画像は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とバイト一致した。[図30](../../legacy/windows/docs/analysis/original-gui/figures/farm-30-file-menu.jpg) · [図46](../../legacy/windows/docs/analysis/original-gui/figures/farm-46-file-menu-keyboard.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#メニューと終了) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-08-33/reference/windows-reference.sha256)

## macOSでのメニューとフォーカス

L。macOS 15.6.1のReleaseで、配布Projectを4つの別プロセスで開いた。ウィンドウは1280×828 ptと900×828 pt、画像は2560×1656 pxと1800×1656 px。FarmMusicを開いた状態のウィンドウ内FileはProducer全体を対象とし、Project・文書・入出力・最近のProject・Quitを表示した。区切り線を除く16項目のうち、Export MIDI FileとExport Audioは無効で、最下段のQuitには⌘Qが表示された。Routinesにフォーカスがある状態では、両幅ともOption+Fでメニューは開かなかった。Sourceにフォーカスがあった修正前の試験ではこのキーで `ƒ` が入力されたため、変更は試験用コピーで破棄した。Appleが案内するControl+F2のネイティブメニュー操作はこの試験環境で開いた状態を確認できなかった。[1280 ptのFile](../../local/evidence/ui-fidelity/UIF-08-33/wide-mouse-file-open.jpg) · [900 ptのFileとQuit](../../local/evidence/ui-fidelity/UIF-08-33/narrow-keys-keyboard-quit-selected.jpg) · [Option+Fの照合](../../local/evidence/ui-fidelity/UIF-08-33/narrow-keys-option-f-routines.txt) · [Appleのキーボード操作](https://support.apple.com/en-us/102650)

L・D。修正前はRoutinesの `dmAllStop` を選んでFileを開き、Escapeで閉じると、青い選択は画面に残り、下矢印で `dmBGDawn` へ移った。一方、アクセシビリティツリーでは選択とフォーカスが取得できなくなった。診断ビルドで、JUCEのキーボードフォーカス自体は開閉前後ともRoutinesにあることを確認した。修正後はメニューを閉じた後も有効な元の操作先へフォーカスを戻し、選んだコマンドや別のクリックが既にフォーカスを移した場合はその操作先を優先する。両幅の4プロセスで、Escape直後に `dmAllStop`、下矢印で `dmBGDawn` が画面とアクセシビリティツリーに現れた。Project名、FarmMusic、停止中の表示を保った。[修正前の画面](../../local/evidence/ui-fidelity/UIF-08-33/diagnostic/wide-keys-after-cancel-down.jpg) · [修正前のツリー](../../local/evidence/ui-fidelity/UIF-08-33/baseline/wide-keys-physical-after-cancel-down.txt) · [修正前の診断](../../local/evidence/ui-fidelity/UIF-08-33/diagnostic/wide-keys-diagnostic.log) · [1280 ptのEscape直後](../../local/evidence/ui-fidelity/UIF-08-33/wide-mouse-file-cancelled.txt) · [900 ptの下矢印後](../../local/evidence/ui-fidelity/UIF-08-33/narrow-mouse-after-cancel-down.txt) · [フォーカスを戻す処理](../../apps/desktop/src/Main.cpp#L2125)

## 終了と受入

L。1280／900 ptともFile > Quitをマウスで選んで終了した。キー操作では1280 ptで開いたFileのQuitを上矢印とReturnで確定し、900 ptではQuitの選択をEscapeで取り消したあと⌘Qで終了した。操作前のCore Audio callback診断は4回ともPrimaryとSecondaryが停止中。終了コードはすべて0で、各バンドルIDの窓と起動時に照合したPIDが消えた。各21入力ファイルのSHA-256と更新時刻を保持し、Debug／Release CTestは各147件成功した。[終了時の一覧とPID](../../local/evidence/ui-fidelity/UIF-08-33/verification.json) · [通常幅のキー操作](../../local/evidence/ui-fidelity/UIF-08-33/wide-keys-keyboard-quit-selected.txt) · [狭い幅の⌘Q直前](../../local/evidence/ui-fidelity/UIF-08-33/narrow-keys-before-command-q.txt) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-33/ctest-debug-final.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-33/ctest-release-final.log)

取消しからの復帰を修正して受け入れ、ProducerのQuitによるプロセス終了を根拠付きの近似として記録する。専用窓だけを対象とするFile、Exitだけの項目構成、Alt+Fからの入口は保留。次は図32・33の素材なし起動を照合する。
