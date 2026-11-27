# Rust再構築 F-18 Script TrackのProject間貼り付け

2026-11-27（日本時間）。F-17から引き継いだProject間のScript参照を対象にした。現行Mac版は `a4788270edaf7f785452203846cf51dbb68d2f4c` のクリーンな作業ツリーからビルドしたarm64 Releaseを作業領域へ複製した。実行ファイルのSHA-256は `cf5de7a3712a329fc8b72d42a6a64c9da37bafbd2c7b57ca12eb8760e2495a34`。macOS 15.8.3、SDK 15.5、JUCE 9.0.5を使用した。[比較版のコミットとハッシュ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/current-release.txt) · [F-17](rust-reconstruction-f-execution-2026-11-26.md#f-17-script-trackのmergeoverwriteと行全体のclipboard)

現行のTimelineはコピー元のProjectを保持し、別Projectに貼ると受け側の同名Scriptを大文字小文字を区別せず探す。未登録ならOSのファイル選択を開き、選んだScriptをProjectへ取り込む。選択を取り消した場合はScript参照だけを空にしたイベントを貼る。Rustでは共通のScript Trackメニューとショートカットからこの解決処理を呼び、ファイル選択に既存のrfd、取り込みに共用の `Session::importScript` を使う。複数のイベントが同じ参照を持つ場合は一度だけ解決し、貼り付け自体は文書の1回の履歴操作として確定する。[現行の参照解決](../../apps/desktop/src/Main.cpp) · [Rustの貼り付け操作](../../apps/rust-prototype/src/gui/timed_tracks.rs) · [C ABIの参照解決](../../apps/rust-prototype/bridge.cpp)

検証入力は `Run` を持つScriptと、空のScript Trackを持つ別Projectを現在のファイル形式モジュールで生成した。登録済みケースは受け側に異なるGUIDの `paste probe` を置き、別の2ケースでは未登録の状態から取り消すか、独立の `Chosen.spp` を選んだ。展開候補のC ABIで3件とも1,536／1,536 tickの `Run` を保存し、参照は順に `paste probe`、空、`Chosen Probe`。Undoで元の空行に戻り、Redoの保存を別セッションで開いた。[作業領域と生成ソース](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/work-path.txt) · [展開候補のC ABIの3ケース](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/expanded-c-abi.log)

Rustの1280 pt・Retina 2倍の通常画面では、Scriptの右クリックでCopyし、別Projectを開いてPaste → Mergeを実行した。未登録ProjectではOSの選択画面のCancel後、1,536／1,536 tickに参照なしの `Run` を保存した。次の拍で `Chosen.spp` を選ぶと2,304／2,304 tickに `Run` を置き、Project Treeで `Chosen Probe` が選択された。取り込んだScriptは入力とバイト一致した。登録済みProjectでは選択画面を経ず、1,536／1,536 tickに別GUIDの `Target Script.spp` を参照する `Run` を保存した。[GUIの保存値](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/gui-saved-events.log)

保存した2つのProjectを展開候補の別プロセスで開き、JUCE 48 kHz／512 framesで自然終了まで再生した。登録済みでは1,536 tickで `from target`。未登録から保存した方は1,536 tickで割当を求める診断を出し、2,304 tickで `from chooser`。期限超過は両方0件だった。現行C++版は後者の作業コピーを別起動し、通常のTransportから再生して、2件の呼び出しと1件のエラー、最後の物理／論理2,304 tickの `from chooser`、6,144 tickでの自然終了を確認した。[展開候補の別プロセス再演奏](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/expanded-replay.log) · [現行C++版の再演奏診断](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/current-replay.json)

現行C++版 `a4788270` の通常画面を前面にし、Runセルを選択して右クリックからコピーした。未登録Projectで3拍目へ結合してファイル選択を取り消し、4拍目では `Chosen.spp` を選択した。Projectを保存して読み直すと、物理／論理1,536 tickの空参照と2,304 tickの `Chosen Probe` があり、Routine `Run`、配送フラグ4を含めてRust版の保存値と一致した。取り込んだScriptは選択元とバイト一致した。C++版で保存したProjectを展開Rust版の別プロセスで再演奏し、1,536 tickの空参照の診断、2,304 tickの `from chooser`、6,144 tickの自然終了、JUCE 48 kHz／512 framesで音声処理期限超過0を確認した。[現行版とRust版の保存値](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/f18-current-gui-saved-events.log) · [Rust版での再演奏](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/f18-current-gui-replay.log) · [現行版の作業コピー](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/f18-current-gui-path.txt)

登録済みProjectの最初の試行では保存SGPが空のままだった。残っていた比較用プロセスを終了し、Rust版の試験と同じコピー元・空のSegment・`Target Script.spp` の組で再実行した。右クリックメニューの結合で、ファイル選択を経ずに3拍目へ `Run` が入った。編集メニューから1回ずつUndo／Redoし、Project保存のSegment確認でYesを選んだ。保存値は物理／論理1,536 tick、`paste probe`、配送フラグ4で、SGPはRust版の `52cc15dcb4497b5c25d4e2bb08ecf5723def3aa50b0f068cbbf3db5dd430bf82` とバイト一致した。別起動の現行C++版でTransportの先頭から再生し、1,536 tickの `from target`、6,144 tickでの自然終了、呼び出し1件・Scriptエラー0件を確認した。F-18の3分岐の比較を受け入れた。[保存SGP・設定・再演奏ログ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/f18-registered-exact-path.txt)

## G-11 クリーン構成、ZIP展開と範囲WAV

最新の作業ツリーの対象ソース、固定JUCE、Cargo.lockを別パスへ固定して、C++版とRust版のarm64 Releaseをクリーン構成した。初回CTestはスナップショットに `legacy/windows/Q1DlsOracle` の既存fixtureが入っておらず8件が失敗した。同じコミットからfixtureを補い、全158件を再実行して成功した。Rustは固定依存で3件成功した。ZIPを展開して署名と2バイナリのバイト一致を確認し、Launch Servicesから起動して900×548 ptのメイン窓とGPU描画を確認した。[ビルド入力一覧](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/clean-source.sha256) · [CTest](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/clean-ctest.log) · [Rustテスト](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/clean-rust-test.log) · [ZIPと実行ファイルのSHA-256](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/clean-package.sha256) · [展開候補の起動](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/expanded-launch.log)

同じ展開候補と `a4788270` の現行C++版で、S2 Stage、S3 Host、S4 Embedded／External、S5 Scene Arrangement、S6 Scene Restoredをそれぞれ別の作業コピーから48 kHzで範囲出力した。6本すべて現行版および候補117の基準ハッシュと一致した。展開候補のStageをJUCE／CPALの各256・512 frames、48 kHzで約1.8秒ずつ試し、4試行とも有音、期限超過・コールバック欠落0、停止後のピーク0を確認した。512 framesの短時間の計測は終了直前の観測時刻に1ブロック差があった。描画負荷と演奏収録の統合比較は引き継ぐ。[6範囲WAVの比較](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/expanded-regression.json) · [Stageのコールバック](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/expanded-stage-probes.log)

S1は展開バイナリと一致する試験用バンドルで、通常のOpenパネルからClose Studyを開いた。起動引数でProjectを指定した試行はメインスレッドがファイルの `open` で待機し、通常のOpenからは読み込めた。Retina 2倍・900 pt・GPU＋JUCEで2文書を上下に並べ、AlphaのMIDI 69を0→768 tick、BravoのMIDI 74を3,072→3,840 tickに動かした。Bravo編集時も再生元はAlpha。BravoのUndo／Redoを通し、2本の保存SGPは候補83で照合した現行版チェックポイントとバイト一致した。別プロセスで2文書・Bravoの選択と作業状態が復元された。[S1保存値と描画ログ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/s1-gpu-current-saves.log) · [S1の再生元](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/s1-gpu-playback.log)

## G-11 同じ展開候補でのS1〜S6通常操作

実行ファイル `df6ba51b6176bdd6d37b5c11777691f0a45a51119c24c014e9a56d39adc8f282` の展開候補をケース別に起動した。試験用バンドルの実行ファイルとブリッジが展開元にバイト一致することと署名を確認した。別起動の再演奏はJUCE出力、内蔵スピーカー、48 kHz／512 frames。作業用ストレージからの起動時にファイルを開く操作が待機したケースでは、素材の相対配置を保って一時領域へ複製した。120ファイルの保存物・設定・ログ・収録をRTL9210B-CGへ保管し、コピー後のSHA-256を照合した。設定とログには操作時の絶対パスを保持した。[試験結果と保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-normal-validation-path.txt) · [保存とコールバックの照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-normal-saves-and-playback.log)

| ケース | 通常画面から行った操作と確認した結果 |
| --- | --- |
| S1 | Retina 2倍の900／1280 ptで、GPU、明示CPU、`WGPU_BACKEND=vulkan` によるGPU初期化失敗後のCPUを確認した。6条件すべてでAlphaとBravoを前述の位置へ移動し、BravoのUndo／Redoを経て保存した。12本の最終SGPは候補83で採った現行版の2つの保存値と一致した。Bravo編集中の再生元はAlphaで、音声処理期限超過は0。別起動では6条件で2文書とBravoの選択を復元した。[幅・描画経路・再生元](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/s1-renderers.log) |
| S2 | StageのQuantizeで長さを変更し、Edit VelocityのOffsetを始点−20／終点−40にして保存した。保存SGPは現行版のDuration／Offsetの結果と一致した。別起動で通常のPlayから24秒・18,432 tickで自然終了し、DLS 1,011,000、Wave 504,000 framesを確認した。 |
| S3 | HostのToneを右クリックし、PropertiesのPerformanceでAttenuationを−9.0→−6.0 dBに変更した。保存SGPは現行版と照合済みの候補115の保存値と一致した。別起動で通常のPlayから2秒で自然終了し、DLS 15,719、Wave 4,800 framesを確認した。 |
| S4 | StylePlayerでSeedを321→322に変更し、RecomposeしてProjectを保存した。生成したSGPは現行版のSeed 322の結果と一致した。別起動の通常のPlayから手動停止まで7.019秒、DLS 18,000 framesを確認した。 |
| S5 | Scene ControllerのStartSceneを実行し、Wave/MIDI Export ToolbarのFileOutput Buffersで2本を収録した。Project保存後に別起動し、作業状態の復元と同じRoutineからの再演奏・再収録を確認した。別起動では2秒で自然終了し、DLS 36,000 framesだった。 |
| S6 | Sceneの参照を欠落させ、相対位置に戻してTreeのRetry Referenceで開いた。Scene Releasedへ改名し、PROと同名のディレクトリで保存先を競合させた。警告後、元の7ファイルのSHA-256が一致することを確認して保存を再試行した。12 bytesの `Broken.sgp` では `RIFF chunk exceeds container` が出てScene Releasedを保持した。別起動でScene Releasedと参照を復元し、通常のPlayから2秒で自然終了してDLS 36,000 frames、Buffer別の2本を確認した。[保存失敗後の入力照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/s6-save-retry.log) |

S2〜S6の別起動後のコールバックで処理期限超過・外部コールバック欠落・MIDI監視欠落は0だった。S5の初回と別起動、S6復旧後の各2本、計6本を独立したWAV読み取りで照合した。48 kHz・16 bit・ステレオの先頭発音から各96,000 framesについて、直接音 `8b8c052e9908d7d80f55fd3c8f9848a1857f85d979b5ab2a6bf9efab8e12130f`、Send先 `306df6d5e0fad4c48018d6c7bd748f166a6b0ebc11d3d058e8f291142eb81c54` と、G-06で得た現行版の照合値に一致した。[6本の収録PCMと先行無音](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-buffer-audio.log)

### 最新現行C++版でのS1の直接比較

`a4788270` の同じReleaseをRetina 2倍・1280 pt、内蔵スピーカー・48 kHz／512 framesで起動し、元のClose Studyの別コピーを開いた。2窓を上下に整列し、AlphaのMIDI 69を0→768 tickへ移動して保存した。Alphaの先頭再生中にTreeからBravoを選ぶと、前面はAlpha、現在の演奏はAlpha、次回対象はBravoだった。下のBravoのMIDI 74を3,072→3,840 tickへ動かし、Bravoが前面になった後もAlphaの演奏が続いた。停止後はBravoが次回対象になり、出力ピークは0だった。Bravoの移動・Undo・Redoの3保存点でAlphaのファイルを保持し、合計4保存点がG-05の基準に一致した。AlphaとBravoの最終SGPは展開Rust候補の6描画・幅条件すべてとバイト一致した。[入力・保存値・Transportの記録](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-current-s1-path.txt)

現行版ではViewから開いたPropertiesがBravoを示した。子窓の最小化でAlphaが前面と次回対象になり、WindowメニューからBravoを復元するとBravoが両方に戻った。Project指定なしの別起動ではClose Studyが畳まれたTreeとして復元された。これは現行版の `restoreLastProject` が `collapsedTree` を指定する動作に対応する。Treeから両文書を開き、Bravoの再演奏でSegmentRefの起動と出力信号を確認した。展開Rust候補は別起動で両方の文書窓とBravoの選択を復元する。起動直後の文書窓の扱いを比較結果として記録した。[現行版の復元入口](../../apps/desktop/src/Main.cpp#L2635)

### 展開Rust候補の日本語IMEとAccessKit

同じ署名済み展開候補で、macOS日本語ローマ字入力を使い、Retina 2倍の900／1280 ptでGPU・明示CPU・GPU初期化失敗後のCPUをそれぞれ確認した。名前欄で末尾の `o` を選択し、変換中は `日本語` が欄内で強調表示された。6条件でEscによる取消し、`Bravo` の復帰、Timelineへのフォーカス復帰を確認した。取消し後に保存したAlpha／Bravoは、元入力とバイト一致した。6条件で次の変換を確定して保存し、別起動後にAccessKitの名前欄、Timeline、Treeの選択が `Brav日本語` になることを確認した。確定後のSGPは6条件でバイト一致した。別プロセスの読み取りでは61,440 tick、元の2音の時刻・長さ・音高・Velocity・PChannelを保持した。入力イベント中のTransportは停止していた。[6条件のログ・保存物・展開候補の照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-ime-verified-path.txt)

900 pt GPUでは確定後にAlphaへフォーカスを移して先にAlphaを保存した。その時点のBravoのSGPは元のハッシュを保持した。Alphaに保存された差は、埋め込まれたBravo参照の表示名が `Bravo` から `Brav日本語` へ更新された箇所だった。Bravoを前面にして別途保存した。別起動後のTabで名前欄からFileメニューへ進み、Shift＋Tabで名前欄へ戻った。OSの独立した候補ウィンドウの位置計測と、6条件別の全キーボード順は追加照合に残す。

### S5の通知とS6の診断行

2026-11-28（日本時間）に、同じ展開候補・Retina 2倍・1280 ptでS5とS6の追加操作を確認した。S5の通常のScript Designerから `StartScene` を実行すると、Message Windowに `Scene 日本 12`、384 tick／frame 12,000の `Track early 8`、768 tick／frame 24,000の `S5 verified 8` が出た。S6はSceneファイルだけを別の場所に移して開いた。TreeのUnavailableと、`StartScene` の5行目 `Scene.Load` に対するファイル欠落の診断を確認した。元のファイルを同じ相対位置に戻し、TreeのRetry Referenceから復旧して同じRoutineを再実行した。S5と同じ通知と、384／768 tickの12,000 frames間隔が出た。両ケースはJUCE・48 kHz／512 framesで2秒、DLS 36,000 frames、処理期限超過と欠落0で自然終了した。[観測した画面表示の転記、入力、コールバックログ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-script-messages-path.txt)

## G-11 Stageの描画・音声・仮想Core MIDI

G-08と同じStage、DLS／Wave、内蔵スピーカーを使い、展開候補の診断入口からJUCEとCPALの48 kHz／512 framesで24秒、18,432 tickの自然終了まで再生した。各経路でDLS 1,008,000、Wave 504,000 frames、音声処理期限超過・外部コールバック欠落・MIDI監視欠落0、停止後ピーク0を確認した。両経路の演奏SMFはWGUI-17の `ce590024dedc4f2bee69a767564e5f60a572ed2c83c9100497243123af90ef7a` とバイト一致した。仮想宛先は2バイトのProgram Changeを含む419件の順序と値が両経路およびG-08と一致した。仮想ソースからのNote On、CC11、Note OffはJUCEで180／254／336 tick、CPALで172／254／328 tickに受信し、値と順序が一致した。[入力・収録・受信ログの保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-stage-midi-path.txt) · [SMF・受信内容・コールバック照合](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-stage-midi-verify.log)

同じ展開候補、Stage、DLS／Wave、内蔵スピーカーで、Retina 2倍・900／1280 pt、48 kHz／256・512 framesの12条件を計測した。アプリの診断入口で再生・停止・再開と、再生中のスクロール・ズームを繰り返した。描画p95はGPU＋JUCEが7.766〜9.094 ms、CPU＋JUCEが24.896〜31.528 ms、GPU＋CPALが6.534〜7.752 msだった。最大callbackは1.010 ms、全試行で音声処理期限超過、外部コールバック・MIDI監視・Wave読み込みの欠落0、停止後のピーク0だった。[各条件の計測値](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-stage-performance-summary.json) · [採取したログと実行手順の保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-stage-performance-path.txt)

現在の機器一覧で内蔵マイク、内蔵スピーカー、EV2785のHDMI出力を確認した。Core MIDIの一覧にはネットワーク、無効なIAC、Bluetoothのドライバーがあり、物理MIDI機器の接続は確認できなかった。外部音声機器の物理切断・復帰と物理MIDIは機材の用意、展開候補の実音は録音と聴取で判定する。[音声機器一覧](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-audio-devices.json) · [Core MIDI機器一覧](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-physical-midi.txt) · [試作時の対象外と実機手順](rust-prototype-cpal-2026-11-26.md#今回の判定対象外)

### 内蔵マイクの録音と再開条件

2026-11-28（日本時間）にG-10と同じStageと持続音素材を使い、G-11の展開候補で内蔵マイクの実音収録を開始した。内蔵スピーカーを0.18にし、初回のGPU＋CPAL、48 kHz／256 framesでは、再生・停止・再開とコールバックの非ゼロ出力、期限超過0を確認した。録音プログラムのマイク要求はmacOSで `com.openai.codex` の許可待ちになり、9秒設定の入力からWAVが生成されないまま待機した。録音プロセスを終了し、音量0.0と消音への復元を試験前後の一覧で照合した。次回は録音の起動元に対する許可を確認し、両音声経路を録音してから聴取する。[音声コールバック・許可待ち・音量復元の記録](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g11-acoustic-path.txt)

### 次の外観照合

900 ptのClose StudyでSegment/Motif Triggerの `Embedded Cue` と `External Cue` が重なり、1280 ptのScene Arrangementでも隣接するLyricが重なった。現行版の両トラックは、次の表示項目の開始位置を右端の上限としてラベルを描画する。実機でその境界のクリック先を採取し、RustのTimelineの描画と入力に反映する。横スクロール・縮小・選択・履歴と、S1・S5の保存と再演奏で影響を確認する。[現行版のTrigger](../../apps/desktop/src/editors/Timeline.cpp#L7490) · [現行版のLyric](../../apps/desktop/src/editors/Timeline.cpp#L7719) · [Rustのイベント描画](../../apps/rust-prototype/src/gui/paint.rs#L1410) · [描画と入力の座標計算](../../apps/rust-prototype/src/gui/timed_tracks.rs#L304)
