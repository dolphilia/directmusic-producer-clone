# UIF-08-35　Farm DemoのBirdの右クリック

図27を目視し、Farm Demo実機資料は累計37/39点。macOSのScript Designerで右クリックメニューをクリック位置に置き、Escape後にルーチン一覧へアクセシビリティ上のフォーカスが戻るよう修正した。両幅で、右クリックと取消しだけでは発音せず、明示的な実行でBirdが1回だけ発音することを確認した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-35/verification.json)

## 原版と比較条件

O。図27は464×285 px。Birdの黄緑のボタン上にポインターがあり、メニューは開いていない。原版本文もBirdの右クリックでメニューが出なかったと記録する。この操作に対応する音声区間や、右クリック直後のフォーカス先は本文と図から特定できない。画像と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とバイト一致した。[図27](../../legacy/windows/docs/analysis/original-gui/figures/farm-27-bird-right-click.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#ウィンドウとボタン) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-08-35/reference/windows-reference.sha256)

D・L。前ケースの完全なFarmGameProjectを幅ごとに複製した。配布版FarmMusicでBirdに対応するルーチン名は `dmSSBird`。Sourceの `SSBird.Play(IsSecondary+AtBeat)` と `SSBird.sgp` をRIFFから確認した。macOS 15.6.1のReleaseを1280×828／900×828 ptで別起動し、画像は2560×1656／1800×1656 px。Primaryを停止したまま、一覧のWolfを選んだ状態からBirdを右クリックした。[比較コピーの作成](../../local/evidence/ui-fidelity/UIF-08-35/setup.py) · [RIFFと入力の照合](../../local/evidence/ui-fidelity/UIF-08-35/verify.py)

## 右クリックと取消し

L・I。修正前は右クリックでBirdが選ばれた。メニューは別のポップアップとして開く実装だったため、採取した本体のアクセシビリティツリーでは操作項目を取得できなかった。Escape後は画面にBirdの選択が残り、上矢印でWolfへ動いたが、アクセシビリティツリーには選択が現れなかった。修正後はメニューを本体ウィンドウ内に置き、クリックイベントの座標で表示する。両幅でBirdの行のクリック位置のそばに有効な `Call Routine(s)` が1項目だけ開き、その項目がフォーカスされた。Escape後はBird、上矢印でWolfがアクセシビリティツリーにも現れた。[修正前のツリー](../../local/evidence/ui-fidelity/UIF-08-35/baseline/wide-context-menu.txt) · [修正前の上矢印後](../../local/evidence/ui-fidelity/UIF-08-35/baseline/wide-up-after-escape.jpg) · [1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-08-35/wide-context-menu.jpg) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-08-35/narrow-context-menu.jpg) · [900 ptのEscape後](../../local/evidence/ui-fidelity/UIF-08-35/narrow-cancelled.txt) · [Script Designerのメニュー](../../apps/desktop/src/editors/ScriptEditor.cpp#L192)

L。ステレオWAVは右クリック前から収録した。メニューを開いた間とEscape後の1秒以上は、両幅とも発音・予約0件。Core Audio callbackの非ゼロ標本も0件で、WAVは明示的な実行まで左右とも無音だった。1280 ptではBirdを再度右クリックし、メニューから `Call Routine(s)` を選んだ。900 ptでは一覧のBirdへ下矢印で戻り、Returnで実行した。各1件の履歴と `Audition: Script: SSBird` を確認し、Primaryを起動せずにSecondaryが自然終了した。[1280 ptの実行履歴](../../local/evidence/ui-fidelity/UIF-08-35/wide-messages.txt) · [900 ptの演奏中](../../local/evidence/ui-fidelity/UIF-08-35/narrow-bird-playing.jpg)

L・D。Core Audio callbackは48 kHz／256フレームで、各試聴でDLSを92,863フレーム生成した。48 kHz／16-bitステレオWAVの最初と最後の非ゼロ標本を含む127,476フレームが、両幅間およびUIF-08-23の単独Birdとバイト一致した。自然終了後1秒以上の左右無音を確認した。両プロセスは通常終了し、各21入力ファイルのSHA-256と更新時刻を保持した。Debug／Release CTestは各147件成功した。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-35/wide-right-click-bird.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-35/narrow-right-click-bird.wav) · [単独Birdの先行記録](ui-fidelity-uif-08-23-2026-11-19.md) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-35/ctest-debug-final.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-35/ctest-release-final.log)

Script Designerの取消しからの復帰を修正して受入。Script Designerの右クリックには明示的な実行メニューがある。原版のメニューが出ない専用Birdボタンの表示、右クリック単体の原版PCM、スピーカー出力の録音・聴取は保留。次は図28・29のタイトルバー移動と右端ドラッグを照合する。
