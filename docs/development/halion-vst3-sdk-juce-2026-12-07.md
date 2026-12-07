# HALionのプリセット操作をSteinberg VST3 SDK・C APIとJUCEで照合

2026-12-07。macOS 15.8.3 arm64のHALion Sonic 7／HALion 7 VST3 7.5.10.1206で確認した。前回のMediaBay、GM、Luaの結果を、公式C APIだけでプラグインを読むホストと、公式SDKのホスト補助クラスで音声処理するホストの両方で照合した。[前回の音色一覧・スロット選択](halion-preset-interfaces-2026-12-07.md)

## 取得したソース

| ソース | 版とコミット |
| --- | --- |
| Steinberg VST 3 SDKと7サブモジュール | 3.8.1、`3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96`。公開インターフェースは `4f547e8e102b47de4a8b8aaf343c73b700786372`、ホスト補助コードは `586dc5e6c8012c3e4b01c79389375cbe96bdb1da` |
| Steinberg VST3 C API | 3.8.1、`93a116f7c6c52a317ec3aaee9b13789068b5234e` |
| このリポジトリのJUCE | 9.0.5、`d60b7a78030661574a615b586d9325ba7a7fa7dd`。同梱のVST3 SDKは3.8.0 |
| インストール済みの両HALionがファクトリーで報告するSDK | VST 3.8.0 |

C APIのリポジトリはC++インターフェースから生成されたヘッダーを提供する。公式SDKの `Module`、`PlugProvider`、`HostApplication`、イベント・パラメーターキュー、`PresetFile` はC++側の補助実装。今回のCホストはCヘッダーとCoreFoundationを使い、音声用ホストはSDKの補助コードを使った。arm64で `Event` 48バイト、`ProcessData` 80バイト、`ParameterInfo` 792バイトは両方で一致した。[公式SDKの固定コミット](https://github.com/steinbergmedia/vst3sdk/tree/3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96) · [公式C APIの固定コミット](https://github.com/steinbergmedia/vst3_c_api/tree/93a116f7c6c52a317ec3aaee9b13789068b5234e)

## 音色一覧とファクトリー

- 公式C APIでEdit Controllerへ直接問い合わせても、Sonicは36ユニット・2リスト・いずれも空、HALion 7は136ユニット・64リスト・各1項目 `MIDI Channel n`。`Program Table` を使ったHALion 7の保存済み状態でも、C++ SDKから得られるリスト名に工場音色は出なかった。両製品の `IMidiMapping` はCC 117にパラメーターIDを返し、Program Changeには割り当てを返さなかった。`IMidiMapping2`、`IMidiLearn`、`IMidiLearn2`、`IParameterFunctionName`、`IDataExchangeReceiver` は今回のEdit Controllerで取得できなかった。
- 両製品のファクトリーには、音声処理・Edit Controllerに加えて `Preset Compatibility Class` と `Preset Version Class` が存在した。両クラスから `FUnknown` は取得できた。公開SDKの `IPluginCompatibility`、`IEditController`、`IUnitInfo` のいずれも得られなかった。公開SDKにある `Plugin Compatibility Class` はクラスID移行用のJSONを提供する仕組み。HALionが列挙する二つのカテゴリについて、公開ヘッダーでは呼び出し契約を確認できなかった。[公開IPluginCompatibility](https://github.com/steinbergmedia/vst3_pluginterfaces/blob/4f547e8e102b47de4a8b8aaf343c73b700786372/base/iplugincompatibility.h)
- JUCEの `syncProgramNames()` は最初の `kIsProgramChange` パラメーターを選び、そのユニットに属するリストを `AudioProcessor::getProgramName()` に出す。対応するリストが見つからない場合は選択パラメーターの表示文字列を使う。HALion 7の64リストをホストが直接列挙することと、JUCEが一つの汎用プログラム選択として公開することは別の機能。工場音色名は今回の公開VST3経路では取得できず、前回確認したMediaBayの索引とユーザー音色ファイルを一覧の候補にできる。[固定JUCEのsyncProgramNames](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_audio_processors_headless/format_types/juce_VST3PluginFormatImpl.h#L3380) · [公式SDKの16スロットの試験例](https://github.com/steinbergmedia/vst3_public_sdk/tree/586dc5e6c8012c3e4b01c79389375cbe96bdb1da/samples/vst/programchange)

## 単体プリセットとファイル属性

- 公式SDK 3.8.1とJUCE同梱の `ivstunits.h`、`ivsteditcontroller.h`、`ivstevents.h`、`vstpresetfile.cpp` は改行コードを揃えて一致した。JUCEの公開 `VST3Client::setPreset` は `PresetFile::loadPreset` を呼び、クラスIDを確認して全体の `Comp/Cont` を復元する。単体音色の `Prog` には別の `restoreProgramData` があり、ファイル先頭のリストIDとホストが指定するプログラム位置を使う。[SDKのPresetFile](https://github.com/steinbergmedia/vst3_public_sdk/blob/586dc5e6c8012c3e4b01c79389375cbe96bdb1da/source/vst/vstpresetfile.cpp) · [固定JUCEのsetPreset](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_audio_processors_headless/format_types/juce_VST3PluginFormatImpl.h#L2898)
- **SDKの `PresetFile::restoreProgramData(IUnitInfo*, …)` は `tresult` をboolに暗黙変換する。** SDKをそのままビルドした試験では `kResultOk=0 → false`、`kResultFalse=1` と `kNotImplemented=3 → true`。SonicでもSDKヘルパーはfalse、同じ入力を `setUnitProgramData` へ直接渡した結果は0で、ペイロードを読まなかった。Sonicのch 16ではどちらの呼び方でも切替前後のPCMが完全一致した。`IProgramListData` 用の別オーバーロードは内部の `verify` を使い、ソース上は `kResultOk` と `kNotImplemented` をtrueとして扱う。今回、両HALionは `IProgramListData` を公開し、元のペイロードを実際に読み込んだ。`IUnitData` はどちらからも取得できなかった。[判定関数](https://github.com/steinbergmedia/vst3_public_sdk/blob/586dc5e6c8012c3e4b01c79389375cbe96bdb1da/source/vst/vstpresetfile.cpp#L53-L56) · [該当するSDKのオーバーロード](https://github.com/steinbergmedia/vst3_public_sdk/blob/586dc5e6c8012c3e4b01c79389375cbe96bdb1da/source/vst/vstpresetfile.cpp#L568-L642)
- `IStreamAttributes` の `FilePathString` と `StateType` も渡した。公式SDKの部分ストリームはインターフェース照会を元ストリームへ転送する。Sonicの単体 `IProgramListData` は `TrackPreset` 属性リストを1回取得した。既定の選択スロット1でch 16を測った試験では、属性を足したときもPCMは元の音と完全一致した。両製品の全体復元では `Project` の属性リストを3回ずつ取得した。[IStreamAttributesの仕様](https://github.com/steinbergmedia/vst3_pluginterfaces/blob/4f547e8e102b47de4a8b8aaf343c73b700786372/vst/ivstattributes.h#L81-L148)

## スロットを選んで単体音色を読み込む

**Sonic 7とHALion 7の両方で、アプリからローカルの単体 `.vstpreset` を指定スロットへ読み込み、PCMで発音を確認した。** 既定の選択がスロット1のとき、`Prog` の項目番号を15へ変えても読み込み先はスロット1だった。呼び出し先のリスト番号を15にした場合は `programDataSupported` が `-1` を返した。測定した両製品では `IUnitInfo::selectUnit` が読み込み先を決めた。

1. 対象製品のクラスIDと `Prog` チャンクを検証する。使用したSonicの単体音色は `Local Model C Organ`、HALion 7はLuaで試験用に書き出した `HALion Solo Analog`。どちらもファイルに記録されたリストIDは0。
2. 同じVST3インスタンスのEdit Controllerから `IUnitInfo` を取得する。`getSelectedUnit` で元の選択を覚え、`selectUnit` で読み込み先を明示する。MIDI経路を指定する場合は `getUnitByBus(kEvent, kInput, busIndex, channel)` で現在のユニット割り当てを読む。チャンネルは0始まり。
3. コンポーネントの `IProgramListData` を使い、`PresetFile::restoreProgramData` にファイルのリストID 0と項目番号0を渡す。読み込み直後に選択を戻し、その後で対象チャンネルへノートを送ってPCMを照合した。発音操作にLua・GM番号は不要。

| 製品と試験 | 対象チャンネル | 別チャンネルの対照と保存・復元 |
| --- | --- | --- |
| Sonic 7の空のラック | ch 2とch 16の別試行で単体オルガンが発音。左ピーク0.259と0.262 | スロット1へ選択を戻す試験もch 2で発音 |
| Sonic 7の16スロットGMラック | ch 16の既存音色をオルガンへ交換。交換前後のPCM相関は−0.314 | ch 1は相関0.9999999997、24 bitで最大35 LSB差。全体を保存して別起動したch 16ではオルガンが鳴り、相関0.963 |
| HALion 7の空のラック | ch 16で単体アナログシンセが発音。左ピーク0.251 | ch 1に読み込んだ同音色と24 bit PCM一致 |
| HALion 7のポートBに割り当てたラック | B1のスロット2を `Init Eagle` からアナログシンセへ交換。交換前後のPCM相関0.211 | A1と、全体を保存して別起動したB1は、それぞれ対応する変更後・対照の24 bit PCMと完全一致 |

試験では独立ホストで変更時点とノート送信を制御し、出力バッファを48 kHz・ステレオ24 bit WAVへ保存した。Sonic向けの別の試験書き出し `Probe Runtime Program` は、クラスIDと `Prog` が一致し既定スロットへの転送もtrueだったが、対象chのPCMは無音だった。ファイル形式や転送結果だけでは個々の音色の動作を判断できない。工場音色名からの直接読み込み、保持音の挙動、無停止での最短切替時間、物理出力の録音と聴取は未確認。

## MIDIと発音

- JUCEはCCなどを `IMidiMapping` のパラメーター変更へ変換する。通常のProgram Changeは `kLegacyMIDICCOutEvent` へ変換され、ホストからのイベントの `busIndex` は0。公式SDKのaudiohostサンプルは、MIDI Program Changeをパラメーターに変換する箇所が未実装。独立SDKホストからSonicに同じLegacyイベントを送った場合、ch 16のPCMは対照と完全一致した。[固定JUCEのMIDI変換](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_audio_processors_headless/format_types/juce_VST3Common.h#L1214) · [公式audiohostのMIDI変換](https://github.com/steinbergmedia/vst3_public_sdk/blob/586dc5e6c8012c3e4b01c79389375cbe96bdb1da/samples/vst-hosting/audiohost/source/media/miditovst.h#L84)
- 公開 `kIsProgramChange` パラメーターを使うと、Sonicの `S16 Program Change`（ID 889）に16/127を設定してGM Drawbar Organへの切替を確認した。ch 16の変更前後でPCM相関0.01065、対照ch 1は相関0.9999999999で最大15 LSB差。製品の現行Sonic共有ラックも `S<n> Program Change` を使う。[製品の共有ラック](../../apps/desktop/src/playback/PluginRack.cpp) · [BandのGM確認](halion-sonic-gm-band-2026-12-07.md)
- 同じ保存済み音色選択状態から、HALion 7の名前付きLuaパラメーターをControllerとProcessorの入力キューへ届けると、ch 16の `All Bars` が発音した。Controllerの `setParamNormalized` だけでも表示文字列は `All Bars` になり、ch 16は無音。Sonicは入力キューにも渡して名前を取得できたが、対象chは無音。Sonicで手動ロードした `All Bars` の同じchは公式SDKホストでも発音した。試験は48 kHz・256フレーム、要求からノートまで現実時間約6秒。音色ロード時間の測定値には使っていない。

## JUCEホストでの再確認と組み込み候補

- 固定JUCE 9.0.5を使う独立ホストで、公開 `VST3Client::getIComponentPtr` から同じ `IProgramListData` を取得し、既定スロット1への単体音色の読み込みと発音を両製品で確認した。`VST3Client` の公開APIはコンポーネントと全体プリセットを公開する。任意スロットへ読み込むには、現在のEdit Controllerの `IUnitInfo` にアクセスする入口をJUCE側に設ける候補がある。読み込みはメッセージスレッドで順序を管理し、音声処理の開始前に準備する構成から検証する。[固定JUCEのVST3Client](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_audio_processors_headless/utilities/juce_AudioPluginExtensions.h#L87-L93) · [VST3のスレッド契約](https://github.com/steinbergmedia/vst3_pluginterfaces/blob/4f547e8e102b47de4a8b8aaf343c73b700786372/vst/ivstunits.h#L135-L265)
- HALion 7のラックをA1のアナログシンセと、B1へ再割り当てしたスロット2の `Init Eagle` で保存した。公式SDKではA1の左ピーク0.251、B1は0.162、A2は無音。バスBのch 1は `getUnitByBus` でユニット2、プログラムパラメーターはID 19。空の既定構成のB1はユニット17、ID 244だった。バス割り当てを保持する場合は `IUnitHandler2::notifyUnitByBusChange` で再取得できる。Sonicの今回の入力はMIDI 1バス16ch。[IUnitHandler2とgetUnitByBus](https://github.com/steinbergmedia/vst3_pluginterfaces/blob/4f547e8e102b47de4a8b8aaf343c73b700786372/vst/ivstunits.h#L105-L133)
- 固定JUCEは検出したイベントバスを有効化する。変換したノートの `busIndex` は0に固定されている。JUCEで同じ保存状態のA1は発音、A2は無音。試験用のJUCEビルドで変換時の `busIndex` を1に設定すると、B1の `Init Eagle` が発音し、左ピーク0.175。試験用の変更はコンパイラーの仮想ファイルシステムを使った。ローカル音色の最初の実装対象であるSonicの16chではバス0を使える。[固定JUCEのバス有効化](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_audio_processors_headless/format_types/juce_VST3PluginFormatImpl.h#L3211) · [固定JUCEでのイベント生成](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_audio_processors_headless/format_types/juce_VST3Common.h#L1263)
- Bandでの選択肢は、登録した単体 `.vstpreset` のファイル名または登録名を表示名に使える。確認した両ファイルの `Info` に表示名の項目はなく、`PlugInName` と `VST3UnitTypePath=program` があった。Sonicのオルガンには `MediaLibraryName=Model C` もあった。Projectで先読みする場合は、必要音色とスロットの割り当てを確定し、読み込み済みのスロットへ演奏を送る。既存のGM番号と全体状態の復元も利用できる。[既存の先読み検証](halion-sonic-preload-2026-12-07.md)

## 再現資料

- [取得したSDKとC APIのソース一式](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/vst3-sdk-juce-2026-12-07.cbJZhhKH/steinberg-source-snapshot.tar.gz) と [全コミットID](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/vst3-sdk-juce-2026-12-07.cbJZhhKH/source-versions.txt) を保存した。追加の製品依存は導入していない。
- [アーカイブ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/vst3-sdk-juce-2026-12-07.cbJZhhKH) に、独立CホストとSDK音声ホストのソース、試験コマンド、ローカルの入力プリセット、保存して再復元した全体状態、ログ、WAV、PCM照合とSHA-256を保存した。JUCE比較では固定JUCEの既存試験ビルドを利用した。アーカイブの手順を使った10本の再測定でも、両製品で対象音色の差し替え、対照チャンネル、別起動の復元を確認した。[再現手順](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/vst3-sdk-juce-2026-12-07.cbJZhhKH/REPRODUCE.md) · [初回のPCM照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/vst3-sdk-juce-2026-12-07.cbJZhhKH/pcm-summary.json) · [再測定のPCM照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/vst3-sdk-juce-2026-12-07.cbJZhhKH/replay-summary.json)

製品に接続する順序と実機の受入条件は、[HALion 7の標準音源化計画](../plans/macos-halion-default-synthesizer-plan.md)に引き継ぐ。
