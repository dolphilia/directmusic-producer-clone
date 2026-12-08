# 開発環境とビルド

macOSを初期化した場合は、[クリーンインストール後の開発再開](macos-clean-install.md)から開発ツールの導入、作業ツリーと原版環境の復旧、新規ビルドを進める。

## 現在の実装

C++20でMacアプリを構築する。編集画面と窓はAppKit／Reskia、音声・MIDIとプラグインホストにはJUCE 9.0.5を使う。Project・Segment・Transport、Band・DLS・Wave、Styleと和声、参照と対応するScript・Tool・DSPの経路を、R7の代表Projectで照合した。配布候補と実行範囲、音響録音・物理MIDIの残作業は検証記録にある。[先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md) · [配布候補と機能別の確認範囲](reconstruction-r7-distribution-2026-11-12.md)

必要な環境はmacOS、XcodeまたはCommand Line Tools、CMake 3.24以上、Ninja、Git。共有presetはApple Silicon arm64、deployment target 14.0。動作を確認した環境はmacOS 15.6.1であり、14上の起動を確認したという意味ではない。

## 依存取得・構築・試験

macOSの既定Debug／Releaseは固定版のReskiaを使う。`PRODUCER_DESKTOP_RESKIA_ROOT` にコミット `b7e15639ead362c657bc63224b20539c536ae0b5` のGit作業ツリー、`PRODUCER_DESKTOP_RESKIA_LIBRARY` に同じ版からビルドしたarm64の `libreskia.dylib` を指定する。CMakeはソースのコミットと追跡対象のビルド入力を照合する。ライブラリのビルド先は外部ディスクの `build/` を使う。[固定依存のビルド記録](c-prototype-angle-2026-11-28.md#固定依存と展開候補) · [外部ディスクの開発手順](external-storage.md)

既定Debug／Releaseは、隣接するGitリポジトリから `libcocoa`、`libfileclipboard`、`libfiledialogbridge`、`libatomicwrite`、`libwindowhost`、`libuicomponents`、`libuisurface`、`libaccessibilitybridge` の確定コミットをビルド先の `deps/sources/` に展開し、静的リンクする。独立接続試験では `libimebridge` も使う。リポジトリの親が異なる場合は `PRODUCER_C_LIBRARY_REPOSITORIES_DIR`、展開済みの作業用コピーを使う場合は `PRODUCER_LOCAL_LIBRARIES_DIR` を指定する。以前のビルドでCMakeキャッシュにソースパスが残っている場合は `-DPRODUCER_LOCAL_LIBRARIES_DIR=` で既定の取得経路に戻る。Project Treeなどの行配置に使うClayは固定版をCMakeが取得する。取得済みの同じソースを使う場合は `FETCHCONTENT_SOURCE_DIR_PRODUCER_CLAY` を指定する。coreのみの構成ではこれらの準備は不要。 [Cライブラリの固定コミット](../../cmake/ProducerLocalLibraries.cmake) · [固定版の検証](../plans/desktop-c-platform-libraries-plan.md#固定版での再検証)

リポジトリのルートで、既存のReskiaソースとライブラリのパスを指定して実行する。

```sh
git submodule update --init --recursive
export PRODUCER_DESKTOP_RESKIA_ROOT="$reskia_source"
export PRODUCER_DESKTOP_RESKIA_LIBRARY="$reskia_library"
cmake --preset macos-debug
cmake --build --preset macos-debug --parallel 4
ctest --preset macos-debug
cmake --preset macos-release
cmake --build --preset macos-release --parallel 4
ctest --preset macos-release
```

JUCEは`third_party/JUCE/`のsubmoduleを固定commitから取得する。他の版を別の方法で重ねて取得しない。ライセンス・noticeは[THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md)を参照。

デスクトップ版の初回CMake構成では、GeneralUser GS 2.0.3を固定コミットのアーカイブから取得し、SHA-256を照合する。アプリにSF2とライセンスを同梱するので、起動時はローカルのバンクを使う。JUCEを使わないcore構成ではアーカイブ取得を省く。[GeneralUser GSの出典](../../THIRD_PARTY_NOTICES.md#generaluser-gs)

ReskiaのパスはCMakeの `-D` または初回構成時の環境変数で指定できる。C版用の同等のキャッシュ変数も既定値として使える。coreだけを構築する場合は `-DPRODUCER_BUILD_DESKTOP=OFF` を指定する。[JUCE描画退役の完了計画](../plans/macos-juce-rendering-retirement-completion-plan.md)

主なターゲットは`producer_music`、`producer_formats`、`producer_project`、`producer_engine`、`producer_desktop`と各試験。条件付きDLSを含む配布候補のCTestはMacで144ケース（JUCE SMF相互検査を含む）。81のオフライン音声検査には`audio-offline` labelがある。Core AudioとGUIは別に検査する。[配布候補の検証](reconstruction-r7-dls-transport-2026-11-12.md)

アプリの場所：

- Debug：`build/macos-debug/apps/desktop/producer_desktop_artefacts/Debug/DirectMusic Producer.app`
- Release：`build/macos-release/apps/desktop/producer_desktop_artefacts/Release/DirectMusic Producer.app`

```sh
open "build/macos-debug/apps/desktop/producer_desktop_artefacts/Debug/DirectMusic Producer.app"
```

個人用の上書きはGit対象外の`CMakeUserPresets.json`へ置く。この節のProducer製品の構築・実行はApple SiliconのmacOSで確認した。

## Windows 11の検証環境

UTMでWindows 11の検証が必要なときは、`packer-vm-1735447014` を使う。試験記録には使ったVM名、Windowsのビルドとアーキテクチャ、ゲスト上で実際に実行した試験を記載する。 [デスクトップCライブラリの計画](../plans/desktop-c-platform-libraries-plan.md#producerでの最初の受入)

## C版プロトタイプ

現在のGUIビルドはYogaを取得して使う。C版のClayへの切替と、CMakeからYogaの依存を外す順序は実装計画に記載する。 [Clayへの移行](../plans/c-prototype-implementation-plan.md#clayへの移行)

JUCE submoduleを取得し、外部ディスク上の専用ビルド先に構成する。`reskia_source` には実装計画の採用コミットのソースを、`reskia_library` には同じコミットからビルドした `libreskia.dylib` を指定する。`angle_headers`、`angle_runtime` には固定したEGL／GLESのヘッダー、`libEGL.dylib` と `libGLESv2.dylib` のディレクトリをそれぞれ指定する。展開試験用のReskiaは、PNGなどの非システム依存を静的リンクしたものを使う。 [Reskiaの採用版](../plans/c-prototype-implementation-plan.md#3-reskiaの採用版とangle-metal接続) · [固定リビジョンと構成の記録](c-prototype-angle-2026-11-28.md#固定依存と展開候補) · [外部ディスクの手順](external-storage.md)

```sh
cmake --preset macos-release -B "$build_dir" \
  -DPRODUCER_BUILD_DESKTOP=OFF -DPRODUCER_BUILD_RUST_PROTOTYPE=OFF \
  -DPRODUCER_BUILD_C_PROTOTYPE=ON -DPRODUCER_C_PROTOTYPE_ENABLE_ANGLE=ON \
  -DPRODUCER_C_PROTOTYPE_RESKIA_ROOT="$reskia_source" \
  -DPRODUCER_C_PROTOTYPE_RESKIA_LIBRARY="$reskia_library" \
  -DPRODUCER_C_PROTOTYPE_ANGLE_HEADERS="$angle_headers" \
  -DPRODUCER_C_PROTOTYPE_ANGLE_RUNTIME="$angle_runtime"
cmake --build "$build_dir" --parallel 4
app="$build_dir/apps/c-prototype/Producer C Prototype.app"
codesign --verify --strict --deep "$app"
"$app/Contents/MacOS/Producer C Prototype" --gpu
```

`--cpu` はCPU描画を明示する。既定モードではANGLE Metalを起動し、失敗時はCPUで開く。`--angle-library` に存在しないパスを渡すと初期化失敗を再現できる。CPUだけで構成する場合は `PRODUCER_C_PROTOTYPE_ENABLE_ANGLE=OFF` にしてANGLEの2つのパスを省く。`PRODUCER_C_PROTOTYPE_BUILD_GUI=OFF` の構成ではC ABI接続確認用の `producer_c_bridge_probe` をビルドできる。

`BUILD_TESTING=ON` では `producer_c_project_test` をビルドし、`ctest --test-dir "$build_dir" -R '^c_prototype_project_roundtrip$' --output-on-failure` で実行できる。テストが2文書のProjectを作り、C ABIでの編集・履歴、保存失敗後の再試行、別プロセスでの再読込、欠落参照の復帰、混在拍子のグリッドとスナップを確認する。GUIと音声・MIDI機器は不要で、`PRODUCER_C_PROTOTYPE_BUILD_GUI=OFF` でも実行できる。

C版の通常の変更では `ctest -R` などで直接影響するケースを選ぶ。全件のCTestは終盤の統合監査でCPU専用とANGLE有効の各ビルド先に対して `ctest --test-dir "$build_dir" --output-on-failure --no-tests=error` を実行する。 [変更ごとのテスト](../plans/c-prototype-implementation-plan.md#変更ごとのテスト) · [終盤の統合監査](../plans/c-prototype-implementation-plan.md#8-終盤の統合監査)

既定の音声出力はCore Audio HAL、MIDIはCore MIDIを使う。HALで特定の機器を追跡する場合は `--hal-device UID` を指定する。比較では `--juce-audio` と `--juce-midi` を個別に指定できる。MIDIは `--midi-in NAME` と `--midi-out NAME` でポートを選び、試聴は `--midi-echo`、転送は `--midi-thru` で有効にする。 [HALの出力切替](c-prototype-hal-recovery-2026-11-28.md) · [Core MIDIの検証](c-prototype-core-midi-2026-11-28.md)

`--buffer-frames 256` で出力にバッファ長を要求し、`--audio-log` で実測のサンプルレート・フレーム数・処理期限超過・欠落を記録する。バッファ長はオーディオ機器のプロパティなので、比較前後に読み戻して揃える。`--frame-log` はレイアウトと描画処理から表示APIが戻るまでの時間を記録する。アプリではProjectを開いた後、`Capture MIDI` と `Capture WAV` で出力先を選び、Playで演奏する。自然終了またはStopで確定する。 [実装計画](../plans/c-prototype-implementation-plan.md)

## ローカル配布候補を作る

固定submoduleを取得し、未使用のbuild directoryで次を実行する。ZIPを展開し、同じMacでアプリを開く。R7ではarm64のMach-Oとad-hoc署名を照合し、展開したアプリで起動・保存・別起動・演奏を検証した。[配布候補と機能別の検証範囲](reconstruction-r7-distribution-2026-11-12.md)

```sh
cmake --preset macos-release -B build/r7-distribution
cmake --build build/r7-distribution --parallel 4
ctest --test-dir build/r7-distribution --output-on-failure
app="build/r7-distribution/apps/desktop/producer_desktop_artefacts/Release/DirectMusic Producer.app"
codesign --force --sign - "$app"
codesign --verify --strict "$app"
ditto -c -k --sequesterRsrc --keepParent "$app" "build/r7-distribution/DirectMusic Producer macOS arm64.zip"
```


## 最小の操作

File → New Project、New Files → Segment、Band、DLS Collection、Waveで開始する。Treeのsingle-clickはPropertiesの対象を変え、double-clickは内部窓を開く。Propertiesの入力はEnterで確定し、Escapeで未確定値を戻す。Window → Cascade／Tile／Close Allで内部窓を操作する。内部窓を閉じてもProject内の文書は残る。

SegmentではEditまたはピアノロールのメニューからAdd Sequence Part(s)を開き、未使用のPChannelを追加する。各Partの開閉ボタンと鍵盤スクロールは独立している。

Sequence領域をdouble-clickすると音符を作り、dragで移動、右端のdragで長さを変え、Deleteで削除する。Shift／Command+clickとrubber-bandで複数選択する。Edit／context menu／keyboardからcopy、paste、Quantize to Snap、Velocityを操作する。CC laneとTempo／Time Sigもdouble-clickで挿入・Propertiesで編集する。volume／pan／expression／sustain／pitch bendの基本制御を行い、DLSの専用画面と音源割当も使える。

既定のシンセサイザーは `GeneralUser GS (SoundFont)`。演奏を停止し、`View → Transport → MIDI/Performance Options… → Default Synthesizer` で `SoundFont file…` を選び、`Browse…` から別の `.sf2` を指定できる。`Producer PCM and built-in tones` で従来の音源に切り替えられる。選択はMacのアプリ設定に保存する。BandにDLS Collectionを割り当てたPChannelはDLSを優先する。編集中の鍵盤試聴とCore MIDIモニター、演奏、範囲WAV書き出しで選択中のバンクを使う。[SF2の実装と検証](soundfont-2026-11-22.md)

VST3／AU音源は、演奏を停止して `Add-Ins → Plug-in Instruments…` を開き、`Scan`、PChannel番号、音源、`Assign` の順に操作する。割り当てた行の `Open Editor` で音色を編集し、`Save Project` で割り当てと音色を保存する。`Remove` で、そのPChannelを通常のSF2／DLS音源に戻せる。[VST3／AUの実装と検証](plugin-instruments-2026-11-22.md)

Transport左端は演奏するSegmentの選択。編集窓とは独立し、窓を閉じても保持する。再生中の一覧変更は次のPlayで採用し、状態欄のPlayingは実際の演奏元を示す。Spaceはcursor再生／Stop、先頭のボタンは保存済みStartから再生。Beat／Barで境界Stop、Panicで即時消音する。速度とCurrent Tempoは試聴用で、文書Tempoを変更しない。LoopページのRepeat Countは追加反復数、Infiniteは無限。

AudioPath DesignerのBus列を右クリックし、`Add/Remove Buses` で入力BufferのMono、Stereo、Left、Rightを選ぶ。既存バスの入れ替えはRemoveしてからAddする。独立したAudioPathで編集した設定は `Assign to Primary` で演奏するSegmentへ反映できる。[バス編集と配布候補](reconstruction-r7-audiopath-buses-2026-11-12.md)

上段toolbarでSecondaryとNow／Next Beat／Next Bar／Segment Endを選び、Play Secondaryを押す。Primaryが停止中なら即時開始する。Stop Secondaryは選択した演奏だけに作用し、Panicはすべて止める。Primaryの再生中はTransitionで切替先と境界、任意のBridgeを指定する。橋渡しを1回演奏した後、切替先の保存済みStartへ移る。外部MIDI出力はPrimaryが担当する。

Segment Propertiesの `Boundary` で既定の起動境界、Play Markerの優先、Timingを編集する。Secondary、Transition、SegmentRefの `Default` は参照先に保存された境界を使う。SegmentRefの `Segment End` は、ループを終えたPrimaryが自然終了するまで待つ。[Boundary設定と再生の記録](reconstruction-segment-boundary-2026-11-11.md)

`Align to Beat`、`Align to Barline`、`Align to Segment` では、参照先のどこから演奏できるかを `Valid Start` で指定する。SegmentRef の割当でも配置ごとに指定できる。開始位置の候補より前に使える Enter Marker があれば、そこから演奏する。[AlignとValid Startの記録](reconstruction-segment-align-2026-11-11.md)

File → Import MIDI File（Command+I）かOpenでSMFを新しいSegmentへ取り込む。元ファイルは変更せず、通常Saveは`.sgp`。Export MIDI File（Command+Shift+E）はMIDIへ別途書き出す。program・pressure・歌詞・SysEx等の内蔵音源の対応範囲は取り込み時に説明する。SMF format 2／SMPTEのnative変換は未接続。

MIDI...で入力・出力・Port・monitorを選ぶ。Record（Control+R）は実際の演奏元のSequenceへoverdubし、Stop Rec／Stop／Panicで確定する。1 takeは1回のUndo／Redoに対応する。設定はsessionのみ。現在は1機器・1出力Portに対応し、他のPortはUnroutedへ数える。切断後にidentifierが変わる機器は再選択する。SysEx／MIDI clockと演奏者のlatency compensationは未接続。

View → Wave/MIDI Export Toolbarの `...` で出力先を指定し、Start WAV Captureで演奏を収録する。演奏を止めても収録は続き、Stop WAV CaptureでWAVを確定する。Cancel Captureは収録中のデータを破棄する。Segmentの範囲を直接書き出すときはFile → Export Audioを使う。[演奏WAV収録の記録](reconstruction-gui-wave-capture-2026-11-12.md)

同じツールバーの右側でMIDIの出力先を選び、Arm MIDI Captureを押してから演奏する。演奏の停止でSMFを確定する。開始ボタンの右クリックでStart at bar 1とSave lead-in measureを切り替える。[演奏MIDI収録の記録](reconstruction-gui-midi-capture-2026-11-12.md)

Command+Sは選択文書の保存、Command+Shift+SはProjectと子文書の保存。新規の同名文書には衝突しないファイル名を付ける。通常のProject保存が途中で失敗した場合は、それまでに保存した子文書と旧Projectを保持する。

Segment PropertiesのSegmentタブでLengthを小節またはClocktimeで指定する。Start atのBar・Beat・Grid・Tickはスピン、Return、Tabで変更できる。Lengthの取消しでは、確定済みのStartを保持する。[StartとLengthの記録](reconstruction-gui-start-length-2026-11-11.md)

Segment PropertiesのInfoでVersionとGUIDを編集できる。InformationはReturnで改行し、Command+Returnで確定する。GUIDを変更した文書と更新された参照元では、Command+SでProjectと子文書をまとめて保存する。途中の置換に失敗した場合は子文書を元に戻す。Project外の参照は対象外。[VersionとGUIDの記録](reconstruction-gui-info-2026-11-11.md)

BandはTreeの子またはBands stripから開く。Program／bank・PChannel・pan／volumeと有効flagはProperties、pan／volumeの同時変更はmarkerのdragで行う。DLS Download Keysは鍵盤drag、Command+click、All Keys／No Keys、またはPropertiesの範囲入力で設定する。DLS Regionの読込範囲を選ぶ設定で、MIDI鍵のmuteではない。Transposeは新しく鳴る音の半音移調で、SMFには演奏音高を書き出す。所有Bandの変更はSegmentのUndoと保存へ届く。独立BandのInsert in Primaryはcursorに別GUIDのコピーを配置する。Assign DLSでProject内のInstrumentを選ぶ。

DLS窓はInstrument／Region／Waveを選び、ページ切替でrange・sample／loop・envelopeを編集する。RegionページのAdd／Duplicate／Deleteで音域を構成する。PCM Editでは波形dragかフレーム入力で範囲を選ぶ。Cut／Copy／Deleteはその範囲に作用し、PasteはInsert atのフレームに挿入する。Trim to Rangeは選択部分を残す。PCM volume (%)とScale PCMで全チャンネルを0〜400%に変更する。各操作は文書全体の1回のUndoで戻せる。AuditionはPrimaryとは独立し、Stop／Panicで止められる。内部MIDIモニターは演奏位置または停止カーソルのBandに従う。未割当は既定の合成音で、録音とThruには入力値を使う。

その他の既知RIFF文書は保持して開けるが、未実装editorを操作できたようには表示しない。旧入力の原本を直接編集せず、作業コピーを利用する。

## 診断引数

直接バイナリを起動すると、保存入力・画像・出力callbackを確認できる。`--smoke-test`は約2.5秒で終了する検証モードで、通常の未保存確認や保存を行わない。

```sh
"build/macos-debug/apps/desktop/producer_desktop_artefacts/Debug/DirectMusic Producer.app/Contents/MacOS/DirectMusic Producer" \
  --open "/absolute/path/to/WorkingProject.pro" \
  --snapshot "$PWD/local/evidence/frame.png" --smoke-test

"build/macos-debug/apps/desktop/producer_desktop_artefacts/Debug/DirectMusic Producer.app/Contents/MacOS/DirectMusic Producer" \
  --audio-probe "$PWD/local/evidence/core-audio.json" \
  --snapshot "$PWD/local/evidence/sequence.png"
```

`--audio-probe`は新規の8音のSequenceを合成音で再生し、Stop→再開→Stopを行う。出力デバイス、sample rate、callback数、非ゼロframe数、Stop後のpeakをJSONへ書き、失敗時は終了codeを非ゼロにする。`--open`と`--document-audio-probe <JSON>`を組み合わせると、demoを追加せず、読み込んだSegmentの保存済みStartから同じ再演奏検査を行う。短時間に発音する音符を持つ入力を使う。スピーカーの録音／loopbackを行うものではない。GUI・Core Audioが利用できるMacのログインsessionで実行する。MIDI入力のprobeでは`--quiet-import`で取り込み説明dialogだけを省略できる。通常起動の説明表示も別に検証する。

`--open <Project> --halion-start-probe <JSON> --play-delay-ms 0` はProject表示直後にPlayを要求する。正の待機値を指定するとラックの準備を観測してから指定ミリ秒後にPlayする。JSONにはProject表示、Play要求、Transport開始、最初のCore Audio PCMの時刻を記録する。`--probe-wav <新規WAV>` を併用すると初音の比較用にcallbackの出力を収録する。`--seconds` はTransportの観測位置、`--at-tick` は開始tick、`--cancel-play` はPlay要求の取消しの検査に使う。

`--snapshot-delay-ms <ms>`を`--snapshot`に指定すると、アプリ起動から内部の画面採取までの待ち時間を変更できる。既定は1,000 ms、指定範囲は1〜60,000 ms。ボタン押下などの途中状態を採取する場合は、指定時刻まで通常GUIでその状態を保持する。

`--open <Project> --monitor-probe <JSON>`は通常の画面を開き、終了まで約200 ms間隔で診断JSONを更新する。MIDI機器と監視方法はMIDI Optionsで選ぶ。DLS／Waveのframe数、最後のcallbackのpeak、実際のPrimary、Secondaryの演奏・待機数とPCM frame数、Transition状態、入力経路・受信・切断・dropを観測できる。機器の自動選択や録音は行わない。

macOSではメイン窓の全画面・最小化・キーボード入力対象の状態も採取する。浮動PropertiesでIME変換中は、入力クライアントが返す変換中の文字列の矩形を記録する。Timelineが手前にある間は、Waveドロップの移動通知、有効な配置先に届いた通知とプレビューの描画回数を記録する。

`--ui-settings <絶対パス>` で、View、Propertiesの位置、前回のProjectとTimeline表示状態を検証用ファイルへ保存して再利用できる。未指定時は `~/Library/Application Support/DirectMusic Producer/View.settings` を使う。前回Projectの復元を検査するときは、作業コピーを `--open` で開いて通常終了し、次のプロセスには同じ設定ファイルだけを渡す。診断の自動終了・発音モードでは前回Projectの自動復元を省く。

Script Track は累積の呼び出し・エラー・通知破棄と、最後のルーチン、物理・論理 tick、出力 frame、ループ番号を報告する。出力 frame は callback での配送位置で、ルーチン評価はアプリの更新時に行う。

負荷試験は次の診断引数で実行する。試験用の8 Sequence tracks／64発音の文書を生成し、48 kHz／256 framesを要求する。2秒ごとに音符を変更し、8回に1回Undo／Redoを行う。実デバイスが要求設定に一致し、発音・編集・loopが続き、callback内の処理時間超過0件の場合に成功する。driver xrunや音響録音の計測ではない。

```sh
"build/macos-release/apps/desktop/producer_desktop_artefacts/Release/DirectMusic Producer.app/Contents/MacOS/DirectMusic Producer" \
  --performance-probe "$PWD/local/evidence/performance-600s.json" --seconds 600
```

`--seconds`は3〜3600秒（省略時は短時間の10秒）。`--audio-device "出力機器名"` を加えると、負荷試験のプロセス内で出力機器を指定できる。実行中は音声が出て、終了時は試験文書を保存せず終了する。通常の作業と別プロセスで実行し、終了コードと結果の`scope`・機器・sample rate・buffer・build種別を確認する。

## JUCEを使わないcore検査

文書・形式・音楽・オフライン音源だけを構築する場合は、独立したbuild directoryを使う。

```sh
cmake -S . -B build/core-debug -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DPRODUCER_BUILD_DESKTOP=OFF
cmake --build build/core-debug --parallel 4
ctest --test-dir build/core-debug --output-on-failure
```

この構成ではJUCEの取得も不要。GUIとデバイスadapterを除外したcoreの検査であり、Macアプリの検証には代えない。

## 旧Windows環境

旧CMake・preset・ソース・試験は[legacy/windows](../../legacy/windows/README.md)の独立した作業ルートにある。新コードから旧Win32ソースをinclude・リンクしない。原版配布物・過去の録音・旧`work/`はこのcheckoutに含まれず、Windowsでの再実行も行っていない。

DLS検証では`--document-audio-probe <JSON> --require-dls`を使うと、DLS sampler専用のPCM read frame数を必須にする。`--open <DLSファイル> --dls-audition-probe <JSON>`は独立した試聴Rendererの発音・途中Stop・再演奏を検査する。どちらも音響録音ではない。

DLSの条件評価は、通常再生では現在の出力レート、範囲WAVでは指定した書き出しレートを使う。DLS Conditionsの試聴先は、DLS DesignerとSequence鍵盤の試聴で使用する。[条件付きDLSの受入](reconstruction-r7-dls-transport-2026-11-12.md)

DLS窓のAdd Project Waveで未保存の編集も含むWaveをpoolへ追加する。Import WaveでWAV／WVPを追加できる。Create Wave Documentは選択したpool Waveを新GUIDでProjectに加える。既存Regionの割当は保持する。[相互変換の操作と検証](reconstruction-r4-wave-transfer-2026-11-11.md)

## Wave文書・配置・音声書出し

Openで単独WAVを取り込むと、新GUIDの作業文書を作り、元WAVを上書きしない。New Files → Waveは1秒の無音PCMを作り、Generate Toneで自作440 Hz PCMへ変更できる。新規authoring保存はWVP。Wave窓でsample／loop、mono／stereo波形、PCM選択・Cut／Copy／Paste／Delete・trim／scale・独立試聴を使う。Export PCMは選択frameの元PCMを書き出す。sample rate・チャンネル数・bit depthが一致するPCMはWave文書とDLS Wave間で貼り付けられる。[PCM編集の操作と検証](reconstruction-r4-pcm-clipboard-2026-11-11.md)

Wave窓の＋／−、水平スクロール、Fitで波形の表示範囲を調整する。選択フレームはWave先頭からの値。Set Loop From Selectionで選択をWSMPループにする。Loop Toolsと波形の右クリックメニューからSnap to Zero、Find Best Loop End From Selection、Clone Loop、Clear Sample Loopを使う。Snapは既定ONでWave窓間で共有する。[Waveループ編集の操作と検証](reconstruction-r4-wave-loop-tools-2026-11-11.md)

Insert in Primaryで選択範囲を配置する。TimelineのWave Partが選択されていればそのPartへ入れ、必要ならWave trackを作る。TimelineではWave本体をdragして移動、右端をdragして長さを変更する。Snapを使い、Optionでグリッドを無効にできる。Propertiesは開始・長さをnative単位で入力できる。TreeのWave Trackまたはクリップのdouble-clickで配置窓を開き、時刻・source offset・duration・volume・pitch・loopを編集する。clock timeの時刻／durationとsource offsetは100 ns、music timeの時刻／durationはticks。sourceとSegmentのloopは別。Wave Track窓ではPartを追加し、PChannel・音量・Variation maskを編集できる。TimelineのWaveイベントはCommand+X／Cで切り取り／コピーし、互換Partの空き位置でCommand+Vを使う。音源そのものは複製しない。既存配置のoffset／loopがPCM範囲外になるPCM長の編集は採用前に拒否する。

Wave Track 窓の `Volume Range (0.01 dB)` と `Pitch Range (cents)` はイベントごとの乱数幅。`Apply Placement` で保存する。0は固定値。ループと再生中の WAV 書き出しは、その再生で選んだ音量とピッチを使う。

Wave Track 窓の `Sync to Pattern` は `Apply Settings` で保存する。Track Groups と PChannel が合う Style Track の Pattern Variation を発音開始時に使う。StylePlayer の生成 Segment では、生成時に保存した選択を使う。[Wave の Pattern 同期の記録](reconstruction-r4-wave-pattern-sync-2026-11-11.md)

Wave Track 窓の `Ignore Segment Loops` と `No Invalidate` はイベントを選んで `Apply Placement` で保存する。前者は Segment のループ、後者はループに加えて Primary の切替や再生中の更新をまたいで Wave を継続する。明示的な Stop／Panic で停止できる。[Wave 継続の記録](reconstruction-r4-wave-invalidation-2026-11-11.md)

Wave 文書の `Sample / Loop` → `Streaming...` で、ストリーミングの有無、先読み時間（100 ns単位）、Preroll を編集する。配置ごとに指定する場合は Wave Track 窓の `Stream this event` を選び、`Apply Placement` で保存する。Core Audio の検証ログでは `waveStreamMisses` が PCM 未到着の発音フレームを数える。[Wave ストリーミングの記録](reconstruction-r4-wave-streaming-2026-11-11.md)

File → Export Audio（Command+Option+E）は開始／終了tickとsample rateを選び、MIDI／DLS／Waveを同じrendererでstereo 16-bit WAVへ1回だけ書き出す。Transport speed・count-in・repeatsは含めない。保存先を決めると別スレッドで書き出す。進捗とCancel Exportはツールバーに表示する。完了前に取消した場合は一時ファイルを破棄し、既存の保存先を保持する。出力上限はRIFFの約4 GiB。音源の入力上限とは別である。Save AsはCommand+Option+S、Project保存はCommand+Shift+S。

再生操作を含む Script Track がある場合、範囲より前のルーチンも書き出しワーカーで評価する。Play／Stop は検出の次の出力サンプルから適用でき、境界指定付きの Play は該当の Grid／Beat／Measure まで待つ。再生に影響するルーチンのエラーはルーチン名と時刻を表示し、既存の保存先を保持する。

診断用には`--export-audio <WAV> --export-begin <tick> --export-end <tick> --export-rate 48000`を使える。`--document-audio-probe <JSON> --require-waves`はWave専用frame counterを必須にする。`--wave-audition-probe <JSON>`はWaveの独立試聴。`--require-dls`はDLS sampler専用counterを必須とし、Waveだけの発音を成功に数えない。`--require-pcm`は両者を問わない。いずれも音響録音を意味しない。

`--export-audio` に `--quit-after-export` を併用すると、書き出しが終了した時点でアプリを閉じる。
