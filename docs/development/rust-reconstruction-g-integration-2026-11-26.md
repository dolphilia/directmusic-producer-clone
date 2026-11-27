# Rust再構築の統合比較と配布試験

## G-01 Stageの描画と音声コールバック

候補77をRetina 2倍のMacで実行した。実行ファイル `198059f5674eb22a83cf295d54ed873aae34a071041b755c04f55055fd9f802d`、ブリッジ `4ffdb2e0740864dc6d99385f393e90ce4086e1535b8320c4ffef525f4eba169a`。WGUI-17-01のStageを相対配置ごと各試行へ複製し、内蔵スピーカー・48 kHz／512 framesと既存DLS／Waveを共通にした。計測用の操作は通常と同じPlay／Stop・スクロール・ズームを呼ぶ。900／1280 pt、GPU＋JUCE・CPU＋JUCE・GPU＋CPALの各条件を1回実行し、描画の経過時刻とViewportの変化を記録した。

| 幅・条件 | 停止中の描画p95 | 再生中の描画p95 | 再生中のスクロール・ズームp95 | 最大callback |
| --- | ---: | ---: | ---: | ---: |
| 900 pt・GPU＋JUCE | 7.049 ms | 6.997 ms | 6.938 ms | 1.683 ms |
| 900 pt・CPU＋JUCE | 22.424 ms | 22.607 ms | 24.643 ms | 1.693 ms |
| 900 pt・GPU＋CPAL | 7.053 ms | 7.084 ms | 7.770 ms | 1.726 ms |
| 1280 pt・GPU＋JUCE | 7.425 ms | 7.000 ms | 7.676 ms | 0.944 ms |
| 1280 pt・CPU＋JUCE | 25.009 ms | 27.570 ms | 31.388 ms | 1.212 ms |
| 1280 pt・GPU＋CPAL | 7.441 ms | 7.413 ms | 6.935 ms | 1.324 ms |

全6試行で音声処理期限超過、外部コールバック欠落、MIDIモニター欠落は0。最後の停止後はplaying false、ピーク0。候補77の途中比較として採用し、配布候補とその素材で追試する。音響録音と聴取は別の判定項目で扱う。[署名済み候補77](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/candidate-77) · [入力コピー、計測ログ、集計](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/stage-perf-77)

## 機材と物理接続の確認条件

11月26日午後にMacBook Proの内蔵スピーカーとマイク、EV2785のHDMI出力、外部ヘッドフォンの出力を確認した。蓋は開いている。Core MIDIに登録されたMPK mini 3、MODX、AG06/AG03、KOMPLETE KONTROL A61は4台ともオフライン。試作の物理切断・復帰と物理MIDIは、機材を用意できないため当時のユーザー合意で対象外にした。今回の統合での物理送受信・再接続と外付け音声機器の物理抜き差しは、対象機種の用意と操作できる時点を確認して再開する。仮想Core MIDI、内蔵マイク録音、ソフトウェアによる出力機器の再選択は独立して進める。[今回の機器一覧](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/equipment/physical-midi.txt) · [試作時の対象外と実機手順](rust-prototype-cpal-2026-11-26.md#今回の判定対象外)

## クリーン構成の途中確認

候補76の構成ではコンパイル中に編集中のソースが変わったため、候補78は元の作業ツリーから独立した固定入力で作り直した。JUCEは9.0.5の固定commit `d60b7a78030661574a615b586d9325ba7a7fa7dd`、親commitは `9bda6a5216a78ff7fe41eeac6b5ebfc8cd96bb11`。差分と未追跡ソースを含むスナップショットとファイル一覧を採取し、ビルド後に固定入力のハッシュを再照合した。クリーン構成・Releaseビルド、CTest 156件、Rustテスト3件、ZIP展開、展開バンドルの署名検証を確認。ZIPのSHA-256は `7ef575316f5b526b06f444ecfd09cfe8d1c13b8acc76e849333595057e19cf2a`。展開した実行ファイルは `d45f4bbc9c705d02eaec08d12f2ab02e0033918e83daefe4b7661c0d0b475d1c`、ブリッジは `bc9172da63c514fa43a513edf4e2786edfdcabb57accb3059039b6c5a7ee16ee`。[候補78の固定入力、構成、テスト、署名、展開](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-78)

## G-02 展開した候補78のS1と範囲書き出し

Close Studyを6組に複製し、Retina 2倍の900／1280 ptでGPU、明示CPU、Vulkan指定の初期化失敗からのCPU切替を試した。JUCE、内蔵スピーカー、48 kHz／512 frames。初回の自動操作はTimelineの行位置がずれており、移動前のSGPを保存していた。座標を実際の描画から採り直し、各保存物をその場で比較する手順で6構成を再実施した。AlphaとBravoの移動とBravoのUndo／Redoの4保存物が全構成で既存の現行版基準とバイト一致した。Alpha再生中のBravo選択と編集、停止・保存・通常終了を確認し、期限超過と監視欠落は6構成とも0だった。既存の2文書基準は更新前の現行バンドルによる保存物。最新の現行バンドルでの同操作、展開候補のIMEと別起動復元は引き続き照合する。[第5節の比較値](rust-reconstruction-ab-2026-11-26.md) · [誤った操作の初回ログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-78/s1-matrix) · [再実行の保存物とGUI](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-78/s1-matrix-retimed)

S2 Stage、S3 Host、S4 EmbeddedとExternal、S5 Scene Arrangement、S6 Scene Restoredの6件を別々のProjectコピーから48 kHzで範囲書き出しした。比較側は最新現行バイナリ `29038faa5aaf759ee952b4f149fc13f634881c581278e59a454748f2cffa86c2` とStandard Stereo、組み込み音源。現行の書き出し診断は最初に解決したSegmentを対象にするため、診断用のPROコピーは対象Segmentの項目を先頭に移した。全6件のWAVがバイト一致した。各ケースの開始・終了tick、入力、保存物と両版のSHA-256は実行結果に記録した。この診断の判定は範囲書き出しを対象とする。候補78以降の変更を取り込んだ最終ビルドでの通常GUI、別起動、演奏収録、追加ケースを続ける。[比較した現行バンドルとソースの照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/current/soundfont-shared) · [6件の入出力と比較表](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-78/regression/results.json)

## G-03 展開候補の音響録音と仮想Core MIDI

- 候補78の展開バンドルを使い、内蔵スピーカー・48 kHz／256 frames、Retina 2倍、GPU 1280 ptでStageを再生した。内蔵スピーカーは試験前に消音されていた。Core Audioでスピーカーの音量を0.18にして試験し、終了時に音量0・消音を復元した。既定のヘッドフォンの音量と消音は同じままだった。元のStageをJUCEとCPALで各1回、持続音を使う試作時のStageを各2回録音。内蔵マイクは44.1 kHzモノラル、全6録音は各396,900 frames、入力の時刻欠落、クリッピング、出力コールバックの期限超過・欠落は0だった。持続音の4録音で停止に対応する1.16〜1.18秒を記録し、550〜780 Hzの帯域で連続する発音区間の20 ms窓854個が全て解析閾値を上回った。ユーザーによる聴取は確認待ち。[再生条件、録音とコールバック](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-78/acoustic-speaker) · [帯域解析](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-78/acoustic-speaker/comparison.txt)
- 同じ展開バンドルでStageを48 kHz／512 framesで自然終了まで再生した。入力コピーと仮想MIDI宛先を各出力で用意し、JUCEとCPALともに終了tick 18,432、DLS 1,008,000 frames、Wave 504,000 frames、コールバック期限超過0、仮想宛先が受けた467パケットの内容と順序が一致した。別の仮想ソースから送信したNote On、CC11、Note Offは両経路で音楽位置順に受信した。演奏SMFはJUCE、CPAL、WGUI-17-01から引き継いだ基準がバイト一致し、SHA-256は `ce590024dedc4f2bee69a767564e5f60a572ed2c83c9100497243123af90ef7a`。切断・復帰の試験は別項目として扱う。[仮想入出力、SMF、比較と操作ログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-78/midi-stage-verified)
## G-04 受入条件と証拠の対応

現行ソースの照合は親commit、追跡差分、現行の未追跡ビルド入力4件を使った。RustのWave PropertiesとSecondary Toolbarの変更はRust側に閉じている。2026-11-26の最新現行Mac版は引き続きarm64 Release `29038faa5aaf759ee952b4f149fc13f634881c581278e59a454748f2cffa86c2`。新しいCaseで比較する際は、旧候補で採ったデータと新しい操作結果を混同しない。[現行の固定バンドルと差分](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/current/soundfont-shared)

| 段階・比較範囲 | 照合した操作と証拠 | 続きの検証 |
| --- | --- | --- |
| A・B、WGUI-08・09／S1 | 2文書のTree・Properties・前面・再生対象、別名保存、保存／破棄／取消し、別起動。日本語IMEとAccessKit、GPU／CPU／初期化失敗、900／1280 pt。最新現行版でもAlpha・Bravoの4つの保存値が一致。[A・B](rust-reconstruction-ab-2026-11-26.md) · [最新現行版での2文書と保存](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/current/s1-latest-83) | 候補83のIME・AccessKit・復元はG-05で確認済み。後続の候補で再比較し、日本語ラベルとTree・ツールバーの追加設定を確認する。 |
| C、WGUI-10〜12／S2 | Sequence、拍子とTempo、ノートとCC、履歴、境界・ループ・Transition、演奏WAV／SMF、仮想MIDI。新たにSecondaryの1番と99番を実機で確認。[Sequence](rust-reconstruction-c-sequence-2026-11-26.md) · [Transport](rust-reconstruction-c-transport-2026-11-26.md) | 候補92でSecondary独立窓・Motifの別起動を追加確認。Vertical表示、DurationとVelocity Offsetの個別操作、録音オーバーダブが残る。 |
| D、WGUI-13／S3 | DLS作成と鍵盤、Wave PCMとLayer、Tree配置、別プロセスの参照と再演奏、Clock／Music Timeの時刻欄。[Dの記録](rust-reconstruction-d-band-2026-11-26.md) | 候補94・95でLoopのスピン、Performanceのスライダーと保存・再演奏を追加確認。Range、継続・ストリーミング設定の画面回帰が残る。 |
| E、WGUI-14・15／S4 | Style／Partの共有と独立化、内蔵・外部Patternの保存と演奏、Variation Choices・ChordMap、Seed、Motif重ね再生・個別停止。[Eの記録](rust-reconstruction-e-style-2026-11-26.md) | 候補98でPattern Trackの色選択・保存・再演奏を追加確認。複数Display、StylePlayerの補助枠、Patternの先行試聴と複数Style・有限ループが残る。 |
| F、WGUI-16／S5・S6 | Script・通知、Parameter、Container、ToolGraph、AudioPath、2本のBuffer別PCM、復旧と保存再試行。SoundFont、VST3／AUv2の別起動と発音、監視とHelp。[Fの記録](rust-reconstruction-f-execution-2026-11-26.md) | WGUI-16の修飾ドラッグ・重なりと配送の個別照合、追加の音源と設定、Helpの両版での操作比較、汎用プラグイン編集。 |
| G、WGUI-17 | 候補78のクリーン構成・展開、6構成のS1、S2〜S6の範囲出力、仮想MIDIと実音録音。候補83のソース固定、クリーンビルド、展開を完了。[候補83の成果物とログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-83) | 候補83のS2〜S6通常操作はG-06で確認済み。後続の展開候補の回帰と追加ケース、聴取、物理MIDIと外付け音声機器の切断・復帰が残る。 |

候補83のZIPは `b84a0274212cca612ed16a6b1a7817ad97a53b6476bd6cfae948af2d5d63c4bc`。展開後の実行ファイルは `72505487437d9a1521bb0752b4c9bafc5c672e3022f3587e6cc3bcc2d8bafc0e`、ブリッジは `7e1f977fd4304210bca97a8dbcfc878c54995deff2da06ff4b13e77a6de582f2`。CTest 156件・Rustテスト3件と署名を確認した。候補78の採用済み録音・書き出し・S1の保存物・ZIPはCT2000X8へ複製し、元ファイルとの比較と展開バンドルの署名検証を済ませた。[候補78の保管先の索引](../../local/evidence/rust-reconstruction-2026-11-26/clean-78-archive) · [候補83の展開後ハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-83/extracted.sha256)
## G-05 展開した候補83の2文書・IMEと範囲回帰

最新現行ReleaseでClose StudyのAlphaとBravoを整列し、AlphaのMIDI 69を0→768、BravoのMIDI 74を3,072→3,840 tickに編集した。Bravoを選択・編集している間もAlphaを演奏し、Stop後の次回対象はBravo。BravoのUndo／Redoを含む4つのSGPは既存の基準とバイト一致した。初回はドラッグ距離が1拍でなく1小節だったため、別の証拠として保管した。展開候補83で同じ4つのSGPをRetina 2倍の900／1280 pt、GPU・明示CPU・初期化失敗からのCPUで保存し、全24ファイルが最新現行版とバイト一致した。JUCE・内蔵スピーカー48 kHz／512 frames、6試行の期限超過0。[最新現行版の2文書試験](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/current/s1-latest-83) · [展開候補の6構成](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-83/s1-matrix-retimed)

IMEは展開候補と署名・実行ファイル・ブリッジのSHA-256が同じローカルコピーを作り、LaunchServicesから起動した。バンドルIDと署名は変更していない。6構成でBravo名を部分選択し、OSの候補ウィンドウ位置とAccessKitの候補 `日本語` を確認。Escで取り消し後の両SGPは入力とバイト一致した。変換・確定後にAlphaへフォーカスを戻して保存してもBravoは保たれ、Bravoを前面にしてSaveすると別プロセスで `Brav日本語` と元のノートを確認できた。各試行後に入力ソースを復元した。[同一バイナリの確認、6構成のAccessKitとIME、保存値](/Users/dolphilia/github/directmusic-producer-clone/local/rust-clean-83-ime.rfu7PG) · [6試行の結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-83/ime-verified.log)

候補83のS2〜S6の6範囲出力は、候補78と同じ入力・設定・最新現行Releaseで再実行した。全6本が最新現行版および候補78とバイト一致した。[候補83の範囲出力比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-83/regression/results.json)
## G-06 展開した候補83のS2〜S6通常操作

候補83の同一展開バンドルから各Projectの別コピーを開いた。実機画面はRetina 2倍。通常再生はJUCE・内蔵スピーカー・48 kHz／512 frames。保存値、復元、音声条件をケースごとに記録した。

| ケース | 通常操作と結果 |
| --- | --- |
| S2 | StageのMIDI 49をTimelineの右クリックからQuantize to Snapし、開始を10,800→10,752 tick、長さを768 tickにした。保存、Undo、Redoは既存の現行版保存値とバイト一致。別起動でPlayし、24秒・18,432 ticksで自然終了、DLS 1,008,000 frames、Wave 504,000 frames、期限超過0。[S2の画面、保存値、別起動](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-83/normal-s2) |
| S3 | HostのWave PropertiesのPerformanceからVolumeを−9→−6 dBにし、SGPに保存した。DLS Collectionは元の入力と一致。別起動の再生はDLS 15,719＋Wave 4,800 frames、2秒で自然終了。保存後のProjectを最新現行版でも読んだ0〜3,072 tickのWAVは両版で `ac35d966465e97e6864de7568d0801e2998529010570f9e9c60ec9956fb47e9f` に一致。[S3の画面、保存とWAV](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-83/normal-s3) |
| S4 | StylePlayerのSeedを321→322に変更してRecomposeし、Save Projectした。保存SGPは最新現行版を使ったE-06の基準と `b2f0f25fe710f16bdffa7e0a47b50495774818322663cbe09f1843363cf01f97` で一致。別起動の通常PlayでDLSの6,000 framesと期限超過0を確認した。[S4の設定・保存と演奏](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-83/normal-s4) |
| S5 | Script DesignerからStartScene、Message WindowのTrace、Wave/MIDI Export ToolbarのFileOutput Buffersを操作した。36,000 DLS frames、2秒自然終了。各96,000 framesの演奏区間は現行版と先行候補に一致。[S5の2本の収録と時刻通知](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-83/normal-s5) |
| S6 | 欠落したSceneをStartSceneの5行目で診断し、相対位置へ戻してTreeのRetry Referenceで復元した。Scene Releasedへの改名後にSave Projectの保存先競合を発生させ、エラー後に元のファイルを保持したことをハッシュで確認した。同じセッションで再試行し、別起動で編集名・参照と2本の演奏WAVを確認。両WAVの演奏区間はS5と一致した。不正RIFFをFile Openで開くと警告が出て、Scene Releasedを保持した。[S6の障害・復旧・別起動](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-83/normal-s6) |

S5とS6の演奏区間は左右96,000 frames。直接音 `8b8c052e9908d7d80f55fd3c8f9848a1857f85d979b5ab2a6bf9efab8e12130f`、Send先 `306df6d5e0fad4c48018d6c7bd748f166a6b0ebc11d3d058e8f291142eb81c54`。GUIから収録を開始して演奏するまでの無音の長さは別に記録した。この候補の通常操作は上の範囲で確認した。時刻欄、設定、Secondaryの後続変更を含む候補の通し試験、追加ケースと物理機材の確認は残る。[Buffer別PCMの独立照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-83/normal-s6/verify-stems.json)

候補83の展開バンドル、ZIP、6構成の2文書保存、S2〜S6のケースとログをCT2000X8に複製した。436ファイルのSHA-256とバンドル署名を照合した。[候補83の保管先の索引](../../local/evidence/rust-reconstruction-2026-11-26/clean-83-archive)

## G-07 候補98のクリーン配布物と回帰

追加したWave Properties、Secondaryの独立窓とMotif、Settings、Pattern Trackの色選択を含む凍結ソースから、外部ディスクの別ディレクトリにmacOS arm64 Releaseを構成した。HEAD `9bda6a5216a78ff7fe41eeac6b5ebfc8cd96bb11`、JUCE `d60b7a78030661574a615b586d9325ba7a7fa7dd`、共用側の差分と入力ファイルの一覧を保持した。CTest 156件・Rustテスト3件成功。ZIPのSHA-256は `c21bdcb2c95ac13b5393431bbf79274237684c83f4416dc49486a36d1a2f27ef`。展開した実行ファイル `cd3d89a6fdbe26030d3c8792293754bb0fff13ab33d1d7640959b1a93752a52e`、ブリッジ `2fc404b8822c8a624542b65532a831c32cb56bb56417531ffb80f1b9bbdbcba9`。バンドル署名、GeneralUser GSのBankとライセンス、VST3 SDKライセンスのハッシュを確認した。[候補98のバンドル、ビルド入力、テストと署名](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-98)

G-05と同じ条件でS1の900／1280 pt・GPU／明示CPU／GPU初期化失敗の6構成を再試験した。AlphaとBravoの計24 SGPが現行Release `29038faa…` の保存物とバイト一致し、コールバックの期限超過は全6構成で0。署名と実行ファイル・ブリッジが同じローカルコピーをLaunchServicesで起動し、すべての構成で日本語変換のAccessKit `日本語`、取消し時のSGP保持、対象切替と確定後の `Brav日本語` を別プロセスから確認した。S2〜S6の6範囲WAVは最新現行版と全てバイト一致した。[S1の保存とコールバック](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-98/s1-matrix-retimed) · [IMEの試行結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-98/ime-verified.log) · [S2〜S6の範囲WAV](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-98/regression/results.json)

## G-08 候補106のクリーン配布物とS1〜S6

現行Mac版の比較バンドルはHEAD `9bda6a5216a78ff7fe41eeac6b5ebfc8cd96bb11`、JUCE `d60b7a78030661574a615b586d9325ba7a7fa7dd`、実行ファイル `29038faa5aaf759ee952b4f149fc13f634881c581278e59a454748f2cffa86c2`。再開時に、現行版のビルドに関係するCMake、`apps/desktop`、`modules`、`tests`の差分と、未追跡だった設定・翻訳・アイコン4ファイルのハッシュが保存済みのビルド入力と一致した。候補106は同じHEADとJUCEの別ソースコピーを `macos-release` から構成し、CTest 156件とRustテスト3件に成功した。ZIP `3d58d6fc52a5451b36c7ea83793ef00b7f1f8e9cac64c6e9ebc939fb5f2d8d53`、展開実行ファイル `0180d23faade6b1cd6bb35bfc765d29a86021418b5858592f46b96d14ce066a9`、ブリッジ `f5fc63767e3fad6478af6c2877a3d138aeedde498e460eba92681ba48fc9ae1e`。展開後に署名とライセンスを含む資産のハッシュを確認した。[現行版の固定入力](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/current/soundfont-shared) · [候補106のZIP、ソースと結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106)

M1 Pro、macOS 15.6.1、Retina 2倍。通常操作は展開バンドルを直接起動し、Projectごとに素材の相対配置を保った別の作業コピーを用意した。JUCE出力はMacBook Pro内蔵スピーカー、48 kHz／512 frames。下表のコールバックで処理期限超過とキュー欠落は0。

| ケース | 通常操作と比較 |
| --- | --- |
| S1 | Close StudyのAlpha／Bravoを900／1280 ptのGPU、明示CPU、GPU初期化失敗後のCPUで操作した。移動、文書別Undo／Redoの24 SGPが最新現行版の4保存値とバイト一致した。[6構成の保存物と音声ログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/s1-matrix-retimed) |
| S2 | StageのCtrl+Qで長さだけをQuantizeし、9,251／835→9,216／768 tick。Ctrl+LのOffsetで始点−20・終点−40の線形変更を保存した。両段階のSGPが同じ現行版に一致。別起動のPlayは24秒で自然終了し、DLS 1,011,000、Wave 504,000 framesを確認した。[入力、ダイアログ、保存物と別起動](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/normal-s2) |
| S3 | WaveレーンのToneからProperties → Performanceを開き、クラシックのスライダーとスピンが並ぶ欄でAttenuationを−9.0→−6.0 dBに変更した。保存SGPとDLSはG-06の照合値、範囲WAVは現行版の `ac35d966465e97e6864de7568d0801e2998529010570f9e9c60ec9956fb47e9f` と一致。別起動で2秒自然終了し、DLS 15,719、Wave 4,800 frames。[Waveの右クリック、フォームと再演奏](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/normal-s3) |
| S4 | 900 ptのStylePlayerでSeed 321→322を確定しRecomposeした。初回はボタン左外をクリックし、保存値が321のままだったことを `sphd` の1バイト差で確認。別作業コピーでボタンを押し直し、保存SGPが現行版の `b2f0f25fe710f16bdffa7e0a47b50495774818322663cbe09f1843363cf01f97` に一致した。別起動で通常Playし、手動停止まで3.701秒、DLS 12,000 frames。[Seedの変更、保存と再演奏](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/normal-s4) |
| S5 | Scene ControllerからStartSceneを実行し、Message Windowに `Scene 日本 12` とTrackの384／768 tick通知を確認した。WAV Captureの右クリックでFileOutput Buffersを選択し、直接音とSend先の2本を収録した。2秒で自然終了、DLS 36,000 frames。保存時にSceneのScript Track Groupsが正規化され、SGPとPROの更新を記録した。残るProject素材5ファイルのSHA-256は入力と一致した。[通常画面、通知、保存と収録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/normal-s5) |
| S6 | Scene欠落でStartSceneの5行目に診断が出た。ファイルを元の相対位置に戻し、TreeのRetry Referenceで開いた。Scene Releasedへの改名後、PROと同名の空ディレクトリを置き、Save Projectの警告を確認した。PROを戻して7ファイルのハッシュが変わっていないことを確認し、保存を再試行した。別起動でScene Releasedを開き、2秒自然終了でDLS 36,000 framesとRecoveredの2本を収録。12バイトの `Broken.sgp` はOSのOpenから指定し、クラシックの `RIFF chunk exceeds container` 警告の背後にScene Releasedを保持した。[欠落の診断](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/normal-s6-missing) · [参照復旧・保存・別起動・不正RIFF](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/normal-s6) |

S5とS6の4本を独立したWAV読み取りで解析した。48 kHz・16 bit・ステレオの先頭発音から96,000 framesが、直接音 `8b8c052e9908d7d80f55fd3c8f9848a1857f85d979b5ab2a6bf9efab8e12130f`、Send先 `306df6d5e0fad4c48018d6c7bd748f166a6b0ebc11d3d058e8f291142eb81c54` で、どちらもG-06の現行版照合値と一致した。各収録の先行無音はS5で11,776、S6で12,288 frames。WGUI-17／S2〜S6の未編集素材の6範囲WAVも同じ現行版Releaseとバイト一致した。[4本の収録PCM検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/normal-s6/verify-stems.json) · [6範囲WAVの結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/regression/results.json)

候補106の展開物と実行ファイル・ブリッジ・署名を照合したローカルコピーをLaunchServicesから開き、S1の6構成でOSのIME候補位置、AccessKitの `日本語`、取消し後の両SGPのバイト一致、対象切替後の `Brav日本語` を確認した。操作後は入力ソースを戻した。[6構成のIME結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/ime-verified.log) · [同一バンドルと証拠の所在](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/runners/ime-local-path.txt)

同じ展開物でG-01のStage・DLS／Wave・内蔵スピーカーを使用し、Retina 2倍の900／1280 pt、48 kHz／256・512 framesを測った。JUCE固定でGPUとCPU、GPU固定でJUCEとCPALを比較した。再生中のスクロール・ズームの描画p95はGPU＋JUCE 2.764〜3.117 ms、CPU＋JUCE 25.383〜35.841 ms、GPU＋CPAL 2.765〜2.987 ms。12試行の最大callbackは1.709 ms。音声処理期限超過、外部コールバックの欠落とMIDI監視の欠落は0。停止後はすべてピーク0だった。[12条件の計測ログと集計](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/stage-perf/summary.json)

StageをJUCEとCPALでそれぞれ自然終了まで再生し、DLS 1,008,000 frames、Wave 504,000 frames、期限超過0を確認した。両方のSMFはWGUI-17の基準 `ce590024dedc4f2bee69a767564e5f60a572ed2c83c9100497243123af90ef7a` とバイト一致。仮想宛先の419件は内容と順序が一致した。G-03は16チャンネルへのSustain Off、All Notes Off、All Sound Offが各1組多く、差分はその48件だった。仮想ソースからのNote On、CC11、Note Offを両方式で受信し、イベント内容と順序を照合した。[仮想MIDIと演奏SMF](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-106/midi-stage-verified)

ZIP、展開バンドル、構成・テストのログ、S1〜S6の作業コピー、IME、Stageの計測と仮想MIDIをCT2000X8へ複製した。784証拠ファイルのSHA-256と、元ファイルとの一致、バンドルの署名を確認した。物理機材の試験と収録の聴取は機材・聴取者を確保して再開する。候補106の配布検証はこの節の範囲を受け入れた。[候補106の保管索引](../../local/evidence/rust-reconstruction-2026-11-26/clean-106-archive)

## G-09 候補115のクリーン構成と配布物の再試験

2026-11-26、現行Mac版のルートCMake・JUCE・製品ソース・テストを再照合した。HEADは `9bda6a5216a78ff7fe41eeac6b5ebfc8cd96bb11`。記録済みの差分と未追跡の4入力が一致したため、比較には固定済みのmacOS arm64 Release `29038faa5aaf759ee952b4f149fc13f634881c581278e59a454748f2cffa86c2` を使用した。[比較版のバンドル、ソース差分とハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/current/soundfont-shared)

候補115はスナップショットを別ディレクトリへ配置し、固定JUCE `d60b7a78030661574a615b586d9325ba7a7fa7dd` と Cargo.lock でmacOS arm64 Releaseを構成した。CTest 156件、Rust 3件を通過。ZIP `c5b20f43f71cd4fe145281f36057bbb86d716d5a96292f12b268af7c254f12ff` を展開して署名を検証した。実行ファイル `b633b127e502dc20fe6c700f9c1e1150e9c2e86708a007d2f2a8b12929ffdd35`、ブリッジ `f40a002a12ae98159f4021e8e97eef9420faf914dfd801b1a36e930f7f38e325`。[候補115の入力、構成・テスト、ZIP、展開バンドル](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115)

Retina 2倍・900／1280 ptのGPU、明示CPU、GPU初期化失敗後のCPUで、Close Studyの2文書を通常画面から操作し、編集・文書別履歴・閉鎖・別起動まで照合した。JUCE・内蔵スピーカー・48 kHz／512 framesの再生中に描画経路による処理期限超過を検出しなかった。未編集のS2〜S6の範囲WAVも最新現行版の6本とバイト一致した。[S1の6構成と保存物](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115/s1-matrix-retimed) · [範囲WAVの独立比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115/regression/results.json)

LaunchServicesから開くため展開物をローカルへ複製し、実行ファイルとブリッジのバイト一致と署名を確認した。同じ6構成で日本語IME候補とAccessKitのフォーカスを採取し、取消しの保存値、別文書で確定した `Brav日本語` と再読込を確認した。入力ソースは試験前へ戻した。[6構成のIME結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115/runners/ime-verified.log) · [実行コピーと画像・AccessKit記録の索引](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115/runners/ime-local-path.txt)

| ケース | 展開候補115で確認した通常操作 |
| --- | --- |
| S2 | DurationだけのQuantizeと線形Velocityを保存し、最新現行版とSGPが一致した。別起動のStageが24秒で自然終了、DLS 1,011,000、Wave 504,000 frames、期限超過0。[編集・保存・再演奏](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115/normal-s2) |
| S3 | Waveの右クリックからPerformanceを開き、Attenuationを−9.0から−6.0 dBに変更した。保存SGPと範囲WAVがG-08と一致。別起動で2秒自然終了、DLS 15,719、Wave 4,800 frames、ストリーム欠落0。[フォーム・保存値・WAV](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115/normal-s3) |
| S4 | 900 ptのStylePlayerでSeed 322を確定してRecomposeし、最新現行版と同じSGPを保存した。別起動でDLS 12,000 frames。1280 ptでPattern Part Display削除のクラシック確認、CancelとDelete、履歴、別起動とWAVも照合した。[StylePlayer](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115/normal-s4) · [削除確認の現行版との照合](rust-reconstruction-e-style-2026-11-26.md#e-10-pattern-part-displayの削除取消しと復元) |
| S5 | StartSceneの実行とBuffer別WAV 2本を確認した。OSの保存パネルでProject作業コピーを指定してから収録し、Sceneが2秒で自然終了。DLS 36,000 frames、期限超過0。各先頭発音から96,000 framesのPCMはG-08と一致した。[Message Windowと収録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115/normal-s5) |
| S6 | 別作業コピーで欠落Script参照を診断し、Sceneを同じ相対位置へ戻してRetry Referenceした。Scene Releasedへ改名し、PROと同名のディレクトリを置いて保存失敗を確認。PROを戻した時点で7入力ファイルが失敗前と同じだったため、再試行して保存した。別起動で2秒自然終了、DLS 36,000 frames、期限超過0。Recovered 2本の96,000 framesのPCMはS5およびG-08と一致した。OSのOpenから12バイトの不正RIFFを指定し、クラシック警告の背後にScene Releasedを保持した。[欠落診断](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115/normal-s6-missing) · [再試行・別起動・収録・不正RIFF](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115/normal-s6) |

同じ展開物、Stage、DLS／Wave、内蔵スピーカーで、Retina 2倍の900／1280 ptと48 kHz／256・512 framesを組み合わせた。JUCE固定でGPUとCPU、GPU固定でJUCEとCPALを照合した。再生中にスクロールとズームを繰り返した区間の描画p95はGPU＋JUCE 2.536〜2.607 ms、CPU＋JUCE 26.242〜34.089 ms、GPU＋CPAL 2.591〜3.078 ms。12試行の最大callbackは3.774 ms、処理期限超過、外部コールバックとMIDI監視の欠落、Wave読み込み欠落は0。停止後はいずれもピーク0だった。[12条件の計測と集計](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115/stage-perf)

StageをJUCEとCPALで自然終了まで再生し、両経路で24秒、18,432 tick、DLS 1,008,000 frames、Wave 504,000 frames、処理期限超過・監視欠落0。演奏SMFはWGUI-17の `ce590024dedc4f2bee69a767564e5f60a572ed2c83c9100497243123af90ef7a` と一致した。仮想宛先では419パケットの順序と値が共通で、JUCEは自然終了後に16チャンネル各3件のSustain Off、All Notes Off、All Sound Offを追加送信した。仮想ソースからのNote On、CC11、Note OffはJUCEで115／188／270 tick、CPALで106／180／262 tickに受信し、順序・値が一致した。[両経路のSMF、MIDIとコールバック](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-115/midi-stage-verified)

候補115のソース、ZIP、展開物、試験証拠6,341ファイルとIMEの証拠103ファイルをCT2000X8へ複製し、SHA-256と展開バンドルの署名を照合した。19:42の機器一覧には内蔵マイクとスピーカー、EV2785のHDMI、外部ヘッドフォンがあり、Core MIDIの接続状態は前回から変わらなかった。物理MIDI、外付け音声機器の物理抜き差し、展開版録音の聴取は第2節の条件で再開する。[保管先とSHA-256照合](../../local/evidence/rust-reconstruction-2026-11-26/clean-115-archive) · [機器の再確認](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/equipment/late-2026-11-26)

## G-10 候補117のクリーン構成と内蔵マイク録音

候補117はF-16／F-17のSegment TriggerとScript TrackのClipboardを含む固定入力から作った。macOS arm64 Releaseを別ディレクトリで構成し、CTest 156件とRust 3件、展開後の署名を確認した。ZIP `da012dfa0fa8b117739d32f460dbbf99a0b322186e0e965c5e3af83f3f375644`、実行ファイル `b3d6294d0a0a2c2947112e380b7466846f951b391fc3fb960a40e8e1c09ea564`、ブリッジ `66ae358080d9657db62182247454b4f7cf03111ce771bf1bfad917312dc6bd4e`。S2〜S6の未編集範囲WAV 6本は最新現行版とバイト一致した。[クリーン構成、テスト、展開物](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-117) · [6範囲WAV](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-117/regression/results.json)

G-03と同じStageと持続音素材、内蔵スピーカー0.18、GPU・Retina 2倍・1280 pt、出力48 kHz／256 framesでJUCEとCPALを切り替えた。元のStageを各1回、持続音素材を各2回録音した。今回の内蔵マイクは48 kHzモノラルで、9秒の各録音432,000 frames、入力時刻欠落とクリッピング0。以前の解析スクリプトの44.1 kHz固定を今回の記録に合わせ、48000 Hzの20 ms窓で再解析した。550〜780 Hzの発音区間864窓に閾値を下回る窓は0。意図した停止区間は1.16〜1.18秒、出力callbackの期限超過と欠落は0。試験後に内蔵スピーカーの音量0と消音を復元した。録音の聴取は確認待ち。[6本の録音、各ハッシュと音量設定](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-117/acoustic-speaker) · [録音の20 ms帯域解析](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/rust-reconstruction-ab.oUoENg/rust/clean-117/acoustic-speaker/comparison.txt)
