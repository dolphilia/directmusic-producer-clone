# Rust版プロトタイプとCPALの初期照合

2026-11-26（日本時間）、macOS 15.6.1 arm64、Rust 1.94.1、固定JUCE 9.0.5（`d60b7a78030661574a615b586d9325ba7a7fa7dd`）。試作用のCargo実行ファイルをルートCMakeの `producer_rust_prototype` ターゲットで生成した。EditPositionの作業と日本語IMEの照合を終え、複数文書を扱う大枠に進めると判定した。実音の録音・聴取と既存の計測を踏まえ、確認済みのmacOS環境ではCPALを選択式の音声出力として組み込めると判定した。[計画](../plans/rust-prototype-cpal-validation-plan.md) · [現時点の判定](#現時点の判定)

## 比較条件と成果物

WGUI-17-01のRelease、`EditPosition` と `Stage` の入力をCT2000X8の保管一式からRTL9210B-CGに複製した。Releaseの実行ファイルは保管時のSHA-256 `d6fbac8b90e961e5fa567bebace8e6508336aeb2cb87ab452972b1f13f7da46f` と一致した。`EditPosition.sgp` の開始値は `88c17a7f44a926b098a110596d09c73c1ad4068763ae8c34f8d71eef35868cbe`。試験ごとにProject一式を作業コピーにした。[現行版の統合受入](wgui-17-01-2026-11-21.md) · [作業用の比較入力](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/baseline/input.sha256)

- Rust版のビルド先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/build/rust-prototype-release`。ルートの `macos-release` presetに `PRODUCER_BUILD_DESKTOP=OFF`、`PRODUCER_BUILD_RUST_PROTOTYPE=ON`、`BUILD_TESTING=OFF` を指定した。`producer-prototype` と `libproducer_prototype_bridge.dylib` は `apps/rust-prototype/cargo/release` に生成した。MIDI収録追加後の実行ファイルとライブラリを同じ作業領域に保存し、その組のハッシュを記録した。[候補のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/candidate.4470qp/candidate.sha256)
- 現行アプリも別の `rust-prototype-regression` ディレクトリでReleaseを構成・コンパイルした。CTest 158件成功。現行アプリのCTestと、Rust版の診断呼び出しと実機GUIの結果は別に扱う。[CTest結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/regression/ctest.log)
- 再試験用の最新候補もCMakeからReleaseをビルドし、バンドル署名の検証とRustのテスト2件を通した。[Releaseビルド](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-cycle.QqEoRD/release-build.log) · [Rustのテスト](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-cycle.QqEoRD/rust-test.log) · [現行版の再試験158件](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/regression/bundle-regression-ctest.log)

## 初期照合の結果

| 項目 | 確認結果 |
| --- | --- |
| Rust→C++の文書操作 | 診断入口で `EditPosition` のC5を192→384 tickへ移動し、Undo／Redo、Project保存、別プロセス再読込を確認した。長さ191 tick、音高60、Velocity 100を保持した。[別プロセスでの保存値](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/native-roundtrip.oI1uK0/reopen.txt) |
| 実機GUI | 幅900 ptのRetinaウィンドウでGPUと明示的なCPU起動の両方を撮影した。GPU版でマウス操作を送り、同じC5の192→384 tickのドラッグ、Saveボタン、別プロセスの診断入口での再読込を確認した。自動操作はmacOSのイベント投入を使用した。[GPU画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/gui-capture.GJn0Lh/gpu.png) · [CPU画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/gui-capture.GJn0Lh/cpu.png) · [GUIで保存した値](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/gui-edit.daeSnP/reopen.txt) |
| GPU経路の修正 | 初回はCPU版の内容が表示され、GPU版のウィンドウ内は空だった。ウィンドウ表示後のGPU初期化とpresent前のウィンドウ通知を追加し、GPU版のTimeline描画を再撮影した。別の起動で1280 ptのGPU描画を確認した。利用できないGPUバックエンドを指定すると、CPUへの自動切り替え理由を表示し、同じTimelineを描画した。[1280 ptのCPU代替画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/wide-and-fallback.xVVQAQ/fallback.png) |
| JUCE／CPALの出力 | `Stage` を48 kHz／512 framesで各約1.6秒再生した。両方とも150 callback、76,800有音frames、1229 tick、コールバック期限超過0、Stop後のピーク0。CPALはMacBook Proのスピーカーでストリームエラー0。これは単独出力の短時間試行。[JUCE](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-comparison.H7tcl7/juce.txt) · [CPAL](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-comparison.H7tcl7/cpal.txt) |
| `Stage` の通し演奏とSMF | 48 kHz／512 framesのJUCEとCPALで別プロセスから自然終了まで演奏。どちらも18,432 tick、DLS 1,008,000 frames、Wave 504,000 frames、期限超過とモニター欠落0、停止後のピーク0。両SMFはWGUI-17-01の `Stage.mid` と全バイト一致し、SHA-256は `ce590024dedc4f2bee69a767564e5f60a572ed2c83c9100497243123af90ef7a`。[JUCE演奏ログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-smf.IQFojy/juce.log) · [CPAL演奏ログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-smf.IQFojy/cpal.log) |
| `Stage` の範囲WAV | 0〜12,288 tickを既存のオフライン実装で書き出した。48 kHz、16-bitステレオ、768,000 frames、WGUI-17-01の範囲WAVと全バイト一致。SHA-256は `aac939549164adfcdefab0128bccc6f96a02894aa5f68c6361e5d6e8b5ecde0c`。[書き出したWAV](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-export.XRNp2a/Stage.wav) |

## 音声機器の切替と仮想Core MIDI

- CPALで内蔵スピーカー → EV2785 → 内蔵スピーカーと出力を選び直し、各回に発音とStop後の無音をCore Audioコールバックで確認した。存在しない機器名では選択エラーを返し、その後にJUCE出力で再生できた。物理的なケーブルの抜き差しは別の試験として残す。[出力の選び直しとJUCEへの復帰](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-cycle.OImYkD/cycle.txt)
- 一時的なCore MIDI仮想ソースを作り、Stageの演奏開始後にNote On（67、93）、CC11（81）、Note Off（67）を100 ms間隔で送った。JUCEとCPALは同じ順序・内容で98／180／254 tickに収録し、モニター欠落は両方0だった。仮想入力の1組の照合であり、物理MIDIや外部への送信は別に確認する。[JUCE側の受信](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/virtual-midi.em874j2q/juce.txt) · [CPAL側の受信](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/virtual-midi.em874j2q/cpal.txt)

## 再生中の描画負荷

Stageの作業コピーを使い、Retina 2倍、48 kHz／512 framesで、900／1280 pt × GPU＋JUCE・CPU＋JUCE・GPU＋CPALの6構成を各2回測った。試験した各回で通常のPlayから再生し、スクロールと拡大縮小を入力してStopした。ログ上でスクロール位置と拡大率が各7状態に変化し、再生中の約100フレームを採取した。描画処理時間はUIスレッド上の描画準備・描画の実測で、GPUの実行時間と区別する。[試行ごとのCSV・画像・候補のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/playing-profiles.flfSml)

| 窓幅 | GPU＋JUCE 描画p95 | CPU＋JUCE 描画p95 | GPU＋CPAL 描画p95 |
| --- | --- | --- | --- |
| 900 pt | 2.25〜2.34 ms | 13.90〜14.01 ms | 1.83〜1.95 ms |
| 1280 pt | 2.28〜9.88 ms | 18.89〜19.25 ms | 1.74〜2.22 ms |

12試行で音声ブロックの処理期限超過、外部コールバックの欠落カウンター、MIDIモニターの欠落は0。エンジンの音声ブロック処理時間のp95は0.8〜1.3 msの範囲だった。最大は約1.77 msで、512 frames／48 kHzの1ブロック約10.67 msより短かった。この計測は試作と対象Projectの条件に基づく。

## 日本語入力、入力機器、プラグイン

- 日本語IMEに関して、変換を空にする通知の直後にCommitが来る場合と、変換を取り消した場合の2件をRustのテストで確認した。初回は実機GUIとmacOS標準 `NSTextView` の対照で、候補表示まで進まなかった。後続では許可画面を閉じて対象窓と名前欄のフォーカスを明示し、OSの日本語変換を確認した。[macOS標準テキスト欄の対照ログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/native-ime-control.si5tXU/gui.log) · [実機のIME照合](#日本語imeの実機照合)
- 名前欄にShift＋左右キーで選択範囲を伸縮する操作を追加した。文書側は診断入口からEditPositionを「日本語の確認」に変更して保存し、別プロセスで日本語名と元のノート2音を再読込した。[日本語名を保存したProjectの別起動結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/japanese-save.R5GDqD/reopen.txt)
- CPALでMacBook Proのマイクを列挙・起動・停止し、44.1 kHz、monoの入力コールバック52回、26,624 framesを受信した。サンプルの内容は保存していない。後続の候補ではmacOSの入力許可をCPALの開始前に照会し、許可済み・拒否・制限・保留を扱う。初回は保留のまま終了した。後続試行では以前の試作が残した外部ボリューム許可画面を閉じ、試作の当該許可を未選択に戻した。名前を固有にした署名済み試験バンドルで、macOSのマイク許可画面から「許可しない」を選ぶと `macOS denied microphone access` と表示して終了し、入力の受信結果は出力しなかった。マイクの実信号は引き続き確認する。[CPAL入力の結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/cpal-input.xxo63O/probe.txt) · [許可を待った試行](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/mic-permission.8Jhxe3/authorization.log) · [マイク許可の拒否記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/mic-denial.a0uPiS)
- 署名した別の試験用バンドルで「許可」を選ぶと、44.1 kHz、monoで43 callback、22,016 framesを受信して停止した。蓋を閉じた状態で測り、入力ピークは0だった。終了後に試験用バンドルのマイク許可を未選択に戻した。[許可後のCPAL入力](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/mic-authorized.EkY3JY/received.log)
- RustのウィンドウのイベントループからJUCEのヘッドレスAU `DLSMusicDevice` を非同期ロードした。916 bytesの状態を読み戻し、Note On／Offを渡したオフライン音声はピーク0.105261だった。[AUの初回結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/au-headless.YnBAc5/probe.txt)

## EditPositionの現行Releaseとの直接照合

- WGUI-17-01のReleaseを別の作業コピーで起動し、`EditPosition` のC5を192→384 tickに移動して保存した。長さ191 tick、音高60、Velocity 100を保持し、保存した `EditPosition.sgp` は同じ移動を行ったRust版と全バイト一致した。SHA-256は `8bc20cbb08b312af7e69f8bedaf36df2fca685c99930896ea9afd117ea89543b`。[現行Releaseで保存した値](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/legacy-compare.KqoOf0/reopen.txt) · [Rust版の保存物](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/gui-edit.daeSnP/project/EditPosition.sgp)
- GPU＋JUCE、900 ptの別の試行で、GUIから192→576 tickにドラッグし、Undo、Redo、Play、Stop、Save、終了、別プロセスのGUIで同じProjectを開き直した。Undo保存のSGPは開始時のものと、Redo保存・再読込のSGPは移動直後のものと一致した。再生のCore Audio callbackは6,687有音frames、停止後のピーク0を記録した。[操作後の画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/gui-roundtrip.nuOhMs/reopened.png) · [各操作の保存物のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/gui-roundtrip.nuOhMs/results.sha256)
- GPU／CPUとRetina 2倍の900／1280 ptの4構成で、横スクロールとズーム後のノートを画面上で計測し、その座標から1グリッド分ドラッグした。表示範囲の先頭は0→54.34 tick、横倍率は44→49.61 pt／拍に変化した。4構成ともC5が192→384 tickへ移り、保存したSGPは比較用Releaseと一致した。macOSのアクセシビリティAPIでPlayとStopのボタン名・役割、Tabで移動したStopのフォーカス、名前欄の役割・値・フォーカスを確認した。[4構成の測定と画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/timeline-geometry.S6b2mi)

## 仮想Core MIDIへの出力

`Stage` を同じバイナリと素材でJUCE／CPALから各1回自然終了まで再生し、一時的な仮想Core MIDI宛先で受信した。起動・停止時のリセットを含め419メッセージの内容と受信順が一致した。先頭演奏イベントを基準にしたNote On／Offと演奏CCの78件では、Core MIDIパケット時刻の差の中央値0.39 ms、p95 1.46 ms、最大3.10 msだった。両試行の演奏SMFも基準のSHA-256と一致した。Core MIDIへの送信時刻と音の到達時刻は独立した観測値である。[受信と時刻の比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-output.TxBTcc/timing-comparison.txt)

- 48 kHz／256 framesで自然終了までの送信を再試験した。先頭から419メッセージの内容・順序が一致し、JUCEでは終了処理時のリセットがさらに48件届いた。Note On／Offと演奏CCの78件の相対パケット時刻差は中央値0.33 ms、p95 1.32 ms、最大4.32 ms。両試行のSMFは512 framesの試行と全バイト一致した。[256 framesの受信と時刻の比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-256.XRnAzw/timing-comparison.txt) · [候補と入力のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-256.XRnAzw/binary-input.sha256)
- 同じ256 framesで、内蔵スピーカーとEV2785のそれぞれでStageを先頭から再生し、約650 msで停止する操作を2回ずつ実行した。JUCE・CPALとも4回すべてで、仮想宛先がNote On後にSustain Off、All Notes Off、All Sound Offを受信した。Stop後のコールバックのピークは全回0で、切替後も先頭からの再演奏と停止を確認した。[各回のMIDI受信](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-cycle.QqEoRD/note-cycles.txt) · [JUCEの再生状態](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-cycle.QqEoRD/juce.engine.log) · [CPALの再生状態](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-cycle.QqEoRD/cpal.engine.log)
- 256 framesでCore MIDI仮想入力を各経路3回ずつ再試験した。全6回でNote On、CC11、Note Offの内容と順序が一致した。先頭Note OnからNote OffまではJUCE・CPALとも151〜155 tick。モニター欠落と処理期限超過は0で、停止後のピークも0だった。[候補と各回の入力ログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-input-256.Vxh7NC)

## ストリームの切断・再接続とプラグインの追試

- 既定出力を構成機器とする試験専用のCore Audio集約装置を作り、CPALで48 kHz、ステレオf32、実測512 framesでStageを再生した。再生中に集約装置を削除するとCPALが切断を通知した。装置が存在しない間の再選択はエラーを返した。同じ名前・UIDの装置を作り直すと、同じプロセスで再度開き、31,232有音framesまで再生できた。Stop後はピーク0、再接続後の期限超過とxrun通知は0。試験は既定出力と独立した集約装置で行い、終了時に試験装置を削除した。HDMIケーブルの抜き差しは実機追試に残る。[再接続と後片付けの記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-reconnect.HOrvaQ)
- HALion Sonic VST3のNovel Piano状態を復元する試験では、準備後に状態を戻し、JUCEのメッセージを処理しながら255ブロックをウォームアップした。HALion Sonicは100,097 bytesの状態でピーク0.168511、AUのDLSMusicDeviceは916 bytesの状態でピーク0.105261だった。HALion Sonicは最初のウォームアップ試行で測定結果を得られず、再試行で発音を確認した。ホストから実行したオフラインブロックの測定である。[HALion Sonicの再試行](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/plugin-warm.3IZ1BL/vst3-retry.txt) · [AU](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/plugin-warm.3IZ1BL/au.txt)
- 署名した試作バンドルをLaunchServicesから起動し、ネイティブのOpenパネルを通して外部ディスクのProjectを開いた。起動引数で外部Projectを直接開く場合には、macOSがリムーバブルボリュームへのアクセスを要求した。ルートCMakeの試作ターゲットが生成バンドルをアドホック署名するよう調整した。[Openパネルから読み込んだ画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/launch-services.ylURrS/rfd-after.png)
- 内蔵スピーカーと内蔵マイクで、JUCEとCPALのStage冒頭を別々に採取した。元のスピーカーは消音で、試験中だけ18%に設定して終了時に復元した。出力コールバックは両方で81,920有音framesを記録した。AVFoundationで採ったマイクのPCMは両方とも全サンプルが0だった。macOSは `AppleClamshellState = Yes` を報告しており、AppleによるとApple Silicon MacBookの内蔵マイクは蓋を閉じるとハードウェアで遮断される。蓋を開いた状態か外部マイクで録音し、実音を聴取する必要がある。[試験時のPCMから計算したレベル](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/acoustic-output.vrwJms/mic-levels.txt) · [Appleのマイク遮断の仕様](https://support.apple.com/en-gb/guide/security/secbbd20b00b/1/web)

## 音声設定とコールバック上のWAV収録

- MacBook Proの内蔵スピーカーで48 kHz／256 framesを明示的に要求し、JUCEとCPALの実測ブロック長が256だったことを確認した。Stageを約1.6秒再生した両試行で、Stopの時点は1,233 tick、再生状態の有音は77,056 frames、Stop後のピーク0。共有レンダラーの最大処理時間はJUCE／CPALとも約0.245 ms。インターリーブ変換まで含むCPALコールバックの最大は0.249 msで、期限超過・xrun通知は0。別に512 framesでも両出力を試した。[256 frames JUCE](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/live-stage.AXDQqL/audio-256.log) · [256 frames CPAL](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/live-stage.AXDQqL/cpal-256.log)
- 既存のWAV収録をC ABIから接続し、48 kHz／256 framesと512 framesでStageを自然終了までJUCEとCPALで別々に収録した。終了後の収録無音の長さには試行差があった。演奏本体のステレオ16-bit PCMは4本すべて1,152,000 framesで一致し、SHA-256は `322c1af8d5ef780e55ff1418263501585ce4c096bc5ecb3fa97729d73dac8e9a`。冒頭768,000 framesも既存Releaseと一致した範囲WAVのPCMと同じだった。[4本のPCMの照合結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-256.OgEdN2/pcm-compare.txt) · [512 framesの候補と入力](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/live-stage.AXDQqL/binary-input.sha256) · [256 framesの候補と入力](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-256.OgEdN2/binary-input.sha256)

## 停止・再開を含む同一条件の描画計測

EV2785の2倍表示、内蔵スピーカー、48 kHz／512 framesのStageで、同じ候補を使って各構成を2回ずつ試した。診断モードはGUI本体と共通のPlay／Stop・スクロール・ズーム処理を呼び、各条件の再描画を同じ33 ms間隔で要求した。各回で最初の停止を挟んでStage先頭から再演奏し、再開後5枚以内に録れた最小値は25 tickだった。最後のStopで再生状態が解除され、音声のピークは0になった。停止・再開を含まなかった初期の900 ptの合成入力試行は下の集計から除いた。[候補のハッシュと試行ごとのログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-exercise.eFo4HQ) · [集計](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-exercise.eFo4HQ/profiles-summary.txt)

| 幅・構成 | 停止中の描画p95 | 通常再生の描画p95 | 再生しながらスクロール・ズームの描画p95 |
| --- | --- | --- | --- |
| 900 pt GPU＋JUCE | 1.64〜1.85 ms | 1.95〜2.08 ms | 1.67〜1.69 ms |
| 900 pt CPU＋JUCE | 12.25〜12.30 ms | 12.33〜12.47 ms | 14.52〜14.91 ms |
| 900 pt GPU＋CPAL | 1.80〜1.82 ms | 1.72〜2.45 ms | 1.73〜2.65 ms |
| 1280 pt GPU＋JUCE | 1.86〜1.88 ms | 1.59〜1.87 ms | 1.95〜2.59 ms |
| 1280 pt CPU＋JUCE | 14.12〜14.15 ms | 14.17〜14.21 ms | 18.96〜19.02 ms |
| 1280 pt GPU＋CPAL | 1.81〜2.32 ms | 1.64〜2.02 ms | 2.11〜2.56 ms |

計12回で共有エンジンの期限超過、外部コールバック欠落、MIDIモニター欠落は0。CPALの4回はインターリーブ変換を含む最大コールバック時間が0.949〜1.682 msで、期限超過、xrun通知、ストリーム異常はすべて0だった。描画間隔のp95は約33〜35 msで、静止時も診断モードが描画を要求した状態の実測。UIスレッドの描画・送信時間を表に記録した。

同じ手順を、計画の第一候補である48 kHz／256 framesでも各構成2回ずつ、計12回実施した。実測ブロック長は全回256。1280 ptの再生操作中の描画p95はGPU＋JUCEが2.20〜2.61 ms、CPU＋JUCEが19.11〜20.53 ms、GPU＋CPALが1.69〜2.38 msだった。両音声経路で期限超過と監視欠落は0。CPALの4回はコールバック全体の最大が0.237〜0.300 ms、xrun通知は0。診断モードでは `PRODUCER_PROTOTYPE_OUTPUT_FRAMES=256` を指定した。[256 framesの試行ログ・候補・集計](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-256.OgEdN2)

## 日本語IMEの実機照合

- EV2785の2倍表示で、GPU・CPUと900／1280 ptの4構成を実行した。署名した試験用バンドルをLaunchServicesから起動し、外部ボリュームの許可を切り分けるため入力一式をリポジトリの `local/` へ一時配置した。macOSのアクセシビリティAPIで窓と名前欄へフォーカスを移し、送り先を確認してキーボードイベントを投入した。macOSの日本語ローマ字IMEが候補「日本語」を表示し、名前欄にPreeditとCommitが届いた。[4構成の候補・操作ログ・再起動結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/ime-matrix.8tLgjn) · [試験結果の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/ime-matrix.8tLgjn/acceptance.txt)
- 先頭側の選択を変換してEscで取消し、同じProjectをSaveすると、SGPのハッシュと名前 `EditPosition` が開始時と一致した。末尾1文字の選択では候補欄が右へ38 pt移動した。候補を確定して名前欄を確定すると、4構成とも `EditPositio日本語` になった。保存後は別のGUIプロセスで開き直し、名前欄の値をアクセシビリティAPIで取得した。元のノート2音の位置・長さ・音高・Velocityを保持し、変換中と確定時にTransportが開始した形跡はなかった。[候補位置・保存値・フォーカスの比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/ime-matrix.8tLgjn/acceptance.txt)
- 早期試行ではwinitの候補位置問い合わせで異常終了したため、候補位置通知を座標変化時に絞り、終了処理でネイティブの入力コンテキストを解除した。変更後のGPU 900 ptとCPU 1280 ptで候補を表示したままウィンドウを閉じ、正常終了と変換中のSGPの保持を確認した。[初期のスタック](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-gates.jb35Vj/key-gpu-juce-900-1/gui.log) · [変換中の正常終了](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/ime-active-close.903RIJ)

## Core Audioの出力信号と音響試験用の素材

- 同じ試作のプロセスIDを対象に、Core Audioの非公開タップで出力信号を48 kHz・ステレオ・32-bit floatとして取得した。出力先の既定設定を変えず、試作の音声コールバックは256 frames、タップの取得単位は512 framesだった。元のStageで、GPU・Retina 1280 ptの再生・停止・再開・スクロール・ズームをJUCEとCPALで各2回実施し、別に両出力で自然終了まで取得した。自然終了の両試行では、タップ上の有音区間の境界はエンジン内のWAVと時間をそろえた後で最大4 framesの差だった。左右各1,041個の有音20 ms窓でRMSがエンジン内のWAVの80%を下回る窓は0。全6試行のタップのサンプル時刻に欠落はなく、GUIの4試行すべてで停止と再開の間の無音を確認した。タップ用バンドルの収録許可は試験後にリセットした。[AppleのCore Audioタップの資料](https://developer.apple.com/documentation/coreaudio/capturing-system-audio-with-core-audio-taps) · [候補と入力のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/hal-output.IZ5TPb/binary-input.sha256) · [タップの計測値](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/hal-output.IZ5TPb/tap-analysis.txt) · [許可のリセット](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/hal-output.IZ5TPb/consent-reset.log)
- 元のStageには直流成分が主体の試験素材がある。スピーカーから出た音の途切れを追いやすくするため、追加の作業コピーで `Transition Tone.dlp` のPCMを正弦波、`Transition Wave.wvp` のPCMを周波数が緩やかに上がる正弦波に置換した。2素材は同じ形式・長さを保ち、`Stage.sgp` と `Transport Study.pro` のハッシュは元の入力と一致した。この追加素材でも自然終了まで両出力を試し、冒頭・末尾の収録無音を除く1,152,000 framesのPCMは、両出力とも同じ追加素材のオフラインWAVと一致した。出力タップの2試行も取得中のサンプル時刻に欠落は0。CPALではタップの開始が再生開始より約29 ms遅れたため、タップで確認できたのはそれ以降の信号。元のStageは従来どおり文書・MIDI・WAVと負荷の比較基準に使う。[素材の生成スクリプト](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audible-stage.q04fTV/make-audible.py) · [入力のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audible-stage.q04fTV/input.sha256) · [PCMの比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/hal-output.IZ5TPb/render-capture-comparison.txt) · [タップの計測値](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/hal-output.IZ5TPb/tap-analysis.txt)

## GUIからの出力機器消失と再試行

- 試作GUIで `PRODUCER_PROTOTYPE_OUTPUT_DEVICE` に機器名を指定できるようにした。JUCEの実際の出力名を指定名と照合し、指定機器が利用できなくなった時点で再生を停止して、次のPlayで機器を開き直す。CPALとJUCEのエラーと再試行の案内を画面に表示し、アクセシビリティAPIからも取得できるようにした。固定JUCEのReleaseで再ビルドし、試作バンドルの署名検証、Rustのテスト2件、現行CMake構成のCTest 158件が成功した。[試作GUI](../../apps/rust-prototype/src/gui.rs) · [JUCEの出力確認](../../apps/rust-prototype/bridge.cpp) · [ビルド](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-gui-retry.Q0ti4l/build.log) · [Rustのテスト](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-gui-retry.Q0ti4l/rust-test.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-gui-retry.Q0ti4l/ctest.log)
- 同じ候補とStageで、Retina 2倍の1280 pt・GPU・内蔵スピーカーを構成機器とする同名のCore Audio集約装置を使い、48 kHzの256／512 framesでJUCEとCPALを各1回試した。再生中の集約装置を削除すると、4試行で画面に機器の切断または利用不可とPlayでの再試行が表示された。削除中にPlayを押すと各出力で利用不可の理由が表示された。同じ名前・UIDで集約装置を作り直してPlayを押すと、同じGUIで先頭から再開し、Stop後に再生フラグが解除されコールバックのピークは0になった。各試行のコールバック処理期限超過と欠落は0。CPALの再開後のxrun通知も0。集約装置を削除し、既定の入出力構成は試験前後で一致した。[候補と入力のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-gui-retry.Q0ti4l/binary-input.sha256) · [JUCE 256](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-gui-retry.Q0ti4l/juce-256.compare.log) · [CPAL 256](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-gui-retry.Q0ti4l/cpal-256.compare.log) · [JUCE 512](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-gui-retry.Q0ti4l/juce-512.compare.log) · [CPAL 512](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-gui-retry.Q0ti4l/cpal-512.compare.log)
- 同じ候補で機器指定を外し、既定の内蔵出力で両経路の再生・停止・再開を256 framesで確認した。両方で処理期限超過とコールバック欠落は0、CPALのxrun通知も0だった。診断入口では内蔵スピーカーとEV2785を名前で指定し、両出力で再生中の有音コールバックと停止後のピーク0を確認した。着脱可能な機器での再試験には、試作の起動時に対象の機器名を指定してこの手順を再利用できる。[既定出力のJUCE](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-gui-retry.Q0ti4l/juce-default.frames.csv) · [既定出力のCPAL](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-gui-retry.Q0ti4l/cpal-default.frames.csv) · [出力名を指定した試行](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/device-gui-retry.Q0ti4l/named-physical-output-probe.log)

## 出力機器が消失したときの仮想MIDI

- 試作GUIで `PRODUCER_PROTOTYPE_MIDI_OUTPUT` を指定し、Play時に既存のCore MIDI出力を選べるようにした。音声出力の再試行で再生エンジンが作り直される場合にも、同じMIDI宛先を開き直す。CPALで存在しない宛先を指定すると画面に利用不可が表示され、再生開始位置は0 tickのまま、コールバックの有音フレームも0だった。[試作GUI](../../apps/rust-prototype/src/gui.rs) · [宛先エラーの表示](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-at-audio-loss.PiX7fI/no-midi-device.ax) · [宛先エラー時のコールバック](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-at-audio-loss.PiX7fI/no-midi-device.frames.csv)
- 同一候補でStageをRetina 2倍の1280 pt・GPU・48 kHzで再生し、JUCEとCPALを256／512 framesで各1回比較した。試験専用の仮想Core MIDI宛先がチャンネル1・ノート番号48のNote Onを受け取った後、音声の試験用集約装置を再生中に削除した。削除要求時に同じ音のNote Offが届いていないことを確認した。4試行とも、その後にSustain Off、All Notes Off、All Sound Offをこの順で受け取った。削除要求からAll Sound Offの受信まではJUCEの256／512 framesで23.391／18.474 ms、CPALで66.619／70.767 msだった。集約装置を復元する間は追加のNote Onが届かず、復元してPlayを押すと同じNote Onが再び届いた。その状態のStopでも3つの停止メッセージが届いた。時刻は同一Macのホスト時計で揃え、音声集約装置の削除を要求した時点から仮想宛先での受信までを計測した。[候補と入力のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-at-audio-loss.PiX7fI/binary-input.sha256) · [JUCE 256](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-at-audio-loss.PiX7fI/juce-256.compare.log) · [CPAL 256](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-at-audio-loss.PiX7fI/cpal-256.compare.log) · [JUCE 512](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-at-audio-loss.PiX7fI/juce-512.compare.log) · [CPAL 512](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-at-audio-loss.PiX7fI/cpal-512.compare.log)
- 同じRelease候補の診断入口から、既定の内蔵スピーカー・48 kHz／256 framesで、Stageの自然終了までのWAVとSMFを両経路で収録した。演奏部分1,152,000 framesのPCMと演奏SMFは、両経路とも従来の基準のSHA-256と一致した。通常再生の4試行でコールバック処理期限超過と欠落は0だった。今回のReleaseのビルド、署名検証、Rustのテスト2件と現行CMake構成のCTest 158件も通過した。[WAVとSMFの照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-at-audio-loss.PiX7fI/normal-captures.txt) · [署名検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-at-audio-loss.PiX7fI/bundle-signature.log) · [Rustのテスト](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-at-audio-loss.PiX7fI/rust-test.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-at-audio-loss.PiX7fI/ctest.log)

## 音声と仮想MIDIの送出時刻の照合

- Stageを、Retina 2倍の1280 pt・GPU・内蔵出力・48 kHzで再生した。音声は試作プロセス専用のCore Audioタップ、MIDIは仮想Core MIDI宛先で同時に取得した。基準WAVの3つの有音区間の境界でタップのサンプル位置を演奏位置に合わせた。基準SMFのPChannel 0から、先頭のNote On以降のNote On／OffとExpression（CC11）68件を選び、内容と順序が一致することを確認した。SMFのテンポとPPQNから求めた音声フレームをタップのホスト時刻に変換し、各MIDIパケットの時刻と同じ時計で比較した。[Core Audioのホスト時刻](https://developer.apple.com/documentation/CoreAudioTypes/AudioTimeStamp) · [Core MIDIのホスト時刻](https://developer.apple.com/documentation/coremidi/miditimestamp?language=objc) · [時刻の照合手順](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-clock.HQqCzr/analyze.py)
- 補正前は、音声に対してCPALのMIDIがJUCEより256 framesで14.388 ms、512 framesで14.325 ms早かった。いずれも68件の時刻差の中央値。内蔵スピーカーのCore Audio出力ストリーム遅延は690 frames（48 kHzで14.375 ms）、EV2785は0 framesだった。JUCEはこのストリーム遅延を出力時刻の見積りに含める。固定したCPAL 0.18.2のmacOS実装はデバイスバッファ、機器遅延、安全オフセットを使用するため、試作側で選択したCore Audio機器の出力ストリーム遅延も加えるようにした。機器を開くときに取得し、既定出力が切り替わったというCPALの通知でも更新する。[補正前の計測](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-clock.HQqCzr/phase.txt) · [機器ごとの値](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-clock.HQqCzr/device-latency.txt) · [Appleのストリーム遅延の資料](https://developer.apple.com/documentation/coreaudio/audiohardwarestream/latency?changes=l_8%2Cl_8) · [固定JUCEの遅延計算](../../third_party/JUCE/modules/juce_audio_devices/native/juce_CoreAudio_mac.cpp#L2126) · [試作の補正](../../apps/rust-prototype/src/device.rs) · [Core Audioの取得処理](../../apps/rust-prototype/macos_audio.cpp)
- 補正後の同一Release候補で再計測した。68件の時刻差の中央値は、JUCEに対してCPALが256 framesで0.795 ms、512 framesで0.084 ms早い値だった。各イベントの差は、256 framesで−2.317〜+5.875 ms、512 framesで−2.843〜+3.062 ms。タップのサンプル時刻の欠落は0で、基準WAVとの位置合わせ後の境界の最大差は4 framesだった。CPALで出力を名前指定した別の試行では、内蔵スピーカーの補正値690とEV2785の0を確認した。タップの収録許可は試験後にリセットした。[補正後の計測](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-stream-latency.nY4JOT/phase.txt) · [候補と入力のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-stream-latency.nY4JOT/binary-input.sha256) · [名前指定での内蔵出力](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-stream-latency.nY4JOT/named-builtin.log) · [名前指定でのEV2785](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-stream-latency.nY4JOT/named-hdmi.log) · [収録許可のリセット](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-stream-latency.nY4JOT/consent-reset.log)
- 同じ候補を256 framesの診断入口から自然終了まで両経路で再生した。演奏WAVの1,152,000 framesのPCMと演奏SMFはそれぞれ基準のSHA-256と一致した。GUIの時刻照合4試行と診断入口の収録4試行では、コールバック処理期限超過と欠落は0だった。Releaseの構成・ビルド、署名検証、Rustのテスト2件と現行CMake構成のCTest 158件も通過した。[WAVとSMFの照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-stream-latency.nY4JOT/verify-wav-smf.txt) · [構成とビルド](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-stream-latency.nY4JOT/build.log) · [署名検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-stream-latency.nY4JOT/bundle-signature.log) · [Rustのテスト](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-stream-latency.nY4JOT/rust-test.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audio-midi-stream-latency.nY4JOT/ctest.log)

## 出力機器の再選択と遅延補正

- 遅延補正後の同一Release候補でStageを使用し、48 kHz・512 framesで内蔵スピーカーとEV2785を名前で選び直した。JUCEとCPALで、内蔵からEV2785へ切り替える順とその逆順を、各経路1プロセスずつ実行した。各機器で2回ずつ再生・停止した。CPALは実際に使った補正値を順方向で690→0 frames、逆方向で0→690 framesと記録した。両経路で再生中の有音コールバック、Stop後のピーク0、仮想Core MIDI宛先へのNote OnとSustain Off・All Notes Off・All Sound Offを確認した。コールバック処理期限超過と欠落は全試行0で、CPALのxrun通知も0だった。[候補と入力のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/default-output-reroute.4I9DrM/binary-input.sha256) · [順方向の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/default-output-reroute.4I9DrM/named-switch-ev.log) · [逆方向の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/default-output-reroute.4I9DrM/named-switch-ev-return.log) · [CPALの補正値](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/default-output-reroute.4I9DrM/cpal-ev-return.engine.log)
- 別アプリが内蔵スピーカーでCore Audioの出力を継続していたため、試作内で機器を選び直す手順を用いた。既定の入出力と音量は試験の前後で一致した。既定出力の変更通知を経由する動作は、既定出力を使用中の別アプリがない環境で追試する。事前に作った内蔵スピーカーを構成機器とする試験用集約装置は、内蔵と同じ690 framesを報告した。遅延値の異なる機器を使う本試験の前に削除した。[試験用装置の作成・削除](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/default-output-reroute.4I9DrM/route-control.log) · [機器ごとの遅延](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/default-output-reroute.4I9DrM/latency-ev-during.txt)
- EV2785を名前で指定してGPU・1280 pt・Retina 2倍・48 kHz／512 framesのStageを自然終了まで両経路で再生し、同じ手順で出力タップと仮想MIDIを同時に取得した。68件のNote On／Off・CC11で、音声に対するMIDI送出時刻の差は、JUCEに対してCPALが中央値で0.099 ms早く、範囲は−1.259〜+2.306 msだった。基準WAVとの位置合わせ後の境界の最大差は3 frames、タップのサンプル時刻の欠落とコールバック処理期限超過は0だった。既定の入出力は試験前後で一致し、タップの収録許可をリセットした。[EV2785での時刻照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/default-output-reroute.4I9DrM/ev-phase.txt) · [JUCEのコールバックログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/default-output-reroute.4I9DrM/juce-512.frames.csv) · [CPALのコールバックログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/default-output-reroute.4I9DrM/cpal-512.frames.csv) · [収録許可のリセット](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/default-output-reroute.4I9DrM/consent-reset.log)

## MIDI時刻補正後の描画と音声出力の比較

- 遅延補正後の同一Release候補とStageの作業コピーで再比較した。EV2785のRetina 2倍表示とEV2785の音声出力を指定し、48 kHz・256／512 frames、幅900／1280 pt、GPU＋JUCE・CPU＋JUCE・GPU＋CPALの各組合せを2回ずつ、計24回実行した。内蔵スピーカーは別アプリが出力に使っていた。試作の計測モードで同じ再生・停止・再開とスクロール・ズームを通し、2回目は構成の実行順を逆にした。既定入出力、音量と機器のブロック長は試験前後で一致した。[候補と入力のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-latency-candidate-matrix.yzUdzN/binary-input.sha256) · [試行ログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-latency-candidate-matrix.yzUdzN/exercise.log) · [全条件の集計](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-latency-candidate-matrix.yzUdzN/profiles-summary.txt)

再生しながらスクロール・ズームした区間のUI側描画時間p95。値は2試行の範囲をmsで示す。

| ブロック長・窓幅 | GPU＋JUCE | CPU＋JUCE | GPU＋CPAL |
| --- | --- | --- | --- |
| 256 frames・900 pt | 2.33〜2.57 | 15.15〜16.24 | 2.06〜2.42 |
| 256 frames・1280 pt | 2.30〜2.41 | 19.34〜19.59 | 2.31〜2.65 |
| 512 frames・900 pt | 2.40〜2.44 | 14.84〜15.47 | 2.40〜2.51 |
| 512 frames・1280 pt | 2.40〜2.94 | 19.49〜19.60 | 2.31〜2.68 |

全24試行で音声コールバックの処理期限超過、外部コールバック欠落、MIDIモニター欠落は0。CPALのxrun、ストリームエラーも0だった。再生位置はStop後に先頭から進み、最終Stop後のコールバックのピークは0だった。停止中と通常再生中の描画時間、描画間隔、コールバック分布も集計した。[試行ごとの計測値](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-latency-candidate-matrix.yzUdzN/results.json) · [分析スクリプト](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/stage-latency-candidate-matrix.yzUdzN/analyze.py)

## 署名済み候補でのCPU代替描画と編集の通し試験

- 署名を検証したReleaseバンドルをLaunchServicesから起動し、`WGPU_BACKEND=vulkan` を指定してこのMacでGPU初期化が失敗する条件を作った。Retina 2倍の900／1280 ptの両方で、CPUへの自動切り替え理由とEditPositionのTimelineを画面で確認した。比較Projectの作業コピーを開き、初期表示のTimelineでC5を1グリッド、192→384 tickにドラッグした。Undo後に保存したSGPは開始時のファイルと一致した。Redo後に再生・停止して保存したSGPは、同じ移動をした現行Mac版Releaseの保存物と全バイト一致した。音高・長さ・Velocityともう1音を保持した。[署名の検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/editposition-signed-fallback.u1ORXj/bundle-signature.log) · [候補と入力のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/editposition-signed-fallback.u1ORXj/binary-input.sha256) · [保存と再読込の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/editposition-signed-fallback.u1ORXj/acceptance.txt)
- JUCE出力はEV2785の48 kHz／512 framesを使い、両方の窓幅で37,374有音frames、Stop後のピーク0、処理期限超過・外部コールバック欠落0を確認した。終了後、同じ作業コピーを別GUIプロセスで開き、CPU描画で384 tickに戻ることを900／1280 ptで確認した。1280 ptではさらにMetalを指定して別起動し、同じ384 tickのノートをGPU描画で確認した。[900 ptのコールバック](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/editposition-signed-fallback.u1ORXj/cua-fallback-900/first.frames.csv) · [1280 ptのコールバック](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/editposition-signed-fallback.u1ORXj/cua-fallback-1280/first.frames.csv) · [Metalでの再読込](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/editposition-signed-fallback.u1ORXj/cua-fallback-1280/reopen-metal.frames.csv)

## 内蔵マイクでの実音比較

- 2026-11-26 04:21〜04:24（日本時間）。蓋を開いた状態を確認し、同じ遅延補正済みRelease候補で比較した。保存済みの候補とブリッジ、元のStageと音響試験用のStageの入力を照合した。GPU・Retina 2倍・1280 pt、MacBook Pro内蔵スピーカー18%、48 kHz／256 framesで、最初の停止と先頭からの再開、スクロール・ズーム、最後の停止を実行した。AVFoundationの初回4録音でマイクの実信号を確認した。収録サンプル数は約9秒の指定に対して試行ごとに異なったため、連続性の判定には入力サンプル時刻を記録するAVAudioEngineの録音を使った。[候補のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audible-stage.q04fTV/verified.bb7Ik8/binary.sha256) · [初回の録音レベル](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audible-stage.q04fTV/acoustic.vJ0t4T/microphone-levels.txt)
- 元のStageを各出力1回、音響試験用を実行順を入れ替えて各2回録音した。全6本で内蔵マイクの48 kHzモノラル432,000 framesを取得し、入力サンプル時刻の欠落とクリッピングは0だった。音響試験用の4本では550〜780 Hz帯の20 ms窓で音の有無を照合し、停止に対応する約1.16〜1.18秒の間隔を各録音で確認した。発音区間内の854窓で検出閾値を下回った窓は0だった。試作のコールバック処理期限超過と欠落は全6回0。音量と消音状態は試験後に復元した。[録音ファイルと試行ログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audible-stage.q04fTV/verified.bb7Ik8) · [20 ms窓の解析](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audible-stage.q04fTV/verified.bb7Ik8/comparison.txt)
- CPALの入力診断では、同じ内蔵マイクから44.1 kHzモノラル48,640 framesを95回のコールバックで受信し、ピーク0.032884を確認した。録音と解析を含む追加証拠39ファイルはCT2000X8に複製し、ハッシュを照合した。[CPAL入力ログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audible-stage.q04fTV/verified.bb7Ik8/cpal-input-probe.log) · [保管とハッシュの照合](../../local/evidence/rust-prototype-cpal-2026-11-26/acoustic-archive-check.txt)
- 2026-11-26（日本時間）、提示したJUCEとCPALの録音をユーザーが両方聴取し、意図した停止以外に音切れやクリックは聞こえなかったと報告した。対象は音響試験用のStageを内蔵スピーカーで再生した各1本。[JUCEの録音](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audible-stage.q04fTV/verified.bb7Ik8/audible-juce.mic.wav) · [CPALの録音](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audible-stage.q04fTV/verified.bb7Ik8/audible-cpal.mic.wav)

## 判定根拠の索引と保管

完了した試験の候補、入力、代表的な計測ログ、PCM・SMFなど268ファイルをCT2000X8に保管した。全ファイルのSHA-256とサイズ、保管先でのアプリ署名を照合した。作業領域で採取した資料は、各節のリンクから参照できる。保管した候補で再試験するときは、バンドルとProject一式をRTL9210B-CGへ複製してから実行する。[保管先へのリンク](/Users/dolphilia/github/directmusic-producer-clone/local/evidence/rust-prototype-cpal-2026-11-26/archive) · [保管先と照合結果](../../local/evidence/rust-prototype-cpal-2026-11-26/archive-check.txt) · [SHA-256一覧](../../local/evidence/rust-prototype-cpal-2026-11-26/SHA256SUMS) · [外部ディスクの手順](external-storage.md)

| 判定項目 | 確認した範囲と根拠 |
| --- | --- |
| 構成・ビルド・テスト | 固定JUCE 9.0.5、CPAL 0.18.2のReleaseを構成・ビルドし、署名を検証した。Rustのテスト2件と現行版のCTest 158件を確認した。[ビルド・署名・テスト](#音声と仮想midiの送出時刻の照合) |
| 実機GUI・保存・IME | EditPositionの編集から別起動までを現行Mac版Releaseと照合し、Retina 2倍・900／1280 ptのGPU／CPUと日本語IMEの操作を確認した。署名済み候補でCPUへの自動切り替え後の編集と再読込も照合した。[Releaseとの直接照合](#editpositionの現行releaseとの直接照合) · [日本語IME](#日本語imeの実機照合) · [CPU代替描画](#署名済み候補でのcpu代替描画と編集の通し試験) |
| Core Audioコールバック・描画 | 同一候補のJUCE／CPALを48 kHz・256／512 framesで比較し、描画時間分布・処理期限・欠落を確認した。Core Audio出力タップのサンプル連続性も確認した。[補正後の描画比較](#midi時刻補正後の描画と音声出力の比較) · [Core Audioの出力信号](#core-audioの出力信号と音響試験用の素材) |
| WAV／SMF | Stageを同一候補のJUCE／CPALで自然終了まで演奏し、録音の演奏PCMと演奏SMFを基準と照合した。[WAV・SMFの照合](#音声と仮想midiの送出時刻の照合) |
| 仮想Core MIDI | 受信・送信、Core Audioの出力サンプルに対する送信時刻、出力消失時の保持音終了を確認した。遅延補正後の候補で、内蔵出力・48 kHz／512 framesのStageへ100 ms間隔で送ったNote On／CC11／Note OffをJUCEとCPALで3回ずつ照合した。全回で順序・値が一致し、最初と最後の間隔は148〜156 tick、MIDIモニター欠落は0だった。[出力時刻の照合](#音声と仮想midiの送出時刻の照合) · [保持音終了](#出力機器が消失したときの仮想midi) · [補正後の入力ログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/midi-input-after-latency-fix.iPR3fT/input-timing-summary.txt) |
| 機器の切替と音声入力 | 試作内の機器再選択、集約装置の消失・再接続、CPAL入力の列挙・開始・停止と権限拒否、内蔵マイクからの実信号を確認した。[機器の切替](#出力機器の再選択と遅延補正) · [GUIからの復旧](#guiからの出力機器消失と再試行) · [内蔵マイクでの実音比較](#内蔵マイクでの実音比較) |
| プラグイン | 固定JUCEのヘッドレスAUとHALion Sonic VST3をロードし、状態復元とオフライン発音を確認した。[プラグインの追試](#ストリームの切断再接続とプラグインの追試) |
| 実音の録音・聴取 | 内蔵マイクでJUCEとCPALを録音し、音響試験用の素材で20 ms単位の音切れは検出されなかった。ユーザーが両経路の録音を聴き、意図した停止以外の音切れやクリックは聞こえなかったと報告した。[内蔵マイクでの実音比較](#内蔵マイクでの実音比較) |
| 外付け音声機器の物理切断・復帰 | 対象外・未実施。機材を用意できないため今回の試験から除外した。[今回の判定対象外](#今回の判定対象外) |
| 物理MIDI | 対象外・未実施。機材を用意できないため今回の試験から除外した。[今回の判定対象外](#今回の判定対象外) |

## 今回の判定対象外

2026-11-26（日本時間）。ユーザーの指示により、機材を用意できない外付け音声機器の物理的な切断・復帰と、物理MIDIの送受信・時刻・再接続を今回の受入から除外した。試験時の登録済みUSB MIDI機器4台はオフラインだった。対象機器を今後検証するときの接続・照合手順を保持する。[機器の記録](../../local/evidence/rust-prototype-cpal-2026-11-26/physical-readiness-latest.txt) · [実機での再開手順](#実機での再開手順)

## 現時点の判定

第1節で試験範囲を確定した計画に沿って、今回の判定を完了した。保管済みの候補・入力・実行証拠268ファイルと、音響試験の39ファイルのSHA-256を最終判定時に再照合した。[計画書の最終判定](../plans/rust-prototype-cpal-validation-plan.md#7-最終判定)

| 判定対象 | 結論と根拠 | 次工程に引き継ぐ条件 |
| --- | --- | --- |
| 試作から複数文書の大枠へ進む | **進行可**。GPU／CPUの切替、現行Releaseと一致する編集・保存、別起動、OSの日本語IMEとフォーカスを確認した。 | JUCE出力を使い、2文書の前面切替、編集対象、再生対象、IMEフォーカスを現行Mac版と照合する。[複数文書の大枠への判断](../decisions/0005-rust-multi-document-prototype.md) |
| CPALを実用の出力経路へ組み込む | **検証済みのmacOS arm64環境で、選択式の音声出力として組み込み可**。48 kHzの256／512 framesで再生・停止・再開、出力先の再選択、集約装置の再接続、コールバックPCM、SMF、仮想Core MIDIを照合した。内蔵スピーカーの48 kHz／256 framesでは録音の解析と聴取の両方で、JUCEと比べて音切れの悪化は見られなかった。 | 複数文書の大枠はJUCE出力で照合を始め、CPALは選択式の出力にする。今回の対象外は、外付け音声機器の物理切断・復帰と物理MIDI。[採用判断](../decisions/0005-rust-multi-document-prototype.md#cpalの出力経路) |

### 実機での再開手順

1. MacBookの蓋を開くか外部マイクを接続する。入力信号と聞こえる出力音量を確認し、同じ出力機器・音量でStageをGPU＋JUCEとGPU＋CPALから再生する。収録スクリプトにAVFoundationの音声入力番号とマイク名を渡すと、元のStageと追加素材を両出力から再生し、停止・再開を含む録音と描画ログを出力する。スクリプトは音声入力のピーク・RMS・クリッピング数を出力し、全サンプルがゼロならそこで終了する。蓋を閉じて採った以前の2本と、非ゼロのオフラインWAVでこの確認処理を試した。録音から音切れの有無を比較し、聴取結果を別に記録する。CPAL入力診断でも非ゼロのピークを採る。[音響収録スクリプト](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audible-stage.q04fTV/record-acoustic.sh) · [録音データの確認処理の試行](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-prototype-cpal/audible-stage.q04fTV/capture-validation.txt)
2. 着脱できる音声機器を接続し、試作GUIの起動時に `PRODUCER_PROTOTYPE_OUTPUT_DEVICE` で機器名を指定する。再生中の切断、出力先の再選択、再接続後の発音を両出力で確認する。MIDI機器の入出力を使える場合は、接続名、機器の配線、時刻を比較する方法を記録する。試作GUIでは `PRODUCER_PROTOTYPE_MIDI_OUTPUT` で送信先を指定し、両出力でNote On／OffとCC、Stopと音声出力切断による保持音の終了、機器の切断と再接続を確認する。
