# G-12 Timelineの隣接ラベルとクリック先

2026-11-28（日本時間）。比較基準は現行Mac版 `a4788270edaf7f785452203846cf51dbb68d2f4c` のmacOS arm64 Release。C++側の製品・モジュール・試験・ルートCMakeに未コミット差分はなく、比較用アプリの実行ファイルのSHA-256は `cf5de7a3712a329fc8b72d42a6a64c9da37bafbd2c7b57ca12eb8760e2495a34`。macOS 15.8.3、Retina 2倍、JUCE 9.0.5で照合した。[比較基準とG-11の観測](rust-reconstruction-script-paste-2026-11-27.md#次の外観照合)

現行版のTimelineでは、隣接するTriggerとLyricの境界で左のラベルを切って描く。Rust版は描画順に各時刻の区間を求め、次の時刻とビューの右端をラベルおよび非拍単位のポインター選択に使う。同じ時刻にある項目は一つの区間を共有し、Markerの上下の行は独立して扱う。TriggerとScriptの拍単位選択と、AccessKitが公開する完全なラベルを維持した。タイムイベントの共通部品は文字組みと字形の右端を制限し、GPUとCPUで同じ輪郭を描画する。[現行のTrigger](../../apps/desktop/src/editors/Timeline.cpp#L7490) · [現行のLyric](../../apps/desktop/src/editors/Timeline.cpp#L7719) · [Rustの区間](../../apps/rust-prototype/src/gui/timed_tracks.rs#L304) · [Rustの描画](../../apps/rust-prototype/src/gui/paint.rs#L1407)

| ケース | 操作と結果 |
| --- | --- |
| S1 Close Study、Bravo | 現行版の単独Segmentでは境界左で第2拍、右で第3拍のTrigger Propertiesが開いた。RustのProject作業コピーを900 ptのGPUで起動し、境界左右の右クリック → Propertiesで `Embedded Cue` の768／768 tickと `External Cue` の1,536／1,536 tickを確認した。縮小し、水平スクロールバーを右へ動かした後も、右側から `External Cue` の同じ値を開けた。取消しとProject保存の後、AlphaとBravoのSGPは入力とバイト一致した。通常のPlayとStopで音声コールバックの非ゼロ出力78,716 frames、停止後のピーク0、処理期限超過・欠落0を確認した。 |
| S5 Script Audition Proof、Scene Arrangement | 現行版の1280 ptで、境界左をダブルクリックすると `Scene cue` の1小節1拍、右では `日本 Beat Cue` の1小節2拍を開いた。Rustの1280 pt・明示CPUでは同じ左右の項目を右クリック → Propertiesから開き、0／0と768／768 tickを確認した。両版で右側だけを `boundary cue` に変更し、保存したSGPのSHA-256は両方 `357a600ebddd5b68f1ace2e833e0c7ab68ed26d7c5e6dece7bde61eb4506e842`。RustのUndoは編集前、Redoは編集後のSGPとバイト一致した。独立したRIFF読み取りで左の歌詞とタイミング、配送フラグ16、その他のチャンクの保持を確認した。 |

現行版は通常のTransportで `Lyric: boundary cue` と768 tickのScript通知を表示し、2秒で自然終了した。Rustは保存した設定から900 ptのCPUで別起動し、TreeのScene Arrangementの選択と2件のLyricを復元した。通常のPlayで3,072 tick・2秒まで進み、JUCE 48 kHz／512 framesのコールバックは非ゼロ出力35,439 frames、DLS 36,000 frames、処理期限超過と欠落0、自然終了後のピーク0だった。両版で編集後に書き出した0〜3,072 tickの48 kHz・16 bit・ステレオWAVは、編集前の現行版を含め96,000 framesでバイト一致した。WAVのSHA-256は `d2a988f6125175f37bf1b7f06935d5ff5805761ab1715225e1a9cf2b7f7b9faf`。[独立RIFF検査と保存点](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g12-lyric-checkpoints.log) · [入力、WAV、コールバックと保存物](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g12-work-path.txt)

新規ディレクトリでarm64 Releaseを構成した。入力ソースは上記コミットにF-18とG-12のRust試作差分を適用したスナップショットで、固定JUCEとSHA-256照合済みのGeneralUser GSを使用した。CTest 158件、Rust 4件が成功し、展開したZIPの署名を検証した。ZIPのSHA-256は `6a20e541b158e9ea1f3440fcbd522412bebd5b9742d081daed5675f5a8ddb301`、Rust実行ファイルは `608bbe6d2eec567ca4ff50a069fe522f4263a27a22440b0b2ccee85e145c2617`。外部ディスクからの直接起動でLaunch Servicesが `-10810` を返したため、実行ファイルと署名を照合した展開アプリのコピーを一時領域から起動し、Project作業コピーは外部ディスクで扱った。現行版と同じ入力でS2〜S6の範囲WAV計6本もバイト一致した。[構成・ソース差分・署名・WAV回帰の保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g12-work-path.txt)

CT2000X8に配布候補、ソース差分、入出力、ログを複製した。187ファイルのSHA-256を作業ディスクと照合し、保管先の展開アプリの署名も検証した。[保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g12-archive-path.txt)

## 次の照合

歌詞欄で現行版はmacOSクリップボードから選択文字列を置換できた。Rustの同じ欄では通常の文字入力・履歴・保存は通り、Command＋Vで選択を置き換えられなかった。次は共通テキスト入力欄のCut／Copy／Pasteを現行版と照合し、日本語選択範囲の置換、IME変換中のキー、TimelineのClipboardと文書別履歴を再試験する。展開物での追加操作、音響録音・聴取と物理機器の再開条件も引き継ぐ。[音響録音と機器一覧](rust-reconstruction-script-paste-2026-11-27.md#内蔵マイクの録音と再開条件)
