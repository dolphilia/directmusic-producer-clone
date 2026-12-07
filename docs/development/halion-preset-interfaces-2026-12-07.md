# HALion Sonic 7とHALion 7の音色一覧・スロット選択

2026-12-07。macOS 15.8.3 arm64、HALion Sonic 7とHALion 7のVST3／Audio Unit各7.5.10.1206、Absolute 7の導入済みコンテンツを使った。独立した検証ホストに各プラグインを読み込み、インデックス、VST3コントローラーとコンポーネント、AUのプロパティ、VST3プリセットのファイル、プラグイン内のLua、実際のスロットと出力PCMを調べた。

後続試験では、対象ユニットを選んでから単体 `.vstpreset` の `Prog` をコンポーネントへ渡し、両製品で指定スロットの発音と保存後の復元を確認した。試験手順とJUCEとの違いは[公式VST3 SDKとC APIを使った追試](halion-vst3-sdk-juce-2026-12-07.md)に記録した。

## 音色とスロットの構造

Programは演奏できる音色、LayerはProgramを構成する部品、Multiは複数スロットのProgramと割り当てを含む。Program名が同じでもライブラリや種別が異なる場合がある。SonicのSlot Rackは16スロットでVST3のMIDI入力は1バス。HALionのSlot Rackは64スロットでMIDI入力は4バス。HALionにはSlot Rackとは別にProgram Tableがあり、先頭128行がMIDI Program Changeの0〜127に対応する。SonicのGM ModeはMediaBay属性 `MusicalGmSound` とRatingで候補を選び、スロット10のドラムを維持する。[Sonicの構造](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/introduction/programs_and_content_about_c.html) · [HALionのSlot Rack](https://www.steinberg.help/r/halion/7.5/en/halion/topics/managing_sounds/slot_rack_c.html) · [HALionのProgram Table](https://www.steinberg.help/r/halion/7.5/en/halion/topics/program_table/program_table_r.html) · [SonicのGM Sound](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/managing_sounds/sounds_assigning_a_gm_program_change_number_t.html)

## 音色名の取得

- Steinberg MediaBay Serverのローカル索引 `~/Library/Preferences/Steinberg MediaBay Server/mediabay3.db` を、SQLiteの `mode=ro` と `query_only` で照会した。この環境の `media` には `VstPreset` 4,698件とフォルダ21件があった。音色レコードの `PlugInName` は `HALion Sonic SE` 4,299件、`HALion Sonic` 128件、`HALion 4` 271件。これらはライブラリが持つ属性なので、インストール済み製品の名前や発音可能な件数には読み替えられない。
- 音色レコードにはファイル名、`url`、種類、楽器カテゴリ、ライブラリ情報、Ratingなどが含まれる。GM属性がある行は135件。重複するファイル名は74種類あり、同じ `Init Eagle.vstpreset` にもProgramとLayerが存在した。今回の `url` は4,698件すべてで一意だった。表示名は種別とライブラリを併記し、プロジェクト内の参照にはURLも保持できる。索引は内部形式なので、版の変更、再スキャン、ライセンス状態、別機での解決は個別に確認が要る。
- ディスクに書き出した単体プリセットの `Prog` と `Info` からは、標準ヘッダー、クラスID、属性を読める。ホストが保存したMulti相当のファイルは `Comp` と `Cont`。同じSonicのクラスIDでも役割が異なる。ホストのファイル検索で書き出し済みユーザー音色を一覧にできる。工場音色の本体は `vstsound://` の仮想パスで、ファイルシステム上の `.vstpreset` を検索しただけでは含まれない。[VST3のプリセット位置とProgram Lists](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical%2BDocumentation/Presets%2BProgram%2BLists/Index.html) · [PresetFile API](https://steinbergmedia.github.io/vst3_doc/vstsdk/classSteinberg_1_1Vst_1_1PresetFile.html)

## VST3とAudio Unitの公開インターフェース

| 検証項目 | HALion Sonic 7 | HALion 7 |
| --- | --- | --- |
| VST3 `IUnitInfo` | 36ユニット、2リスト、いずれも0項目 | 136ユニット、64リスト、各1項目 `MIDI Channel 1`〜`MIDI Channel 64` |
| VST3 `IMidiMapping` | 入力バスのch 1・2・16でProgram Change用の割り当てなし。CC 117の割り当てあり | 全入力バスのch 1・2・16で同じ結果 |
| VST3 `kIsProgramChange` | `S<n> Program Change` が16個。ch 16のIDは889 | `S<n> Program Change` が64個。スロット16のIDは229 |
| VST3単体プログラムの転送 | コンポーネントが `IProgramListData` を公開。以前の試験では `setProgramData` が成功を返しても対象スロットのPCMは同じ | コンポーネントが `IProgramListData` を公開 |
| VST3 `IUnitData` | コンポーネント、コントローラーとも公開なし | 同左 |
| AU `FactoryPresets` | `-10879`、0項目 | 成功、1項目 `MIDI Channel 1` |
| AU `PresentPreset` | 新規インスタンスは `-1 / Untitled` | 同左 |

`S<n> Program Change` の表示値は両製品とも0〜127。実際の変更にはSonicのGM ModeやHALionのProgram Tableの構成が関わる。ホストから通常のMIDI Program Changeを送った以前のSonic VST3／AU試験では変化がなく、Sonic単体版へ仮想CoreMIDI経由で送ったときはch 16で変化した。VST3の番号パラメーターを使ったSonicのBandと、過去のHALion Program Tableの出力試験を引き続き参照できる。[SonicのBand試験](halion-sonic-gm-band-2026-12-07.md) · [HALionのProgram Table試験](halion-7-followup-2026-11-24.md) · [VST3のMIDI仕様](https://github.com/steinbergmedia/vst3_dev_portal/blob/main/src/pages/Technical%2BDocumentation/About%2BMIDI/Index.md)

同じ製品で採取した `Comp/Cont` の全体プリセットを公開ホストAPIで戻すと、SonicとHALionの両方で発音した。Sonic用単体オルガンの `Prog/Info` を同じ全体復元の入口へ直接渡すと、SonicとHALionの両方で拒否された。HALionの全体プリセットをSonicへ渡す組合せも拒否された。単体音色を対象スロットへ入れる場合は、Slot Rackへのドロップや下記のLua経路を使う。[SonicのVSTプリセット操作](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/common_editing_methods/vst_presets_handling_t.html) · [HALionのファイル読込](https://www.steinberg.help/r/halion/7.5/en/halion/topics/managing_sounds/loading_files_c.html)

単体ファイルの `Prog` ペイロード45,251バイトを、両VST3の標準インターフェースへ渡した。コントローラーの `setUnitProgramData` はユニット1・16とリスト0の項目0・15で成功を返し、ストリームを0バイト読んだ。コンポーネントの `setProgramData` は全ペイロードを読んで成功を返し、`getProgramData` は空のまま `-1`。この時点のPCM試験は事前の選択ユニットを変更しておらず、Sonicの対象chでは音色が維持された。[VST3のIUnitInfo／IProgramListData](https://github.com/steinbergmedia/vst3_pluginterfaces/blob/master/vst/ivstunits.h) · [前回のPCM確認](halion-sonic-gm-band-2026-12-07.md) · [選択ユニットを指定した追試](halion-vst3-sdk-juce-2026-12-07.md#スロットを選んで単体音色を読み込む)

## HALion 7のLuaから指定音色を選ぶ

- 試験用のAnalog Synth LayerにLua MIDIモジュールを置いた。MediaBay索引で取得した工場の `Init Eagle`、`All Bars`、`4.0 Fat Saw Bass` のURLと、Sonicで書き出したローカル単体オルガンを使用した。`loadPresetAsync(url, callback)` の完了結果はProgramオブジェクト。直接 `slot:setProgram(root)` を呼ぶと `This program isn't inside the bank` になった。`instance:setProgram(root, 行番号)` でProgram Tableに登録し、同じ行を `instance:getProgram(行番号)` で取得してから対象スロットへ渡すと、スロット2に `Init Eagle` が出現しch 2から鳴った。[loadPresetAsync](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/loadPresetAsync.html) · [setProgram](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/setProgram.html)
- エディターを開かない別プロセスで、ホストからch 1のCC 117を送り、値に対応する音色をLuaが選ぶ構成を実行した。Luaは `onController → runAsync → loadPresetAsync → Program Table → Slot Rack` と進んだ。ch 16は未設定時に無音。工場オルガン `All Bars`、工場ベース `4.0 Fat Saw Bass`、ローカル単体オルガンの左ピークは順に0.486、0.675、0.517。ch 2の `Init Eagle` は対照も変更試験も左ピーク0.175、24 bit PCMの相関は0.999999だった。異なるプロセス間でサンプル単位の一致は得られなかった。
- ch 16に `All Bars` をセットした状態の別プロセスを使い、同じスロットをベースへ上書きした。オルガンとベースのPCM相関は0.006。存在しないファイルを指定した対照は `All Bars` を再演奏したときと24 bit PCMが完全一致した。既に押さえているオルガンの音も、変更要求後の最初の100 msが対照と完全一致した。後続ノートを加えるとベースの試験とオルガンの対照で出力が分かれた。
- 48 kHz、256フレームで音声処理とメッセージ処理を交互に行った。上記の新音色は、変更要求から主な試験で約4.3〜4.8秒後に最初のノートを送って照合した。この間隔は試験条件。実際のロード完了までの時間、音色ごとの最短切替時間、異なる要求が重なった場合の順序は未計測。[onController](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/onController.html) · [runAsync](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/runAsync.html)
- Luaの `defineParameter` に音色名の配列を渡し、`assignAutomation` で `Init Analog Synth.Producer Research Preset` をVST3に公開した。独立ホストは正規化値0.0、0.2、0.4に対して `Init Eagle`、`All Bars`、`4.0 Fat Saw Bass` の表示名を読み取った。MIDI CCを使わずパラメーターに0.2、0.4を書き、ch 16で左ピーク0.315と0.671の音声を得た。この名前の集合はLuaが定義した試験用の選択肢。[defineParameter](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/defineParameter.html) · [assignAutomation](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/assignAutomation.html)

## HALion Sonic 7のLuaとプログラムの切替

- HALionのLua `savePreset` と、エディターの `Export Layer as VST3 Preset → As HS Layer` でSonic用の試験音色を作った。FinderからSonicの特定スロットへドロップして読み込み、Sonicで実行したLuaからレイヤー名に製品名と版を表示させた。別のGUI書き出し版ではLuaの `onNote` で止めた2音がSonicでも無音になった。[HALion Sonic互換レイヤーの書き出し](https://www.steinberg.help/r/halion/7.5/en/halion/topics/program_tree/programs_and_layers_exporting_as_halion_sonic_layer_presets_t.html) · [LuaのsavePreset](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/savePreset.html)
- Sonicの独立ホストのch 1からCC 117を送ると、工場音色 `All Bars` がスロット16に入り、別起動で名前・Macro・出力先Mainを確認できた。同じ状態のch 16は切替後と再復元の両方で無音。先に状態を復元してエディターを作る試験でも無音だった。SonicのLoad Panelで同じ工場音色をスロット16へ明示的に読み込んだ対照では、同じch 16で左ピーク0.413、右ピーク0.287を得た。別の起動時Luaの試験では `Init Eagle` がスロット16に表示されたが、要求したスロット2とは一致せず、対象音のPCMを確認できなかった。[SonicのLoad Panelとスロット](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/managing_sounds/programs_and_layers_loading_c.html)
- 空のラックに二つの試験Programを入れ直し、Program Table経由の選択と、別のLuaによる同一Program内のLayer差し替えを再試験した。前者はch 2の `Init Eagle`、ch 16の `All Bars` とも試験中に無音。後者はch 6上のProgram内で、工場の `Init Eagle` または `Init Model C` のLayerを `loadPreset` し、`appendLayer` で差し替える試験。どちらも既存のアナログシンセと24 bit PCMが完全一致した。今回の組合せでは、Sonicの音色変更の発音まで確認できた経路は既存のGM番号と、プラグイン画面からの手動ロードだった。
- HALion 7で使った名前付きのLuaパラメーターは、Sonic互換レイヤーでもVST3に公開できた。ホストから0.2と0.6を書き、`All Bars` と `File Model C` の表示値を読み直せた。同じ試験でch 16はどちらも無音だった。ホストが名前を読めること、プラグイン画面にProgramが表示されること、対象chで新しい音が鳴ることを個別に照合する必要がある。

## アプリに組み込むときの判断

- 音色一覧はMediaBayの内部索引を使う場合に読み取り専用の任意機能として扱い、表示用の名称、ライブラリ、Program／Layer／Multiを区別する。索引が使えない環境では、ユーザーが選んだローカル `.vstpreset` と登録済みの音色から一覧を作れる。
- SonicのBandでは、まずGM Modeで実際に発音を確認済みの番号とMediaBayの名前を結び付ける。索引のGM属性は135件なので、MIDI Program Changeに使うときは1〜128に絞り、Ratingの競合とスロット10のドラムを考慮する。GM外の音色は手動選択で組んだMultiをProject開封時に復元する経路を使える。別の音色を使う途中切替は、事前に空きスロットへ配置し、対象MIDIの送信先を替える検証結果がある。[BandのGM設定](halion-sonic-gm-band-2026-12-07.md) · [空きスロットへの先読み](halion-sonic-preload-2026-12-07.md)
- HALion 7は、MediaBayから取得した識別子をLuaの選択肢へ渡し、ProjectのBandにある音色をProgram Tableへ先に読み込む構成を試作できる。今回のCCは検証用スロットと固定の数値表を使用した。製品化では割り当てられたバス／スロットを明示し、ロード要求の完了、取消し、別機のコンテンツ欠落を扱う。試験のあとに得た候補を、Sonicの選択経路とは別に検証する。

## 共通ブラウザー用のProgram一覧

製品側の読み取りを共通化し、工場ProgramのURL、音色名、ライブラリ、Category／Sub Category、Style／Sub Style、GM番号を取得する。現行環境の照合ではProgram 3,629件を一意のURLで区別できた。GM 1〜128とGMキット7件を取得し、Categoryが空の6件も一覧に含めた。`MusicalInstrument` と `MusicalSubStyle` の階層値から表示時に親分類の接頭辞を除ける。工場の表示名が同じProgramはライブラリとURLで区別する。標準音源の初期ピアノとキットもこの一覧を使う。[読み取り処理](../../apps/desktop/src/playback/HalionPresetCatalog.cpp)

一覧を共通化したmacOS Releaseで音源指定のない試験Projectを開き、Core Audioの再生・停止・再演奏を確認した。48 kHzで最初の再生は有信号28,659フレーム、再演奏を含む合計57,318フレーム。各停止後のピークとSoundFont／DLSの有信号フレームは0だった。[共通化後のコールバック記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/halion-default-2026-12-07.7drdkiEk/legacy/catalog-callback.json)

## 再現資料

- 作業一式は [外部ディスクの試験ディレクトリ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/halion-preset-research-2026-12-07.HPrdGQRl) にある。元の独立ホストのソースは前回の [gm-probe.cpp](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/halion-sonic-gm-band-2026-12-07.RruzLDZ8/gm-probe.cpp)。今回の音色選択の記録はすべて独立ホストで採取した。
- [代表資料のアーカイブ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-preset-research-2026-12-07.HPrdGQRl) に読み取り専用カタログ照会、VST3／AUの試験コードとログ、Lua、再現用状態、24 bit PCMと照合結果を保存した。実音の録音と聴取は今回の範囲外。
