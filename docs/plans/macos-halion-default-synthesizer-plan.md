# macOS版でHALion 7を標準音源として使う計画

2026-12-07策定。最新のmacOS C++ Releaseを基準に、HALion 7（VST3）1台で1つのProjectのMIDIパートを演奏し、音色選択・ミックス・WAV書き出しまで行えるようにする。最初の構成はポートAの16パート。HALion Sonic 7は、共通の画面とProject設定を使い、実機で確認した機能から順に対応する。

## 完成時の操作

1. `MIDI/Performance Options → Audio Initialization Settings → Default Synthesizer` で `HALion 7 (VST3)` を選ぶ。個別の音源指定がないPChannel 1〜16を、Project内の同じHALionのA1〜A16へ自動で割り当てる。
2. BandまたはSequenceの `Choose Instrument` から共通の音色ブラウザーを開く。`GM` で `[GM 001] Acoustic Grand Piano` やドラムキットを選ぶか、`全音色` で名前・ライブラリ・Category / Sub Category・Style / Sub Styleから選ぶ。Sequenceで確定した選択は、編集位置で有効なBandの対象PChannelに反映する。
3. Projectを開いたときに開始音色を準備する。演奏中は、準備済みの別スロットへ新しいノートを送ることでBandの境界で音色を替え、前の音を自然に解放する。音量・パン・Expression、AUX Send、公開されたQuick Controlsやエフェクトの値をアプリから操作する。エフェクト構成はアプリから開くHALionエディターで編集できる。
4. Projectを保存し、別起動で音源・音色・配線・ミキサー・エフェクトを復元する。途中位置からの再生と範囲WAVにも、同じ位置で有効なBandと操作値を使う。

## 実装の基準

| 確認済みの項目 | 今回つなぐ部分 |
| --- | --- |
| Sonicの共有ラック、`pvst` によるProject保存、Multiの復元。GM ModeではBandの番号指定で対象chの発音が変化 | 標準音源の設定からラックを自動生成し、同じ配線モデルをHALion 7へ広げる |
| HALion 7のLuaから、登録済みの工場音色の識別子を指定してProgram Tableへ読み込み、対象スロットで発音 | アプリでその場で選んだ識別子の受け渡し、完了・失敗の取得、再起動時の再現 |
| 両製品でローカルの単体 `.vstpreset` を選択スロットに入れ、PCMと別起動で確認 | HALion 7では工場音色と共通のLuaローダーを使う。Sonic 7では公式VST3 APIのスロット選択を検証する |
| MediaBay索引に工場GM 1〜128、別枠のキット7件、階層分類を確認。公開VST3のProgram Listには工場音色名が出なかった | 索引を読み取り専用で使うブラウザーと、Projectに保存できる音色参照 |
| Sonicで空きスロットへの先読みと境界切替をPCMで確認。HALion 7ではバス番号を渡した独立ホストとJUCE試験版でB1が発音 | HALion 7でも同じ境界条件を確認し、必要になった段階で追加ポートを配線する |

[Sonicの共有ラック](../development/halion-sonic-shared-rack-2026-12-07.md) · [GMとBand](../development/halion-sonic-gm-band-2026-12-07.md) · [音色一覧とLua](../development/halion-preset-interfaces-2026-12-07.md) · [VST3 SDKとJUCEの追試](../development/halion-vst3-sdk-juce-2026-12-07.md) · [先読みとPCM](../development/halion-sonic-preload-2026-12-07.md)

## 実装順序と段階ごとの受入

| 段階 | 到達点 | 状態 |
| --- | --- | --- |
| 1 | HALion 7の工場音色を動的に選択し、指定スロットで発音 | [独立ホストで受入](../development/halion-7-factory-selection-2026-12-07.md) |
| 2 | 最新Releaseの標準音源設定から、HALion 7一台を16パートで使用 | [Releaseの設定・保存・再演奏とCTestで受入](../development/halion-default-synthesizer-2026-12-07.md) |
| 3 | BandとSequenceの共通ブラウザー、音色参照の保存と再解決 | [Releaseの音色選択・保存・別起動・欠落復旧とCTestで受入](../development/halion-band-program-browser-2026-12-07.md) |
| 4 | 開始音色の先読み、Band境界、途中再生と範囲WAV | [開始音色の先読みと取消し](../development/halion-start-preload-2026-12-07.md)、[ポートBでのBand切替と保持音](../development/halion-band-slots-2026-12-07.md)、[休符中のAスロット再利用・保存・別起動・範囲WAV](../development/halion-silent-slot-reuse-2026-12-07.md)で受入 |
| 5 | ミキサー、内蔵エフェクトと曲中のオートメーション | [CC7・CC10・CC11、AUX FX 1、Reverb Mix、保存・別起動のWAVとCTestで受入](../development/halion-mixer-2026-12-07.md) |
| 6 | 同一Releaseの統合受入とSonicの対応範囲の確認 | [HALion 7の16パート、途中再生、保存と範囲WAV、SonicのGMと単体Program、全CTest 161件で受入](../development/halion-integrated-release-2026-12-08.md) |

2026-12-08に全6段階を受入。工場音色の分類検索、曲中の先読み切替、公開エフェクトの操作をまとめて使う場合はHALion 7を選ぶ。Sonic 7の初期設定と確認済みの範囲は統合記録に記載した。[HALion Sonic 7の設定と検証範囲](../development/halion-integrated-release-2026-12-08.md#halion-sonic-7)

### 1. 工場音色をアプリから指定する実機試験

- 前回の公式SDK音声ホストとHALion 7用の試験状態を使う。ホストはMediaBayの現在の索引から選ばれたProgramを解決し、選択したプリセットの識別子と対象スロットをHALionへ渡す。最初の候補は、ホストが生成するProject別のデータファイルをLuaが許可された場所から読み、数値のVST3パラメーターで読み込みを要求する構成。制御用Programが必要なら、最初の演奏用16スロットと別に置く。[HALion Luaの外部ファイル仕様](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/Using-External-Files.html)
- `loadPresetAsync` の結果をProgram Tableへ登録し、対象スロットへ設定する。ホストへの応答には要求と対応付けられる識別子、対象、成功または失敗を含める。読み込みコールバック、スロットへの割り当て、最初に正しい音が鳴る時点を測り分ける。連続選択、同じ音色の再要求、Projectを閉じた後の完了、存在しないコンテンツを試す。失敗や取り消された要求では、以前使えていた音色を維持する。[loadPresetAsync](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/loadPresetAsync.html) · [Program TableとSlot Rackへの登録](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/setProgram.html)
- **受入条件。** `[GM 001] Acoustic Grand Piano`、`[GM 129] Stereo GM Kit`、`All Bars` を、固定のLua音色表を書き換えることなく選べる。ch 1・10・16を使い、変更対象の音、別chの対照、直近の要求だけが反映されることをPCMで確認する。成功・失敗をホストから判別し、保存後の別プロセスでも3音色を発音できる。動的な工場音色読込が未成立の場合は原因と未達の条件を記録し、段階2の共有ラックと、段階3の登録済みプリセットの開発を進める。工場音色の自動選択は受入に残す。

### 2. HALion 7を標準音源にする

- 既存のPerformance Optionsの音源選択と設定保存を拡張する。アプリ設定はProjectの既定値、Projectに保存した音源設定はそのProjectで再現する値として扱う。音源指定を保存していないProjectはアプリの既定値に従う。既存の明示的なプラグイン／DLS音色指定とWave再生はそれぞれの経路を保つ。PChannel 17以降を使う曲では初版の自動割り当ての範囲を示し、既存の配線を尊重する。
- 共有ラックの生成、エディターの開閉、Project状態の復元を再利用する。プラグインの識別子と配線を保存し、プロセッサーは1ブロックにつき1回処理する。未導入・ライブラリ欠落・初期化失敗を表示し、Projectの音源指定と参照は保持する。停止中の音源変更を完了してから設定を確定し、失敗時は再試行か明示的な代替音源の選択ができる。
- **受入条件。** 最新Releaseの通常の設定画面から、新規Projectと音源未指定の既存Projectを開いて個別割り当てなしでA1〜A16を使える。同じ音高を別chで重ね、片方だけのNote Off・CC64・Mute・Secondary停止が他へ波及しない。設定の取消し、保存・別起動、プラグイン欠落からの復旧、従来のGeneralUser GS／SoundFont／DLS／明示指定との混在を確認する。[標準音源設定](../../apps/desktop/src/appearance/PerformanceOptionsWindow.h) · [共有ラック](../../apps/desktop/src/playback/PluginRack.cpp) · [既存の回帰試験](../../tests/plugin_rack_tests.cpp)

### 3. BandとSequenceを共通の音色ブラウザーにつなぐ

- MediaBay索引を読み取り専用で照会する。確認済みの `MusicalCategory` と `MusicalInstrument`、`MusicalStyle` と `MusicalSubStyle` から分類を組み立てる。未分類の音色も名前で検索できる。初期表示は対象スロットに使うProgram。LayerとMultiは種別を表示し、Multiを適用できる操作はラック全体の画面に置く。索引が使えない場合も登録済みの単体ファイルとProject内の保存済み音色を表示する。[MediaBayの分類仕様](https://www.steinberg.help/r/halion/7.5/en/halion/topics/managing_sounds/mediabay_r.html)
- GM 1〜128の表示番号とMIDI値0〜127の変換を1箇所に置く。GMキット129〜135を通常のProgram Changeの値に変換しない。工場音色はライブラリ識別子、種別、名前、解決用の識別子をProjectに保存し、ローカル音色はファイル参照も保存する。音色が同名でも選び分けられ、別機で見つからない音色は明示して再選択できる。既存Bandの数値パッチと互換性を保ち、HALion固有の音色参照は拡張情報として扱う。
- 両入口で同じBand編集とUndoを使う。Sequenceはトラックグループと編集位置から有効なBandを決める。選択変更や取消しは、別文書・別PChannelに反映しない。HALion 7では書き出し済みの単体ファイルも同じVST3インスタンスのLuaローダーに渡し、選択スロットへの割当完了を確認する。`IUnitInfo::selectUnit` と `IProgramListData` を使う経路は、Sonic 7の接続候補として段階6へ引き継ぐ。[音色メニュー](../../apps/desktop/src/editors/BandInstruments.cpp) · [Sequenceの音色選択](../../apps/desktop/src/editors/Timeline.cpp) · [スロット指定のPCM検証](../development/halion-vst3-sdk-juce-2026-12-07.md#スロットを選んで単体音色を読み込む)
- **受入条件。** 2つの入口からGMピアノ・キット、GM外の工場音色、登録したローカル単体音色を選択できる。名前と複数の分類を組み合わせて検索し、同名・未分類・欠落を確認する。確定・取消し・Undo／Redo・保存後の別起動で、対象Bandと発音が対応する。

### 4. 先読みと演奏中の切替をつなぐ

- Projectの復元直後と、停止中に開始位置・対象Segment・Bandが変わったときに、開始位置で必要な音色から準備する。保存済みの全体状態は、音源・開始Band・配線が対応するときに開始用として再利用する。読み込み中のPlayは同じ要求の残りを待ち、Stopで取り消せる。準備済みのPlayに固定の待ち時間を追加しない。
- 後続Bandは、旧音色が不要になる空白区間か空きスロットで準備する。境界の新しいノートは準備済みスロットへ、旧音のNote Off・CC64の解除・停止は元のスロットへ送る。空きスロットが足りない場合は、無音区間でのロードを使えるかを判定し、準備できない切替は状態を示す。追加スロットが必要ならHALion 7のポートBを先に実装し、ノート・CC・Stopが同じポートに届くことを確認する。Program TableのPreloadは別途実測し、発音を確認できた条件で使う。[Sonicの境界試験](../development/halion-sonic-preload-2026-12-07.md#演奏中のband切り替え) · [HALionのProgram Table](https://www.steinberg.help/r/halion/7.5/en/halion/topics/program_table/program_table_r.html)
- **受入条件。** 同じProjectで、起動直後・先読み済み・2回目のPlay、途中開始、ループを比較する。初音が正しい音色で鳴り、先読み済みのPlayで追加待機が生じない。Band境界の新音と旧音の保持・解放をPCMで確認し、空きスロットなし、取消し、再要求、起動直後の範囲WAVも照合する。Projectを開いてから準備完了、PlayからTransport開始、最初の正しいPCM、境界の遅れを別々に記録する。約5秒の既存測定は比較条件として使う。[開始待ち時間の比較](../development/halion-sonic-preload-2026-12-07.md#projectを開いてからの再生) · [範囲WAVの先頭欠け](../development/halion-7-followup-2026-11-24.md#範囲wavの先頭欠け)

### 5. ミキサーとエフェクトを操作する

- 既存のBand・SequenceのCC編集から、まず音量CC7、パンCC10、Expression CC11を送る。AUXエフェクトを設定してから、対応するSendのCC91〜94を扱う。プログラムごとの操作はQuick Controlsと公開VST3パラメーターを使う。HALionエディターでエフェクトを追加・設定し、Projectの全体状態に保存する。Sonicに展開する場合も各対応コントロールの発音を照合する。[HALionの工場MIDI割り当て](https://www.steinberg.help/r/halion/7.5/en/halion/topics/midi_editing_and_controllers/midi_controller_assignment_automation_and_factory_c.html)
- パート別の制御とAUXなど全体の制御を、それぞれの対象に届ける。音色や状態を替えた場合は、対象スロット、パラメーター名と値を読み直す。保存後に識別子が以前の対象を指しているかを確認してから適用する。[Reverb MixとCutoffのPCM検証](../development/halion-7-followup-2026-11-24.md#音色固有の操作と音色名) · [HALionのオートメーション](https://www.steinberg.help/r/halion/7.5/en/halion/topics/automation/automation_setting_up_c.html)
- **受入条件。** 同じProjectでパート別の音量・パン・Expression、1系統のAUX Send、Reverb MixまたはCutoffを変更し、対象の音、対照ch、変更後に保存して別起動したWAVを照合する。音色変更後に、保存済み操作が誤ったつまみへ届かないことを確認する。

### 6. 統合受入とSonicへの展開

- macOS arm64 Releaseで新規Projectを作り、HALion 7を選択してGM・ドラム・GM外の工場音色を含む曲を仕上げる。16パートの配線、Band切替、鍵盤試聴、途中からの再生、エフェクト調整、保存・別起動、範囲WAVを一巡する。プラグイン未導入とコンテンツ欠落を別々に試し、復旧後に同じProjectを再演奏する。HALion 7の設定へ変更していない環境の通常入口と旧Projectも回帰確認する。
- Sonicでは既存のGM Modeと共有ラックを土台に、標準音源の設定・共通ブラウザー・ローカル単体プリセットを同じ操作から利用できるか確認する。GM Modeのスロット10の扱いを保つ。GM外の工場音色の自動選択は、対象スロットの発音と別起動を確認した時点でSonicの対応範囲に加える。HALion 7の統合受入は先に進める。

## 証拠と進捗の残し方

通常のmacOS Releaseビルドと関連CTestを使い、最終候補で全CTestを行う。段階ごとに、使用したアプリ・プラグイン・ライブラリの版、Projectと操作、構成・ビルド・起動、Core Audio callbackのPCM、WAV、物理出力の録音・聴取の実施範囲を区別し、`docs/development/` の実行記録へ残す。受入条件を確認した段階に実行記録をリンクし、この計画の状態を更新する。外部作業ディスクの出力先を確認してからビルドを開始し、試験素材と証拠は既存の外部ディスク運用に従う。[開発環境](../development/building.md) · [外部ディスクの運用](../development/external-storage.md) · [リポジトリ構成](../architecture/repository-layout.md)
