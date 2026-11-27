# DirectMusic Producerの日本語UI用語対応表

macOS版の日本語UIで使う推奨表記。英語欄にはアプリの表示名と、画面や資料を照合するときに役立つ別表記を載せた。[現在の日本語訳](../../apps/desktop/src/appearance/JapaneseText.inc) · [文書の種類](../../modules/formats/src/directmusic.cpp#L158) · [追加できるトラック](../../apps/desktop/src/editors/SegmentCreation.cpp#L545)

- 音楽上の意味がすぐ伝わるものは「拍子」「歌詞」「小節線」のように訳す。DTMで定着した「ノート」「ピアノロール」「スナップ」「クオンタイズ」「ベロシティ」はカタカナで揃える。[Logic Proのノート編集](https://support.apple.com/ja-jp/guide/logicpro/lgcpa904cb3a/mac) · [Logic Proのスナップ設定](https://support.apple.com/ja-jp/guide/logicpro/lgcpf7c0f66a/mac)
- DirectMusic固有の名前は「セグメント」「コードマップ」「サインポスト」のように原語と照合できる表記を使う。「音色セット」のように仕事内容が伝わる訳を採る場合は、ヘルプの初出で「音色セット（Band）」と併記する。
- `MIDI`、`DTM`、`DLS`、`SMF`、`VST3`、`PChannel` などは英字表記を使う。固有の機能名や規格名を示す文字列、拡張子、ユーザーが入力した名前にも、元の表記を使う。
- 見出しやボタンには短い表記を使い、意味の補足はツールチップやヘルプに回す。同じ機能はメニュー、ツールバー、プロパティ、プロジェクトツリーで同じ呼び方にする。

## 文書と構成

| 英語の用語 | 推奨する日本語 | 意味・表示例 |
| --- | --- | --- |
| Project | プロジェクト | 編集するファイルや参照をまとめる単位。 |
| Project Tree / Tree View | プロジェクトツリー | プロジェクトと配下の文書・要素を表示するツリー。一般的な部品名として述べるときは「ツリービュー」。 |
| Reference Project | 参照プロジェクト | 作業中のプロジェクトから文書を参照するために開く別プロジェクト。 |
| Segment | セグメント | トラックをまとめた再生単位。曲、曲の一部、効果音などを収められる。「セグメントのプロパティ」。 |
| Track / Strip | トラック／トラック行 | データの種類・まとまりは「トラック」、タイムライン上の帯を指すときは「トラック行」。 |
| Track Group / Track Group Assignment | トラックグループ／トラックグループの割り当て | 拍子などの情報をどのトラック群と共有するかを指定する。 |
| Sequence | シーケンス | ノートやMIDIイベントを時間順に並べた演奏データ。「シーケンストラック」「シーケンスツールバー」。 |
| Part | パート | シーケンス、パターン、ウェーブなどの内部にある演奏の構成単位。「シーケンスパートを追加」。 |
| Pattern | パターン | 繰り返しや再利用に使う演奏のまとまり。スタイル内やパターントラック内で編集する。 |
| Style | スタイル | パターン、モチーフ、音色セットなどを収めた伴奏素材。「スタイル参照」。 |
| Motif | モチーフ | 独立して呼び出せる短いフレーズ。 |
| Variation | バリエーション | パターンやウェーブに用意された演奏候補。「バリエーション 1」。 |
| Band | 音色セット | 複数のPChannelに使う音色や音量、パンなどの設定をまとめたもの。「既定の音色セット」。 |
| ChordMap / Chordmap | コードマップ | コードの接続候補を定義した文書。コード進行の生成に使う。 |
| AudioPath / Audiopath | オーディオパス | PChannelからバッファやエフェクトを通って出力に至る経路を定義する文書。 |
| DLS Collection | DLSコレクション | DLSの音色と波形などをまとめた文書。 |
| Wave / Wave Document | ウェーブ／ウェーブ文書 | 文書の種類やトラック名では「ウェーブ」、波形エディターの描画を指すときは「波形」、`.wav` は「WAVファイル」。 |
| Container | コンテナ | 文書の実体や参照をまとめ、再生時などに使えるようにする文書。 |
| Script / Script Routine | スクリプト／スクリプトルーチン | 処理を記述する文書と、そこから個別に呼び出せる処理単位。 |
| ToolGraph | ツールグラフ | 演奏イベントに作用するツールと、その処理順や対象PChannelを定義する文書。 |
| Alias / Content Identifier | 別名／コンテンツ識別子 | コンテナに含めた項目を参照する名前と、スクリプト側から参照する識別子。 |
| Design / Design File | 編集用／編集用ファイル | ファイルプロパティで、制作時に開く側を示す。 |
| Runtime / Runtime File | 実行用／実行用ファイル | ファイルプロパティで、実行環境に渡す側を示す。文章中で実行される時点を指す場合は「実行時」。 |
| Embed Runtime / Reference Runtime | 実行用ファイルに埋め込む／実行時に外部参照する | 前者は内容を含め、後者は参照先を通じて利用する。ツリーの分類名は「埋め込み」「外部参照」。 |
| Locate in Tree / Resolve Reference | ツリーで表示／参照先を解決 | ツリー内で項目を表示する操作と、参照先を特定する操作を区別する。 |

## トラックの表示名

トラック追加ダイアログでは「〜トラック」を付ける。タイムラインの狭い見出しでは短い表記を使う。例として「1: TimeSig」は「1: 拍子」、「1: 1 (1): Sequence」は「1: 1 (1): シーケンス」となる。表示順や番号は英語UIと対応させる。[トラック追加ダイアログの一覧](../../apps/desktop/src/editors/SegmentCreation.cpp#L545) · [タイムラインのトラック名](../../apps/desktop/src/editors/Timeline.cpp#L752)

| 英語の表示名 | ダイアログでの推奨名 | 短い見出し |
| --- | --- | --- |
| Band Track / Bands | 音色セットトラック | 音色セット |
| Chord Track / Chords | コードトラック | コード |
| Chordmap Track | コードマップトラック | コードマップ |
| Groove Track / Grooves / Command Track | グルーヴトラック | グルーヴ |
| Lyric Track / Lyric | 歌詞トラック | 歌詞 |
| Marker Track / Marker | マーカートラック | マーカー |
| Mute Track / Mute | ミュートトラック | ミュート |
| Parameter Control Track | パラメーター制御トラック | パラメーター制御 |
| Pattern Track / Pattern | パターントラック | パターン |
| Script Track / Script | スクリプトトラック | スクリプト |
| Segment Trigger Track / SegmentRef | セグメントトリガートラック | セグメントトリガー |
| Sequence Track / Sequence | シーケンストラック | シーケンス |
| Signpost Track / SignPost / Signposts | サインポストトラック | サインポスト |
| Style Track / Styles | スタイルトラック | スタイル |
| Tempo Track / Tempo | テンポトラック | テンポ |
| TimeSig Track / Time Signature | 拍子トラック | 拍子 |
| Wave Track / Wave | ウェーブトラック | ウェーブ |
| Velocity | ベロシティ | ベロシティ |
| CC Track / CC lane | CCレーン | CC |
| Var Switch Point | バリエーション切り替え点 | バリエーション切り替え点 |

## タイムラインとノート編集

基本の編集用語は日本語版DAWの表記を参考にした。位置を指定する「グリッド」と、目で見る「グリッド線」は説明文で区別する。[Logic Proのルーラと再生ヘッド](https://support.apple.com/ja-jp/guide/logicpro/lgcpf7c0ec53/mac) · [Logic ProのMIDIクオンタイズ](https://support.apple.com/ja-jp/guide/logicpro/lgcpbc6a2df2/mac)

| 英語の用語 | 推奨する日本語 | 意味・表示例 |
| --- | --- | --- |
| Timeline / Timeline Ruler | タイムライン／ルーラー | 時間軸で編集する領域と、その目盛りを表示する領域。 |
| Playhead / Play Cursor | 再生ヘッド | 再生位置を示す線。設定欄の値を指す場合は「再生位置」。 |
| Edit Cursor / Current Position | 編集カーソル／現在位置 | 挿入・編集の基準位置。再生中の位置を指すときは「再生位置」。 |
| Piano Roll / Keyboard | ピアノロール／鍵盤 | ノートの長さと音高を編集する領域と、音高表示や試聴に使う鍵盤。 |
| Note / Pitch / Velocity | ノート／ピッチ／ベロシティ | ノートは編集対象の音符データ、ピッチは音の高さ、ベロシティは打鍵の強さを表す値。 |
| Note Length / Note Duration | ノートの長さ | ノートが持続する時間。 |
| Transpose / Octave / Semitone / Cent | 移調／オクターブ／半音／セント | 値の表示では元の単位を使う。 |
| Measure / Bar / Barline | 小節／小節線 | MeasureとBarは「小節」。境界線は「小節線」。 |
| Beat / Beat Line | 拍／拍線 | 拍は時間の単位、拍線はその境界を示す線。 |
| Grid / Grid Line / Tick | グリッド／グリッド線／ティック | グリッドは拍を分ける編集単位、ティックはMIDI系の時間を数える細かい単位。「グリッド線」は画面の線。 |
| Grids Per Beat | 1拍あたりのグリッド数 | 拍をいくつに分割するか指定する。 |
| Time Signature / TimeSig / Meter | 拍子 | 4/4、6/8など。 |
| Tempo / BPM | テンポ／BPM | 演奏の速さと、その表示単位。 |
| Snap / Snap To | スナップ | 挿入やドラッグの位置合わせ。選択肢は「なし／グリッド／拍／小節線」。 |
| Quantize / Quantize to Snap | クオンタイズ／スナップに合わせてクオンタイズ | すでにあるノートなどを設定したタイミングに揃える。 |
| Quantize Strength | クオンタイズの強さ | 元の位置をどの程度残すかを指定する割合。 |
| Range Selection / Marquee Selection | 範囲選択／矩形選択 | 時間範囲を選ぶ操作と、四角形でイベントを囲む操作。 |
| Merge / Overwrite | 結合／上書き | 貼り付けで既存のイベントと合わせる方式と、対象範囲を置き換える方式。 |
| Loop / Loop Start / Loop End | ループ／ループ開始／ループ終了 | セグメント、ウェーブなどを繰り返す範囲。 |
| Loop Count / Infinite Loop | ループ回数／無限ループ | 反復回数の指定。操作説明では画面が数える回数に合わせる。 |
| Music Time / Clock Time / Reference Time | 音楽時間／実時間 | 小節・拍に基づくMusic Timeと、分・秒で表せるClock Time・Reference Time。 |
| Logical Time / Belongs To | 所属位置 | ノートやイベントが属する小節・拍・グリッドなどの基準位置。 |
| Start Time / Time Offset | 開始位置／オフセット | 実際にイベントが始まる位置と、基準位置からのずれ。入力が秒なら「開始時刻」も使える。 |
| Marker / Play Marker | マーカー／再生マーカー | マーカーは目印の総称。「次の再生マーカー」は再生・切り替えの境界として使う種別。 |
| Enter Switch Point | 切り替えの進入点 | 切り替え先へ入れる位置。「次の再生マーカー」と区別する。 |
| Vertical Mode / Keyboard Follow / Page Turn | 縦表示モード／鍵盤追従／ページ送り | セグメントの表示方向と、縦表示中の再生画面の追従方式。 |

## 再生と切り替え

メイン再生とセカンダリ再生はDirectMusicで異なる役割を持つため、再生ボタンの短縮表記でも区別する。[独立したセカンダリと切り替えの実装記録](../development/reconstruction-r3-secondary-transition-2026-11-11.md) · [メイン再生の予約](../development/reconstruction-gui-primary-queue-2026-11-12.md)

| 英語の用語 | 推奨する日本語 | 意味・表示例 |
| --- | --- | --- |
| Transport / Transport Controls / Transport Options | 再生／再生コントロール／再生オプション | 再生・停止・録音などの操作と設定。 |
| Primary Segment / Primary | メインセグメント／メイン | 主に再生するセグメント。「メインを再生」。 |
| Secondary Segment / Secondary | セカンダリセグメント／セカンダリ | 個別に開始・停止でき、メインに重ねて鳴らせるセグメント。 |
| Secondary Segment Toolbar | セカンダリ再生ツールバー | セカンダリを呼び出す複数の枠を持つツールバー。 |
| Controlling Segment / Control Secondary | 制御用セグメント／制御用セカンダリ | 再生全体で共有するテンポなどを制御できる指定。画面に応じて対象を補う。 |
| Segment Trigger / Motif Trigger | セグメントトリガー／モチーフトリガー | タイムライン上の位置からセグメントやモチーフを呼び出すイベント。 |
| Transition / Destination | 切り替え／切り替え先 | 演奏中のセグメントを次のセグメントへつなぐ操作と、その行き先。 |
| Direct Transition / Bridge | 直接切り替え／つなぎ | 「つなぎ用セグメント」は、次に移る前に挟むセグメント。 |
| Primary Queue / Append to Primary Queue | メイン再生の予約／メイン再生の予約に追加 | 先行するメインセグメントが終了してから順に再生する。 |
| Performance Boundary / Start Boundary | 再生境界／開始境界 | 再生や切り替えを始められるタイミング。境界タブ内では「開始タイミング」としても読める。 |
| Immediate / Next Grid / Next Beat / Next Bar | 即時／次のグリッド／次の拍／次の小節 | 予約開始や停止のタイミングの選択肢。 |
| Segment End / Next Play Marker | セグメントの末尾／次の再生マーカー | 区間の終端で切り替える方式と、マーカーの位置まで待つ方式。 |
| Align to Beat / Align to Barline / Valid Start | 拍に合わせる／小節線に合わせる／開始できる位置 | 合わせ先の境界と、切り替え先で開始を許可する位置の条件。 |
| Prepare Time / After Prepare Time | 準備時間／準備時間の後 | 再生の準備のために確保する時間。 |
| Invalidation / Cut Off | 切り替え時の音の扱い／打ち切る | 画面の設定では、切り替え時に鳴っている音を打ち切るかなどを示す。SDKの項目名を示すときは「無効化（Invalidation）」。 |
| Play / Stop / Play From Start | 再生／停止／開始位置から再生 | Play From Startは、セグメントに設定した開始位置から再生する。 |
| Audition / Audition Settings | 試聴／試聴設定 | 音色、鍵盤、パターン、モチーフなどを確認するために鳴らす。 |
| Playback Rate / Speed | 再生速度 | 比率で調節する項目。「テンポ」はBPMやテンポイベントに使う。 |
| Elapsed / Offset | 経過時間／先頭からの位置 | ステータスバーでは、再生を開始してからの時間と、セグメントの先頭を基準にした位置を区別する。 |
| Mute / Solo / Panic (All Notes Off) | ミュート／ソロ／全発音停止（パニック） | 一部の発音を抑える、選んだ対象を聴く、発音を一括で止める操作。MIDIメッセージのAll Notes Offは「全ノートオフ」。 |
| Metronome / Count-in | メトロノーム／カウントイン | 拍に合わせて鳴らすクリックと、再生や録音を始める前の予備カウント。 |
| Record MIDI / MIDI Capture / WAV Capture | MIDI録音／演奏のMIDI収録／演奏のWAV収録 | 入力を録音する操作と、再生された演奏を記録する操作を区別する。 |

## 伴奏・和声・スクリプト

グルーヴイベントは内部形式でCommand Trackに保存される。グルーヴレベルやフィルインなどで、スタイルの伴奏パターンの選び方に影響する。[MicrosoftのCommandイベント仕様](https://learn.microsoft.com/en-us/previous-versions/ms807908%28v%3Dmsdn.10%29) · [グルーヴとフィルの実装記録](../development/reconstruction-r6-command-2026-11-11.md) · [コード進行生成の実装記録](../development/reconstruction-r5-chordmap-2026-11-11.md)

| 英語の用語 | 推奨する日本語 | 意味・表示例 |
| --- | --- | --- |
| Groove / Groove Level / Groove Range | グルーヴ／グルーヴレベル／グルーヴレベルの変動幅 | レベルは伴奏パターンを選ぶための値。変動幅はその値にランダムな変化を加える範囲。 |
| Command / Insert Command | グルーヴイベント／グルーヴイベントを挿入 | グルーヴトラックでの表記。設定のショートカット一覧なら「コマンド」、macOSのキーは「Commandキー」。 |
| Embellishment | 伴奏の変化 | グルーヴイベントでイントロやフィルインなどを指定する項目。 |
| Intro / Fill / Break / End / End and Intro | イントロ／フィルイン／ブレイク／エンディング／エンディング＋イントロ | 伴奏に変化を加える種類。 |
| Repeat Pattern / Variation Play Order / Variation Seed | パターンの反復／バリエーションの再生順／バリエーションのシード | 再選択・再生の順序と、ランダム選択の再現に使う値。 |
| Variation Lock / Variation Lock ID | バリエーションの連動／バリエーションのロックID | 複数パートの選択を連動させる設定と、その組を指定する番号。 |
| Chord / Chord Progression | コード／コード進行 | 和音と、その時間的な並び。 |
| Chord Root / Chord Tones / Inversion | ルート音／コード構成音／転回形 | コードの基準音、構成音、音の並び方。 |
| Scale / Key / Key Range | スケール／調／鍵盤範囲 | 音階を「スケール」、調性を「調」とし、鍵盤の範囲を表すKeyには「鍵盤」を使う。 |
| Chord Level / SubChord | コードレベル／サブコード | コードのどの層を演奏に使うかを指定する設定と、その層の和声情報。 |
| Signpost / Signpost Group | サインポスト／サインポストグループ | コード進行を生成するときに使う目印と、そのグループ。 |
| Cadence | カデンツ | フレーズの区切りを作る終止進行。ヘルプの初出では「カデンツ（終止進行）」。 |
| Compose Chords | コード進行を生成 | コードマップやサインポストを使ってコードの並びを作る操作。 |
| Parameter Control / Parameter Curve | パラメーター制御／パラメーターカーブ | 音量やエフェクトなどの値を時間に沿って変える。ヘルプでは「オートメーション」と説明できる。 |
| Instant / Linear / Exponential / Logarithmic / Sine | 即時／直線／指数カーブ／対数カーブ／サインカーブ | コントローラーやパラメーターの値の変わり方を指定する。 |
| Routine / Call Routine(s) / Message Window | ルーチン／ルーチンを実行／メッセージウィンドウ | スクリプト内の処理単位、実行する操作、診断やメッセージを読む画面。 |
| Before Time Stamp / At Time Stamp | 指定時刻の前／指定時刻 | スクリプトルーチンを呼び出すタイミングの選択肢。 |

## 音源・MIDI・オーディオ

MIDIメッセージ名は国内向けDAWの表記を参考にした。オーディオ経路では「バス」「センド」「パン」のような既存のDTM用語を使う。[CubaseのMIDIメッセージ名](https://www.steinberg.help/r/cubase-pro/15.0/ja/cubase_nuendo/topics/midi_remote/midi_remote_item_properties_r.html) · [Cubaseの音色選択](https://www.steinberg.help/r/cubase-pro/15.0/ja/cubase_nuendo/topics/recording/recording_selecting_a_sound_t.html?contentId=e0YCanwpg4ks~qM8MkyZzA) · [Logic Proのチャンネルストリップ](https://support.apple.com/ja-jp/guide/logicpro/lgcpbc219210/mac)

| 英語の用語 | 推奨する日本語 | 意味・表示例 |
| --- | --- | --- |
| PChannel / MIDI Channel | PChannel／MIDIチャンネル | PChannelはDirectMusicの論理的な演奏チャンネル。「PChannel 1」「PChannelの割り当て」。MIDIチャンネルはMIDI規格のチャンネル。 |
| Instrument / Instrument Name / No Instrument | 音色／音色名／音色なし | 音色セットやDLSで扱う発音の設定。「音色を選択」。 |
| Plug-in Instruments | プラグイン音源 | AUやVST3の音源を選ぶ機能。 |
| Bank / Program / Patch | バンク／プログラム／音色番号 | バンクは音色のまとまり。ProgramやPatchの数値欄ではバンク内の音色番号を表す。 |
| Bank Select / Program Change | バンクセレクト／プログラムチェンジ | 音色バンクとプログラムを指定するMIDIメッセージ。 |
| Control Change / Controller / Controller Curve | コントロールチェンジ（CC）／コントローラー／コントローラーカーブ | CCはMIDIメッセージの種別。アプリのCCレーンにはピッチベンドなどの表示も含まれる。 |
| Pitch Bend / PBend | ピッチベンド | MIDIで連続的に音高を変えるイベント。 |
| Channel Aftertouch / Mono AT / Poly AT | チャンネルアフタータッチ／ポリフォニックアフタータッチ | チャンネル全体にかかる打鍵後の圧力と、音ごとにかかる圧力。狭い欄では「チャンネルAT／ポリAT」。 |
| Modulation / Expression Controller / Sustain | モジュレーション／エクスプレッション／サステイン | CC 1、CC 11、CC 64。「11 エクスプレッション」のように番号を残す。鍵盤のMod Wheelは「モジュレーションホイール」。 |
| RPN / NRPN / MSB / LSB | RPN／NRPN／MSB／LSB | MIDIパラメーターやバンク欄で使う略号。 |
| Synthesizer / Synth Status / Output Status | シンセサイザー／シンセの状態／出力の状態 | 発音エンジン、その発音状況、PChannelなどの出力状況。 |
| Voice / Polyphony / Voice Limit | 発音ボイス／同時発音数／最大同時発音数 | 個別の発音枠、同時に鳴る数、その上限。 |
| Gain / Volume / Pan / Attenuation | ゲイン／音量／パン／減衰 | 信号の増減、音量、左右定位、信号を弱める量を区別する。 |
| Routing / Route / Port / Bus | ルーティング／経路／ポート／バス | 全体の配線、個別の接続、入出力ポート、信号をまとめる経路。 |
| Buffer / Mix-in Buffer / Send | バッファ／ミックス先バッファ／センド | AudioPathの処理用バッファ、センドを受けるバッファ、信号を別経路へ送る処理。 |
| Effect / Reverb / Dry / Wet | エフェクト／リバーブ／原音／エフェクト音 | エフェクトの種類やミックスに使う表記。 |
| DLS Conditions | DLS条件 | 試聴時などにDLSの条件判定で使用する設定。 |
| Region / Key Group / Velocity Range | リージョン／キーグループ／ベロシティ範囲 | DLSのリージョンは波形を割り当てる鍵盤範囲とベロシティ範囲などの設定。キーグループは同じ組の発音を制御する。 |
| Articulation / Envelope / EG1 | アーティキュレーション／エンベロープ／EG1 | DLSの発音特性、その時間変化、音量エンベロープを示す略号。 |
| Attack / Decay / Sustain / Release | アタック／ディケイ／サステイン／リリース | エンベロープで、立ち上がり、減衰、持続レベル、鍵盤を離した後の変化を設定する。 |
| Sample / Wave Pool | サンプル／波形プール | 発音に使う波形素材と、それを集めた一覧。Samplesが計数欄の場合は「サンプル数」。 |
| Root Note / Fine Tune | 基準音／微調整 | ウェーブを元の高さで鳴らす音と、細かなピッチ調整。コードのRootには「ルート音」を使う。 |
| Sample Rate / Sample Size / PCM | サンプルレート／ビット深度／PCM | 音声の時間・振幅の分解能と、音声データの符号化方式。ここでのSample Sizeは1サンプルあたりのビット数。 |
| Zero Crossing / Snap to Zero | ゼロ交差／ゼロ交差にスナップ | 波形がゼロを横切る位置と、編集端点をそこに合わせる操作。 |
| Loop and Release | ループ後にリリース | ノートオフ時にループを抜け、残りの波形を再生する方式。 |
| MIDI / SMF / WAV / DLS / GM / GS / AU / VST3 / DTM | 英字表記を使用 | 例は「MIDIファイル」「標準MIDIファイル（SMF）」「WAV書き出し」「DLSコレクション」「AU・VST3音源」。 |

標準MIDIファイルの形式名としてSMF、音色の互換規格としてGM、音色データの形式としてDLSを使う。[The MIDI AssociationのStandard MIDI Files](https://midi.org/standard-midi-files) · [DLSの音色とサンプルの実装記録](../development/reconstruction-r4-dls-2026-11-11.md) · [AudioPathのルーティング実装記録](../development/reconstruction-r6-audiopath-2026-11-11.md)

## アプリ内の操作と表示例

| 英語の用語 | 推奨する日本語 | 意味・表示例 |
| --- | --- | --- |
| Settings / Properties | 設定／プロパティ | アプリ全体の「設定」と、選択した文書・トラック・イベントの「プロパティ」。 |
| Standard Toolbar / Workspace Toolbar | 標準ツールバー／ワークスペースツールバー | ツールバーの名前。 |
| Bookmarks / Status Bar | ブックマーク／ステータスバー | 登録した場所・対象を呼び出す機能と、ウィンドウ下部の状態表示。 |
| Add-Ins / Experimental Features | アドイン／実験的な機能 | メニュー名と設定画面の項目名。 |
| Dock / Float | ドッキング／フローティング | ボタンやメニューの動詞は「ドッキングする」「フローティングにする」。 |
| Track Header / Track Selector | トラック見出し／トラック選択ボタン | タイムライン左の見出しと、その左端の選択ボタン。 |
| Expand / Collapse | 展開／折りたたむ | プロジェクトツリーやトラック行の開閉。文書を開く操作は「開く」。 |
| Import / Export / Insert Files | 読み込み／書き出し／ファイルを挿入 | 形式を取り込む、別形式に出力する、プロジェクトにファイルを追加する操作。 |
| Runtime Save As… | 実行用ファイルとして保存… | 実行用形式での保存。既存の「名前を付けて保存…」と区別できる表記。 |
| Info / Flags / GUID | 情報／フラグ／GUID | タブ名や識別子の欄。個別のフラグは「再生を有効にする」のように効果で表現する。 |
| Default / None / Auto | 既定／なし／自動 | 既定値を使う指定、無指定、自動選択。スナップのNoneは「なし」。 |
| Cut / Copy / Paste / Delete | カット／コピー／ペースト／削除 | メニューと右クリックメニューで統一する。 |
| Undo / Redo / Apply | 取り消す／やり直す／適用 | 編集履歴の操作と、設定を反映する操作。 |

| 英語のラベル | 日本語UIでの表示例 |
| --- | --- |
| Groove Level Properties | グルーヴレベルのプロパティ |
| Default Band | 既定の音色セット |
| Add Sequence Part… | シーケンスパートを追加… |
| Insert / Assign Segment Trigger | セグメントトリガーを挿入・割り当て |
| MIDI File(s) as Segment(s)… | MIDIファイルをセグメントとして読み込み… |
| Snap: Barline | スナップ：小節線 |
| Start at Next Play Marker | 次の再生マーカーから開始 |
| Use Segment’s Default | セグメントの既定値を使用 |
