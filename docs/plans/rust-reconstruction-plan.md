# DirectMusic Producer CloneのRust版再構築計画

2026-11-26策定。macOS arm64を最初の対象とし、検証済みのRustプロトタイプを複数文書の共通画面に広げる。現行Mac版の操作、保存データ、再生結果を引き継ぎ、アプリが描くUIにはWindowsクラシックスタイルを一貫して適用する。最初の到達点は、2つのSegmentを開いた状態で、編集、Properties、再生、保存、フォーカスの対象を正しく扱い、別起動で復元できるRelease候補とする。[技術基盤](../notes/rust-technology-foundation-2026-11-26.md) · [プロトタイプの最終判定](rust-prototype-cpal-validation-plan.md#7-最終判定) · [複数文書への進行判断](../decisions/0005-rust-multi-document-prototype.md)

## 1. 比較基準と範囲

- **操作とデータの主基準は現行Mac版のRelease。** 保管済みのWGUI-17-01とS1〜S6の入力・出力を回帰基準にする。WGUI-17-01以降に現行版へ入った機能や修正は、対象のReleaseとソースの版を対応づけて比較ケースを追加する。試験ごとに候補のハッシュ、素材を含むProject一式、開始状態、OS、描画倍率、音源と音声設定を記録する。既存の基準PCMと比較するときは、記録にある音源を使う。[現行Mac版の計画](macos-windows-gui-followup-9ceedcdd-plan.md) · [WGUI-17-01統合受入](../development/wgui-17-01-2026-11-21.md)
- **外観はWindowsクラシックスタイルを適用済みの現行画面と既存の原版観測を参照する。** 現行版でJUCE標準の外観が残る箇所はスタイルの適用漏れとして扱う。その画面の操作・項目・値は引き継ぎ、見た目は第3節の共通部品に合わせる。出典の種類と、観測値・採用値の違いを記録する。[原版の参照基準](../reference/directmusic-producer-macos-baseline.md) · [原版GUIの資料台帳](macos-original-gui-source-register.md)
- **原版の追加比較は、Rust版で相当する操作が通るようになってから行う。** 現行版と既存資料だけでは判断できないケースをCrossOver上の5.3.0.900で確認し、環境差の切り分けが必要なケースをUTMのWindows XPでも照合する。原版の版、入力、操作前後、実際に観測した結果を記録する。UTMでは操作を一つずつ送り、反映を待つ。[CrossOverの観測](../development/original-producer-macos-runtime-2026-11-22.md) · [UTMの観測手順](../development/original-producer-utm-xp-2026-11-23.md)
- 現行版で使える機能を、ソースの入口と実機操作の両方から機能別に棚卸しする。WGUI-08〜17とS1〜S6を移植順と回帰の索引に使い、後から追加された設定・日本語表示、音源・プラグイン、実験機能は対応する検証記録をひも付ける。現行版で未検証の項目は来歴と検証条件を引き継ぐ。[現行版の操作と検証範囲](../development/building.md) · [S1〜S6の定義](directmusic-producer-macos-reconstruction-plan.md#8-代表的な受入シナリオ)

## 2. 実装の境界

| 領域 | 方針 |
| --- | --- |
| アプリと画面 | `apps/rust-prototype/`の検証済みコードから進める。Rustがウィンドウ、入力、文書窓の表示状態、コマンドの配送、描画を担当する。共通ペイン・ダイアログの配置はTaffy、Timeline・ピアノロール・波形・グラフの座標計算と入力判定は専用実装を使う。 |
| 描画と文字 | `winit`と`vello_gpu`＋`wgpu`を使い、音声コールバックに必要なCPU時間を確保するためGPU描画を標準とする。GPU初期化や表示に問題がある場合は`tiny-skia`＋`softbuffer`を使う。両経路でレイアウト、テキスト組版、座標変換、描画の指示と入力判定を共有する。文字はParley＋skrifa、アクセシビリティはAccessKitを使う。 |
| 文書・形式・音楽処理 | `modules/project`、`modules/formats`、`modules/music`、`modules/engine`を再利用する。文書、参照解決、履歴、演奏位置は既存のセッションとエンジンで管理する。Rustは識別子を使って対象を指定し、表示用データを受け取る。機能の移植時に、現行版の画面から独立している再生・書き出し処理を共用できる配置へ移す。 |
| RustとC++の接続 | 検証済みのC ABIを拡張する。Project、文書、再生の所有者と寿命、文字列・バッファの保持期間、エラーの返却方法を入口ごとに明記する。文書を閉じる途中や出力エラー時も、再生状態の更新、コールバックの停止、参照の解放の順序を保つ。 |
| 音声出力とプラグイン | 最初の共通画面はJUCE出力で照合する。CPALは検証済みのmacOS構成で選べる出力とし、どちらも同じエンジンで演奏する。JUCEのMIDI・VST3／AUホストを共用し、音色状態の復元・再生・書き出しを比較する。アプリのプラグイン管理画面はRustで描く。 |
| ビルドと比較環境 | CargoとルートCMakeを使う。初期は`PRODUCER_BUILD_RUST_PROTOTYPE`と`producer_rust_prototype`を入口とし、現行Mac版のビルドと並べて比較する。JUCEの固定submoduleと`Cargo.lock`を使い、使用した版を記録する。ビルド、Projectの作業コピー、採取資料と保管先は外部ディスクの開発手順に従う。 |

試作のブリッジは現行アプリの`src/playback`にあるソースの一部を直接コンパイルしている。共用する機能を順に確認して、画面固有の状態を分け、現行版とRust版から同じ処理を呼べるようにする。`modules/music`のJUCE・OS・GUIからの独立性を保ち、`legacy/windows/`は資料と比較用に使う。[試作のCMakeターゲット](../../apps/rust-prototype/CMakeLists.txt) · [試作のC ABI](../../apps/rust-prototype/bridge.h) · [リポジトリ構成](../architecture/repository-layout.md) · [外部ディスクの開発手順](../development/external-storage.md)

## 3. Windowsクラシックスタイルの適用

アプリが描く操作部品には、共通の色、立体枠、余白、文字、選択色、フォーカス表示、行高と入力状態を使う。適用済みの現行画面から数値と状態を採り、見本のない部品は既存の原版観測と共通部品の寸法から決める。画面ごとの描画と操作判定は同じ部品を使い、通常・押下・選択・無効・フォーカス、該当する展開・ドラッグ・編集状態を確認する。

| 優先 | UIの棚卸しと移植先 | 受入で確かめる状態 |
| --- | --- | --- |
| 共通画面 | 内部文書窓の枠とタイトル、メニューバー、右クリックメニュー、サブメニュー、ツールバー、ステータス欄、スプリッター | 前面と背面、最小化・最大化・復元、無効メニュー、チェック、サブメニュー、狭幅の行送り |
| 編集フォーム | ボタン、チェック、ラジオ、コンボボックスと候補一覧、タブ、テキスト・数値欄、スピン、スライダー、色選択 | 無効・既定・選択・押下・フォーカス、上下キーでの選択と確定／取消し、日本語の文字幅と編集 |
| 一覧と編集面 | Project Tree、表と列ヘッダー、プロパティ欄、縦横スクロールバー、Timeline・ピアノロール・波形・グラフ内の操作部 | 畳み・展開、選択、ドラッグ先、スクロールの矢印・つまみ、選択とフォーカスの描画、ズーム後のクリック位置 |
| 一時的に出るUI | アプリの確認、警告、エラー、進捗、ツールチップ、浮動Properties、設定・補助ダイアログ | 保存／破棄／取消し、再試行、バックグラウンド作業の進捗と取消し、閉じた後のフォーカス復帰 |

棚卸しは、現行版の`ProducerLook`が条件付きで標準描画を呼ぶスクロールバーとポップアップ、`AlertWindow`を呼ぶ確認やエラー、`ColourSelector`を使う音符色ダイアログから始める。呼び出し箇所と実際に開いた状態を対応づけ、Rust版の共通部品と受入ケースに割り当てる。Timeline等の自作描画の中にある小さなボタンやメニューも含め、各画面の受入時に該当する操作部品がWindowsクラシックスタイルで表示されることを確認する。[現行版の外観実装](../../apps/desktop/src/appearance/ProducerLook.cpp) · [確認・警告の入口](../../apps/desktop/src/Main.cpp) · [音符色ダイアログ](../../apps/desktop/src/editors/NoteColourDialog.cpp)

ファイル選択は採用済みのrfdでOSに委ねる。OSの権限画面、IME候補ウィンドウ、OSが管理する枠、必要になった場合のベンダー提供プラグイン画面は各提供元が描画する。前後のアプリ内メニュー、確認画面、入力欄、プラグイン管理は共通のWindowsクラシックスタイルで表示する。[OS連携とプラグイン画面の方針](../notes/rust-technology-foundation-2026-11-26.md#必要に応じて組み込む技術)

## 4. 実施順と各段階の受入

各段階で、一つの操作を通常の入口から編集・再生・保存・復元までつなぐ。入力と音源を固定し、現行版の挙動を比較したうえで段階を進める。

| 段階 | 実装と検証 | 次へ進む条件 |
| --- | --- | --- |
| A. 比較基準と共通部品 | WGUI-17-01と現行版を対応づけ、画面・操作・ファイル・再生・外観の棚卸しを始める。試作ReleaseのEditPositionとStageを回帰に使い、メニュー、入力欄、ボタン、確認、スクロールバーの必要分を共通化する。 | 現行版とRust版を別候補として起動でき、作業コピーと結果を対応づけられる。最初の画面で共通部品の状態を確認できる。 |
| B. 複数文書の共通画面（S1） | メニュー・ツールバー、Project Tree、内部文書領域、Properties、Transportを接続する。新規ProjectとSegment、開閉、保存・別名保存、未保存確認、Tile／Cascade、最小化・最大化・復元、作業状態の復元を入れる。 | 第5節の2文書試験を、Windowsクラシックスタイルの操作部品で完了する。[現行版の2文書・保存・閉じる試験](../development/reconstruction-gui-document-close-2026-11-12.md) |
| C. Segment・SequenceとTransport（S2） | トラック・Part、音符とCC、Tempo／Time Sig、選択・Snap・Clipboard、ズームとスクロールを移す。Primary／Secondary、ループ、境界停止、Transition、キュー、演奏WAV・SMFをつなぐ。 | 操作後のtick・長さ・PChannel、履歴、保存と別起動、先頭／カーソル再生、境界と個別停止、WAV・SMFを現行版に照合できる。[S2の結果](../development/reconstruction-r7-s2-2026-11-12.md) |
| D. Band・DLS・Wave（S3） | 音色とPChannelの割当、DLS Instrument／Region／条件、PCMとループ編集、Waveの配置・Layer・Variation・Propertiesをつなぐ。資産参照と鍵盤試聴、必要な表示・書き出しを移す。 | 既存素材と新規素材で試聴、編集、Treeから配置、保存・別起動後の参照と再演奏を確認できる。[S3の結果](../development/reconstruction-r7-s3-2026-11-12.md) |
| E. Style・Pattern・Motifと和声（S4） | Part共有と独立化、ピアノロール、Variation Choices、内蔵Patternと外部Style、Chord・ChordMap・SignPost、StylePlayerとMotifをつなぐ。 | 保存と別起動後に同じseedの演奏を再生成でき、Motifの重ね再生と個別停止、適用先Bandと和声を照合できる。[S4の結果](../development/reconstruction-r7-s4-2026-11-12.md) |
| F. 残りのトラック、参照、拡張実行（S5・S6） | Command／Lyric／Marker／Mute／Parameter／参照トラック、ScriptとMessage Window、Container、ToolGraph、AudioPathとBuffer別FileOutputを移す。現行版の音源設定、PChannelへのプラグイン割当、状態保存、Help・補助画面・設定を棚卸し順に接続する。 | 時刻付き通知、参照解決、保存後の再演奏、ミックスとBuffer別WAVを確認する。欠落参照、不正ファイル、実行・保存失敗、取消しと再試行で既存データ・再生状態が守られる。[S5の結果](../development/reconstruction-r7-s5-2026-11-12.md) · [S6の結果](../development/reconstruction-r7-s6-2026-11-12.md) |
| G. 統合・配布候補 | 同一Release候補でS1〜S6と追加ケースを通す。画面と操作の残差を照合し、必要な箇所に原版の追加観測を使う。別ディレクトリのクリーン構成でアプリを作り、配布物を展開して検証する。 | 棚卸しの各項目に実装・受入、根拠付きの仕様差、または合意済みの対象外が記録され、展開した候補で編集・保存・別起動・再演奏できる。[現行版の配布候補と照合手順](../development/reconstruction-r7-distribution-2026-11-12.md) |

## 5. 最初の2文書試験

1. 現行Mac版とRust版で、同じProjectの別々の作業コピーを開く。2つのSegmentを内部文書窓で表示し、一方をProject Treeから選択して、他方を前面にする。Tree選択、前面の窓、Properties、Timelineの編集先、Transportの再生先を記録する。対象を切り替えた場合と、現行版で対象が独立して保持される場合を両方試す。
2. 各文書で1音を移動し、片方のUndo／Redoがもう片方の内容と履歴に影響しないことを保存値で確かめる。日本語名を変換して候補位置、選択範囲の置換、確定・取消しを確認する。変換中のEnter・Space・Escは入力欄で処理し、後続の通常入力でショートカットが復帰することを確認する。Tab順、キーボードの操作対象、AccessKit上の名前・役割・フォーカス、別の窓に移った後の復帰を照合する。
3. 一方を再生中に他方を編集し、表示される演奏位置と実際の演奏対象を照合する。前面変更、窓の閉鎖、最小化・復元、アプリ終了の各入口で、再生の継続・停止と対象の引継ぎを現行版の動作に照らす。未確定の入力、保存／破棄／取消し、別名保存、別起動での文書・参照・表示の復元を通す。
4. macOSのRetina 2倍、900／1280 ptで表示と操作を確認する。JUCE出力でGPU・明示的なCPU選択・GPU初期化失敗からのCPU切替を比べ、狭い窓の行送り、スクロール、候補位置、クリック範囲を確認する。保存した内容、再生対象と停止後の状態を描画経路間で照合する。[試作時のGUI・IME・描画切替の証拠](../development/rust-prototype-cpal-2026-11-26.md#判定根拠の索引と保管)

## 6. 記録と完了条件

- **ケース単位で記録する。** 対応するWGUI／S番号、現行版とRust版の版・ハッシュ、入力、入口と操作、比較する値、画面、再生条件、ファイル、判定と次の作業を`docs/development/`に残す。JUCE標準の外観が残っていた箇所は、旧画面の入口と状態、採用した共通部品、Rust版で確認した状態を記録する。計画書には段階の進捗と次に着手できる作業を反映する。
- **各証拠が確認した範囲を示す。** 構成・ビルド・CTestとRustのテスト、実機GUIとIME・アクセシビリティ、Core Audioコールバック、WAV／SMF、実音の録音・聴取、仮想MIDI、物理MIDIの結果を対応づける。文書は保存・別起動・既存の参照復元を確認し、PCMとMIDIはアプリと独立した方法で解析する。バイト差が出た場合は、RIFFの実データや未知チャンク、PCM、MIDIの時刻とイベントを照合して理由を残す。[開発と検証の手順](../development/building.md)
- **描画と音声I/Oは一条件ずつ比較する。** 同一候補・Stage・音源・機器で、まずJUCE出力に固定してGPU／CPUを比べ、次にGPU固定でJUCE／CPALを比べる。48 kHz／256・512 framesの試作結果を比較基準にし、描画時間の分布、処理期限超過、欠落、音切れ、ストリームエラー、WAV／SMFを記録する。外付け音声機器の物理切断・復帰と物理MIDIは、前段で対象外とした条件と利用可能な機材の有無を引き継ぐ。[試作の比較条件と判定](rust-prototype-cpal-validation-plan.md#4-比較条件と判定)
- **配布候補の判定。** 同じ展開済みReleaseでS1〜S6と現行版の追加ケースを通し、機能と操作の照合、保存・再読込・再演奏、アプリ内UIへのWindowsクラシックスタイル適用、設定と依存素材の扱いを確認する。今回確認できたOS・機器・入出力条件と、別途試験する条件を記録する。配布入口の切替は、その候補と比較結果を基に判断する。

## 7. 現在地と最初の作業

プロトタイプとCPALの判定は完了。2026-11-26にA・Bに着手した。現行Mac版の着手時ソースを `macos-release` で構成し、未コミット差分を含むビルド入力と比較バンドルを固定した。Rust版は同一C++セッションで2文書を管理し、Tree・前面のTimeline・Properties・次回のPrimary・実行中の演奏を区別する。AlphaとBravoのノート移動・BravoのUndo／RedoをRetina 2倍の900／1280 ptで照合し、GPU・明示CPU・GPU初期化失敗後のCPUの6構成から同じSGPを保存した。候補09の署名済み追試用バンドルで、日本語IMEの候補・確定・取消しを6構成で確認した。[試作の完了記録](rust-prototype-cpal-validation-plan.md#7-最終判定) · [A・Bの実施記録](../development/rust-reconstruction-ab-2026-11-26.md)

段階Aの比較条件と初回画面、段階Bの第5節を受け入れた。候補09で2窓の別起動復元・最小化／復元・演奏中の終了と、6構成の保存値を照合した。Project外のSave Asは現行版とバイト一致し、外部相対参照の更新とGUIDの保持を確認した。段階CではSequence右クリックからのPart追加、Gridノート入力、保存・履歴・別起動・再演奏を照合した。Add Track(s)のSequence／Tempo／TimeSigは追加・取消し・Undo／Redo・別起動を照合した。Tempo行の挿入、120→90 BPMの保存・履歴・別起動・WAVを照合した。TimeSigの6/8・3分割の変更、縦スクロール後のGrid入力、保存・別起動・WAVを照合した。音符の矩形選択、文書間のMerge／Overwrite、Cut／Undo、左右端、複数選択移動、Snap None、ドラッグ取消しと別起動を照合した。CCレーン追加とPBend／Expressionの描画を保存・履歴・別起動・WAVまで照合した。Curve(s)／ResetのType、Enable Reset、値と長さを保存・履歴・別起動・WAVまで照合した。鍵盤試聴を停止中・Primary再生中・別起動後に照合した。Partごとの縦倍率、横縮小時の右端維持とAppメニューからの終了確認・取消しを照合した。2つのPartの同時展開、選択・保存・別起動とWAVを照合した。TransportのBeat／Barと設定済みBoundaryを、有限ループ後を含めて照合した。Play Cursorを切り替えた編集位置からの開始、追従と自然終了を照合した。自然終了後の⌘QとPlay Cursor設定の別起動復元を修正候補で再確認した。Secondaryの2枠のDefault起動、個別停止、Control付きのPrimary停止と通常停止、別起動を照合した。Direct／Bridgeの次小節切替と、有限ループ後の2件のPrimary Queue・自然終了を照合した。Wave/MIDI Export Toolbarの収録、自然終了と取消しを照合し、StageのWGUI-17-01回帰を再実行した。File → Export Audioの範囲WAVがStageの回帰出力と一致し、400秒の書き出しの進捗表示と取消し、候補30の2文書回帰を確認した。PropertiesのLoopタブでMusic Time、Clock Time、未保存のInfinite切替、ResetとUndo／Redoを照合し、別起動の自然終了と範囲WAVを確認した。SegmentタブのStartとLengthで、2文書の履歴・保存・別起動を照合した。Clocktime Lengthの先頭再生を修正し、候補35で再演奏を照合した。SegmentのBoundaryタブでAlign、Valid Start、Timing、Cut Offを保存し、別起動の既存Segment Triggerからの発音と範囲WAVを候補37で照合した。S2のStageでQuantize to SnapとExpression編集を1つのProjectで行い、SGP、別起動再演奏、範囲WAVを候補38で照合した。Secondaryの枠別Beat停止とControl付きの即時停止を照合し、候補39で別起動時の2枠を再検証した。Audition OptionsのBeat／Prepare TimeとControlling Segment、別起動と取消し、Play Markerの待機と発音を候補41で照合した。StageからLandingへの3種類のCut Offを候補41で照合し、演奏SMF、発音区間のPCM、仮想MIDIの切替を確認した。候補42でQuantizeのStrength 50、Edit VelocityのLimit Range、入力取消し、SGPの履歴、別起動の再演奏と範囲WAVを照合した。S2の共有時計で、Bar停止とBeat起動が14.750秒の拍子切替に揃い、テンポ復帰、Primary単独停止、演奏WAV／SMFと仮想MIDIを候補42で照合した。段階Cの表の受入条件を満たした。Quantize Duration、Velocity Offset、Secondary Alignや枠のドック・枠数などの追加ケースは統合時の棚卸しに残し、段階Dに着手し、候補43でSequenceとBands行からBand0を開き、Pan／Volume、PChannel 2・10の追加と取消し、No KeysとUndo、別起動の再演奏とWAVを照合した。候補44でRoomの保存値と、既存DLSの割当・取消し、別起動再演奏、範囲WAVを照合した。候補46でDLS RegionのVelocity、文書別履歴、48 kHz／44.1 kHzの条件付き鍵盤試聴と収録PCM、別起動の設定復元を照合した。次は空のCollectionからPCMとInstrumentを作成し、Bandへの割当と再演奏を比較する。[A・Bの判定と証拠](../development/rust-reconstruction-ab-2026-11-26.md#続きの操作) · [CのSequence実施記録](../development/rust-reconstruction-c-sequence-2026-11-26.md)

[段階CのTransport実施記録](../development/rust-reconstruction-c-transport-2026-11-26.md)

[段階DのBand・DLS・Wave実施記録](../development/rust-reconstruction-d-band-2026-11-26.md)

候補47で空のDLS CollectionからPCMを取り込み、InstrumentとLoopを設定してBandに割り当てた。新規GUIDと対応参照を揃えると両版のDLP、SGPが一致し、同じCore Audioコールバックで発音した。候補47の別起動でDLSの復元を確認済み。候補47の診断モードで別起動再演奏を確認し、現行版の直接WAVと比較した。画面ロック解除後は通常のGUIから別起動の再演奏を確認する。[D-04の進捗と再開手順](../development/rust-reconstruction-d-band-2026-11-26.md#d-04-空のcollectionから作成と別起動)

候補48でDLS由来のWave文書、PCMの取り込み・波形・倍率・Trim・Loopを接続した。独立したC ABI試験でWVPの保存、復元、PCMと元のDLP／SGPの保持を確認した。実機の照合を保留し、Wave Trackの配置機能を進めている。[D-05の途中記録](../development/rust-reconstruction-d-band-2026-11-26.md#d-05-wave文書のpcmループ編集の途中確認)

候補49でMusic TimeのWave Track、Part・Layer・配置を接続した。独立試験で配置・移動・履歴・再読込を確認し、同一保存値を両版が範囲WAVへ書き出せることを確認した。WaveのProperties・参照差し替え・Variationの試験と、通常画面の操作比較を継続する。[D-06の途中記録](../development/rust-reconstruction-d-band-2026-11-26.md#d-06-wave-trackの配置と参照の途中確認)

候補50でWaveの4ページのPropertiesと参照変更、Auto／手動Variationを接続した。独立試験で参照変更の拒否と再試行、保存・別起動の参照、同じ設定の現行版WAVとの一致を確認した。次は通常のGUIから同じ操作を通す。解除待ちの間、PCM clipboardとDLS Regionの編集を進める。[D-07の途中記録](../development/rust-reconstruction-d-band-2026-11-26.md#d-07-wave-properties参照差し替えとvariationの途中確認)

候補51でPCM clipboard・WaveからDLSへの移送・Region操作を追加し、S3の保存値の再作成と既存fixtureの診断再演奏・独立PCM照合を確認した。段階Dの通常GUI照合を保留している間、段階EのS4既存入力を両版で書き出し、内蔵Patternと外部StyleのWAVの一致を確認した。Style DesignerとPattern編集を進めている。[D-08と再開条件](../development/rust-reconstruction-d-band-2026-11-26.md#d-08-pcm-clipboardpool移送とs3の保存値回帰) · [段階Eの実施記録](../development/rust-reconstruction-e-style-2026-11-26.md)

候補52でStyle Designer、独立／共有Part、Variation編集、内蔵Patternを接続した。入力・保存・別セッションで復元した内容とBase／Motifの試聴をC ABIで照合した。続いてStylePlayerの同じseedの再生成とMotifの重ね再生を進める。[E-02の途中記録](../development/rust-reconstruction-e-style-2026-11-26.md#e-02-共有part内蔵patternと試聴の途中確認)

候補53でStylePlayerとMotifのSaved Boundaryを接続した。Seed 321をバイト一致で再生成し、24秒のWAVを最新の現行版に照合した。別起動のMotifは1秒で始まり、個別停止後もPrimaryが継続した。Chord・Signpost・ChordMapと参照編集を進行中。[E-03の途中記録](../development/rust-reconstruction-e-style-2026-11-26.md#e-03-styleplayerの再生成とmotifの重ね再生)

候補55でChord・Signpost・ChordMapと参照の編集を接続した。Group F＋CadenceとSeed 321で内蔵Patternと外部StyleのC→F→Gを保存・別起動で復元し、両方の範囲WAVを現行版と照合した。独立したChordMapの節点・接続編集と警告時のファイル保持も確認した。候補57以降ではStyle／Motifの所有BandとMotifの時刻・Boundaryを接続したため、保存と再演奏を追試する。通常GUI照合は画面ロック解除後に再開する。[E-04と追試条件](../development/rust-reconstruction-e-style-2026-11-26.md#e-04-chordsignpostchordmap)

候補57でGroove・Lyric・Marker・Muteの保存値と再演奏を照合した。候補58でScript Designer・Message WindowとBuffer別FileOutputを接続し、S5のSceneの時刻付き通知、保存・再読込と直接音・Send先のPCMを先行のS5証拠に照合した。段階Fの通常GUIは画面ロック解除後に最新現行版を使って追試する。解除待ちの間にSegment Trigger、Script TrackとParameter Controlの編集をつなぐ。[F-01・F-02の途中記録](../development/rust-reconstruction-f-execution-2026-11-26.md)

候補60でSegment/Motif Trigger、Script Track、候補62でParameter Controlの通常入口を接続した。独立した試験で参照、配送時刻、Parameterの曲線、履歴、別セッションの再演奏を確認し、両ケースのWAVを最新現行版に照合した。通常画面での比較を保留し、続いてContainer、ToolGraph、AudioPathのエディターとS6の障害・復旧を進める。[F-03・F-04の証拠と再開条件](../development/rust-reconstruction-f-execution-2026-11-26.md#f-03-segment-triggerとscript-track)

候補63でContainerとToolGraph、候補64でAudioPathを接続した。設計用リンクと実行用CON、ToolGraphの割当・順序と自動化対象の保持、AudioPathの効果順とSenderの値を保存・別セッションで確認した。両エディターのミックスを最新現行版と照合した。画面の解除後にDのGUI照合を再開し、候補47のDLS別起動と候補65のWaveループ保存・別起動・S3再演奏を確認した。引き続きWaveの配置、Layer、Variationと参照変更を通常画面で照合する。並行して候補65のS6障害・復旧を検証する。[F-05・F-06](../development/rust-reconstruction-f-execution-2026-11-26.md#f-05-containerとtoolgraph) · [D-09の通常画面](../development/rust-reconstruction-d-band-2026-11-26.md#d-09-画面解除後のdls別起動とs3のwave確認)

候補65でS6の欠落・不正RIFF・保存エラーと再試行を診断経路で確認した。別起動後に外部Sceneの2本のBuffer別PCMがS5と一致した。候補66ではWaveの終端探索とClone、TreeからのLayer別配置、Variation、Offsetと参照差し替えを実機GUIで照合した。最新現行版と同じ保存値の範囲WAVを確認した。波形の別起動と参照先をOpen Waveから開く追試に続き、Eの通常GUI比較を再開する。[F-07の障害と復旧](../development/rust-reconstruction-f-execution-2026-11-26.md#f-07-s6の欠落参照と保存の再試行) · [D-10の画面とWAV](../development/rust-reconstruction-d-band-2026-11-26.md#d-10-wave終端探索tree配置と差し替え)

候補68〜70で段階Eの通常画面を最新現行版と照合した。Part Gridのドラッグを修正し、LiftとBaseの共有・独立化、Motifの保存設定、内蔵Patternを確認した。Compose ChordsのSeed確定後に元のPropertiesを復元する修正を確認し、C→F→Gを別セッションで読んだ。900 ptでStylePlayerの取消し・Seed 322の再生成・Undoを比較し、別起動でSeed 321とMotifの発音・個別停止を確認した。待機時にイベントループがCPUを占有する問題を候補69で解消した。DのOpen Waveの追試を行い、FのS5・S6の通常画面と音源設定・プラグイン割当を進める。StylePlayerの補助操作は追加ケースとして引き継ぐ。[E-05・E-06の実施記録](../development/rust-reconstruction-e-style-2026-11-26.md#e-05-通常画面でのstyleと内蔵pattern)

候補70でDのOpen Waveと別起動のVariation 2を両版で照合した。Fでは候補72でS5の通常画面から通知と各96,000 framesのBuffer別PCMを確認し、候補73でVST3／AU割当の保存値から同じ範囲WAVを生成した。候補74でS6の欠落、不正RIFF、Save Project失敗と再試行、別起動の再演奏と2本の収録を確認した。現行版は共用プラグイン処理を含む `29038faa…` に更新し、SoundFont素材の共用構成に変えた後も現行バイナリのSHA-256とCTest 158件を確認した。次はMIDI/Performance Optionsの確定・取消し・別起動と、SoundFontおよびプラグインの実時間再生。Fの補助画面と追加ケースを続け、同じ候補でGの回帰と配布検証を行う。[D-11](../development/rust-reconstruction-d-band-2026-11-26.md#d-11-open-waveとvariation-2の別起動) · [S5・S6とプラグイン](../development/rust-reconstruction-f-execution-2026-11-26.md#f-08-s5の通常画面と更新した現行候補)
候補76のMIDI/Performance OptionsでGeneralUser GSとJUCE／CPALを切り替え、保存した音源設定を別起動で復元した。候補78〜81でHelpから未保存Sourceへの復帰、Output StatusのMute／Soloと名前の別起動、VST3／AUv2の保存後の発音、Wave PropertiesのClock／Music Timeの編集・保存・別起動とWAVを照合した。候補82ではSecondary 99枠の表示と1番・99番の再生、個別停止、設定の別起動を確認した。[F-11以降](../development/rust-reconstruction-f-execution-2026-11-26.md#f-11-midiperformance-optionsとgeneraluser-gs) · [D-12](../development/rust-reconstruction-d-band-2026-11-26.md#d-12-wave-propertiesの時刻入力) · [Secondaryの99枠](../development/rust-reconstruction-c-transport-2026-11-26.md#secondary-segment-toolbarの99枠とドック切替)

Gでは候補78をクリーン構成から作り、Stageの仮想Core MIDI・演奏SMF、内蔵スピーカーの音響録音を照合した。候補83をクリーン構成から展開し、S1の6構成、日本語IMEの候補・取消し・確定、通常GUIからのS2〜S6の編集・保存・別起動・再演奏、S6の障害と再試行を確認した。候補83の6本の範囲WAVは最新現行版とバイト一致した。実施証拠と署名済みバンドルをCT2000X8にも複製した。[Gの実施記録と再開条件](../development/rust-reconstruction-g-integration-2026-11-26.md)

追加ケースは候補84でWave Loopの時刻・サンプル・長さ固定を現行版と照合し、候補86で表示言語・前回Projectの再開設定、候補88〜92でSecondaryのMotif予約・個別停止・独立窓・位置と割当の再起動を確認した。次にWaveのスピンとPerformance、現行版の設定と補助操作、C・E・Fの追加ケースを照合する。追加変更を含む同じ展開候補でS1〜S6と追加ケースを再確認する。物理MIDIと外部音声機器の物理切断・復帰は機材の用意、または今回の受入範囲についての合意を待つ。展開候補の音響録音は聴取の確認を待つ。[Wave Loop](../development/rust-reconstruction-d-band-2026-11-26.md#d-13-wave-propertiesのloop時刻とサンプル) · [Settings](../development/rust-reconstruction-f-execution-2026-11-26.md#f-14-application-settingsと言語前回project) · [Secondaryの独立窓](../development/rust-reconstruction-c-transport-2026-11-26.md#独立したsecondary窓とmotifの別起動)

候補94のWave Propertiesのスピンと候補95のPerformanceのスライダー・数値欄を照合し、編集したSGPとWAVが最新現行版と一致した。候補98ではPattern TrackのNote Colorを追加し、基本色とカスタム色の取消し・確定、保存・履歴・別起動の表示、音声への影響を照合した。候補98のクリーン構成を開始した。次は展開候補の回帰とStylePlayerの補助試聴を進める。[WaveのスピンとPerformance](../development/rust-reconstruction-d-band-2026-11-26.md#d-14-wave-propertiesの時刻とサンプルのスピン) · [Pattern TrackのNote Color](../development/rust-reconstruction-e-style-2026-11-26.md#e-07-pattern-trackのnote-color)

展開した候補98でS1の6構成、AccessKit経由の日本語IME、S2〜S6の6範囲WAVを再試験した。候補101ではStylePlayerのPreview・Motifの重ね試聴、独立停止とLength 0での再試聴を通常画面で確認した。候補102〜106で最新現行版に合わせたSegment Triggerの交換・Optionコピーと、Scriptの範囲移動、重なりのCycle Routines、Group正規化、5件の時刻付き通知およびWAVを照合した。候補106のクリーン構成を開始した。[候補98の配布回帰](../development/rust-reconstruction-g-integration-2026-11-26.md#g-07-候補98のクリーン配布物と回帰) · [StylePlayerの補助試聴](../development/rust-reconstruction-e-style-2026-11-26.md#e-08-styleplayerのpreviewとmotif試聴) · [WGUI-16の追加照合](../development/rust-reconstruction-f-execution-2026-11-26.md#f-15-wgui-16のsegment-triggerとscript-trackの修飾操作)

候補106をクリーン構成から展開し、最新現行版 `29038faa…` に対してS1の24 SGP、日本語IMEとAccessKitの6構成、S2〜S6の編集・保存・別起動・再演奏、6範囲WAVとBuffer別収録を確認した。同じ展開物でStageの描画・音声12条件、仮想Core MIDIと演奏SMFを照合した。次は追加ケースの通常操作を進める。MIDI録音は現行版と候補107で2文書の対象保持と1回のUndo／Redoを確認し、別起動と仮想機器の切断・復帰を追試する。Vertical mode、設定と補助画面、残るトラックとフォーム状態は対応する実施記録に引き継ぎ、変更の影響を受ける回帰を新しい展開物で再実行する。物理接続と音響聴取の再開条件はGの記録に保持する。[候補106の展開検証](../development/rust-reconstruction-g-integration-2026-11-26.md#g-08-候補106のクリーン配布物とs1s6)

候補108〜111で仮想MIDI入力の切断・復帰、起動時に入力機器が不在でも再演奏できること、復帰後に元の文書へ録音できることを確認した。Vertical modeはSequenceの移動・保存・履歴・範囲WAV、GPUと起動失敗後のCPUでの再演奏を照合した。候補113・114でWaveのストリーミングと継続フラグ、候補114・115でPatternの複数Display・個別色・削除確認を照合した。展開した候補115のS1、日本語IME、S2〜S5の通常操作と6範囲WAVを再確認し、S6とStageの統合試験を続ける。候補116ではSegment TriggerのCopy・Merge・Overwrite・Cutと履歴、別起動とWAVを照合した。次はScript TrackのClipboardと文書間参照、Verticalの残る操作および現行版の設定・補助画面を確認する。[CのTransportとMIDI](../development/rust-reconstruction-c-transport-2026-11-26.md) · [CのVertical mode](../development/rust-reconstruction-c-sequence-2026-11-26.md) · [DのWave](../development/rust-reconstruction-d-band-2026-11-26.md) · [EのDisplay](../development/rust-reconstruction-e-style-2026-11-26.md#e-10-pattern-part-displayの削除取消しと復元) · [FのClipboard](../development/rust-reconstruction-f-execution-2026-11-26.md#f-16-segment-triggerのclipboardと履歴) · [候補115のクリーン配布物](../development/rust-reconstruction-g-integration-2026-11-26.md#g-09-候補115のクリーン構成と配布物の再試験)

F-18では、別Projectでの同名Script、未登録からの取り込み、取消し時の空参照を現行C++版 `a4788270` とRust版の通常画面で確認し、保存した時刻・配送フラグ・参照を照合した。登録済みの保存SGPは両版でバイト一致し、現行版の別起動では `from target` を1,536 tickで出した。未登録ケースも両版で別起動の再演奏を照合した。候補120の縦型ルーラーの照合を引き継ぐ。[F-18](../development/rust-reconstruction-script-paste-2026-11-27.md) · [候補120のルーラー](../development/rust-reconstruction-c-sequence-2026-11-26.md#縦型segmentのmusic-timeclock-timeルーラー)

G-11では固定ソースから構成し、CTest 158件、Rust 3件、ZIP展開と起動、S2〜S6の6範囲WAVの一致を確認した。同じ展開候補でS1の6幅・描画条件の編集、保存、別起動と、S2〜S6の通常画面からの保存・別起動・再演奏を確認した。S1のAlpha・Bravoの最終SGPは6条件すべてで最新現行版 `a4788270` に一致した。現行版で再生中の別文書編集、Undo／Redo、Properties、子窓の最小化・復元、別起動のProject復元と再演奏を照合した。Rust版の6条件で日本語入力の取消し、確定、`Brav日本語` の別起動復元を確認した。S5の初回・別起動とS6復旧後のBuffer別WAVは計6本の演奏区間が従来の現行版の照合値と一致し、時刻付き通知と欠落時の5行目の診断を通常画面で確認した。Stageの描画・音声12条件と仮想Core MIDIを照合し、JUCEとCPALの演奏SMFはWGUI-17の基準と一致した。OSの独立したIME候補ウィンドウの位置とキーボード順の追加照合、現行版の残る追加ケース、展開候補の音響録音・聴取を引き継ぐ。物理機器の再開条件はGの機材一覧を参照する。[G-11の通常画面と保存物](../development/rust-reconstruction-script-paste-2026-11-27.md#g-11-同じ展開候補でのs1s6通常操作) · [Stageの計測と機器一覧](../development/rust-reconstruction-script-paste-2026-11-27.md#g-11-stageの描画音声仮想core-midi)

2026-11-28にG-11の音響録音へ着手した。内蔵マイクはmacOSの許可待ちで収録が進まず、試験用の再生・録音を終了して音量と消音を復元した。録音を起動するアプリの許可が得られた時点で両音声経路を再試験する。独立して進められる外観照合では、S1のSegment/Motif TriggerとS5のLyricで隣接ラベルが重なる条件を採取した。現行版では次の表示項目の開始位置でラベルを切る。次に実機でクリック先を確認し、Rustの描画と入力に反映する。[録音の再開条件と外観照合](../development/rust-reconstruction-script-paste-2026-11-27.md#内蔵マイクの録音と再開条件)

G-12で隣接するTimelineラベルの描画とクリック境界を修正した。900 ptのGPUでS1 Triggerの境界・縮小・横スクロールと保存を、1280 ptのCPUでS5 Lyricの左右の選択と編集・Undo／Redoを確認した。歌詞の保存SGPは最新現行版に一致し、別起動と再演奏、編集前後の範囲WAVを照合した。クリーンZIPでCTest 158件、Rust 4件、S2〜S6の6範囲WAVの一致を確認した。次はG-12で見つかった共通テキスト入力欄のOSクリップボード差を照合し、修正の影響を受けるGUI・IME・保存回帰を再実施する。[G-12の比較と次の照合](../development/rust-reconstruction-timeline-captions-2026-11-28.md)

G-13では共通テキスト欄のCommand＋X／C／VをOSクリップボードへ接続した。最新現行版とRustでS5 Lyricの日本語選択範囲を置換し、保存値はバイト一致した。S1でSegment名のCut／Copy／Pasteと取消し、TimelineのTriggerのCopy／PasteとUndoを確認した。クリーンZIPの構成・ビルド・CTest 158件・Rust 4件・署名、S2〜S6の6範囲WAVを照合した。展開候補の通常画面でS5の貼り付け・保存・別起動・再演奏と、Script Sourceの複数行貼り付け・取消しを確認した。テキスト欄の右クリックメニュー、Script Sourceの確定と別起動、実機IMEの回帰を引き継ぐ。[G-13の実施結果](../development/rust-reconstruction-text-clipboard-2026-11-28.md)

同じG-13展開候補のStageで描画・音声12条件を確認した。両出力のSMFと先頭419件の仮想MIDIメッセージは基準と一致した。CPALで末尾に全16チャンネルの消音48件が追加され、同じ候補の再試験でも出た。G-11の再試験は419件だった。次は出力停止と破棄時の消音経路を切り分け、停止・出力切替・演奏の再試験で受信順を照合する。[G-13の計測と追加メッセージ](../development/rust-reconstruction-text-clipboard-2026-11-28.md#stageの描画音声と仮想core-midi)

G-14で共用MIDI出力の破棄時の重複消音を修正した。G-13のライブラリで失敗した仮想機器プローブを修正後に通し、保持音・ペダルの停止、停止後の再開、仮想機器の復帰を照合した。展開候補のJUCEとCPALは終端の48件を含む371件が順序・値とも一致し、演奏SMFはWGUI-17の基準に一致した。2つの音声出力の切替前後8試行で消音を確認した。共用差分を含む最新C++ Releaseを構築し、Rust展開候補との範囲WAV 6本とS5通常起動・演奏を再確認した。次に共通テキスト欄の右クリックメニューとScript Sourceの確定・別起動・実行を最新Releaseに照合する。実機IME、録音・聴取、物理接続と、同じ最終展開候補の通常操作・配布受入を引き継ぐ。[G-14の診断・修正と実施記録](../development/rust-reconstruction-midi-teardown-2026-11-28.md)

G-15ではG-14で確保した最新C++ ReleaseとRust展開候補を使い、LFのScript Sourceに複数行を貼り付け、確定、保存、別起動、追加Routineの実行を確認した。保存SPPはバイト一致し、両版で同じ日本語通知が表示された。次は共通テキスト欄の右クリックメニュー、Message WindowのAccessKit通知行と、CRLFを保存済みのScript Sourceを照合する。[G-15の保存・別起動と通知](../development/rust-reconstruction-script-source-2026-11-28.md)

G-16では元のScriptがCRLFの場合に保存時の改行を維持し、Message Windowに通知本文・選択・縦スクロール・エラー表示を接続した。最新C++ ReleaseとRustのクリーン展開候補で保存SPPのバイト一致、別起動と日本語通知を確認した。Rustで時刻付き通知の再演奏、JUCE／CPALのCore Audio出力、CTest 158件、Rust 6件、S2〜S6の範囲WAV 6本を照合した。G-17の比較に向けて、現行版のScript Sourceにある右クリックのCutとUndoを通常画面で確認した。次はRustの共通テキスト欄に右クリックメニューと入力中のUndo／Redoを接続し、実機IMEと保存の回帰を確認する。統合受入には最終展開候補のS1〜S6、実音の録音・聴取、物理接続の確認を引き継ぐ。[G-16の保存・通知・配布候補](../development/rust-reconstruction-script-messages-2026-11-28.md)

G-17で共通テキスト欄にWindowsクラシックの右クリックメニューと編集中のUndo／Redoを接続した。クリーン展開候補ではS5のPaste・Undo／Redo・保存・別起動・再演奏、S1の日本語IMEの取消し・確定・履歴・保存・別起動、G-16のScript保存と通知を確認した。CTest 158件とRust 7件が成功し、最新C++ ReleaseとS5の保存SGP、S2〜S6の範囲WAV 6本がバイト一致した。次は入力欄でマウスによる範囲選択、右クリック後のフォーカス、Lyric編集欄のAccessKitでの重複を照合する。[G-17の操作、配布物と保管](../development/rust-reconstruction-text-menu-2026-11-28.md)

G-18で共通入力欄のマウス選択とLyricのAccessKit表示を修正した。展開候補で歌詞のドラッグ、右クリック後の単一ノードとフォーカス、S5保存・別起動・再演奏、S1の浮動Propertiesでの日本語IMEと別起動を確認した。最新C++版とS5の保存SGPとS2〜S6の範囲WAV 6本がバイト一致し、CTest 158件とRust 7件が成功した。G-19に向けて、現行C++版でスクロール先のScriptを編集して保存し、CRLF 45組と通知の出力を確認した。Rustの次の作業は複数行の文字描画、縦スクロールと入力位置を揃え、同じScriptの編集・保存・別起動とRoutine実行を照合すること。[G-18の操作・配布候補とG-19の比較](../development/rust-reconstruction-text-selection-2026-11-28.md)

G-19でScript Sourceの複数行表示と縦横スクロールを接続した。クリーン展開候補のCPUで下部の単語を編集し、日本語IMEの欄内変換・取消し・確定とUndoを確認した。最新C++ Releaseと保存SPPがバイト一致し、GPUの別起動で同じRoutineの通知とS5の通常再演奏を確認した。CTest 158件、Rust 8件、S2〜S6の範囲WAV 6本の一致、保管候補の署名を確認した。次はS2の縦型SegmentでExpressionの開始点編集と履歴・保存・別起動後の回帰を照合する。[G-19の保存・通知と配布候補](../development/rust-reconstruction-script-viewport-2026-11-28.md) · [現行版の縦型CCの操作](../development/macos-vertical-segment-04-2026-11-24.md)

G-20で縦型CCの開始点・終了点・本体のドラッグ、曲線描画と共通履歴を接続した。CPUの展開候補でExpression開始点の編集と横型Undo／Redoを保存し、GPUの別起動で縦型と曲線の復元、Core Audioでの通常再演奏を確認した。保存SGPはVSEG-04の実測に基づく期待値に、範囲WAVは最新C++ Releaseの出力にバイト一致した。CTest 158件、Rust 8件、S2〜S6のWAV 6本を確認した。最新現行版の端点ドラッグの再採取は保留し、独立して進められるS3 Wave項目のVolume Range／Pitch Rangeの保存・別起動・再生照合へ進む。[G-20の実施記録](../development/rust-reconstruction-c-sequence-2026-11-26.md#g-20-縦型expression開始点の比較準備) · [音量・ピッチ範囲の入力と基準](../development/reconstruction-r4-wave-ranges-2026-11-11.md)

G-21ではWave Rangeを両版の通常画面から変更し、保存SGPのバイト一致、別起動後の値と範囲WAVの全サンプルを照合した。通常のAuto再演奏では現行C++版が選択Partのループ後に無音となり、Rust版はWaveを再発音した。次はPart選択と可視Variationの条件をそろえ、現行版と同じ試聴条件をRustのPrimaryに接続して再試験する。[G-21の保存物・再生差と再開条件](../development/rust-reconstruction-d-band-2026-11-26.md#g-21-wave項目の音量ピッチ範囲とautoのループ)

G-21の再試験で、選択Partと可視VariationをRustのPrimaryに接続した。Clock Time入力の全表示／選択あり・なしを最新C++版と照合し、表示をVariation 1に絞ったRustの別起動で周回後の発音を確認した。同じ演奏でのAuto → 手動1 → Autoの書き出し3本と、S2〜S6の範囲WAV 6本がバイト一致した。クリーン展開候補でCTest 158件、Rust 8件、署名を確認した。次はMusic Timeの同一Partに2つのVariationを配置し、有限ループ中の表示切替と履歴、手動選択からの起動を現行版と比較する。[展開候補での再試験と保管](../development/rust-reconstruction-d-band-2026-11-26.md#展開候補での再試験)

G-22でMusic Timeの演奏中に可視Variationを変更し、Undo／Redoで後続の発音へ反映する経路を接続した。クリーン展開候補で最新C++版と発音フレーム数を照合し、同じStandard Stereo設定で収録したUndo試行の演奏区間がバイト一致した。現行版の既定Standard Stereo & Reverbとの出力差を採取した。次はTransportのDefault AudioPathを通常画面から選ぶ入口、Projectごとの復元、音声出力と範囲WAVを最新現行版に照合する。最終展開候補の統合受入と物理接続・聴取は継続する。[G-22の実施記録](../development/rust-reconstruction-d-band-2026-11-26.md#g-22-music-time再生中のvariation表示と履歴)

G-23でDefault AudioPathのプリセットとProject内AudioPathを選ぶ入口、Project別の復元を接続した。同じクリーン展開候補で演奏中のReverb保持、次回のStereo、選択済みProject AudioPathの別起動、埋め込み経路の優先を最新C++版とWAVで確認した。JUCE／CPALとGPU／CPUを同じ入力で照合し、CTest 158件、Rust 8件、範囲WAV回帰6本を確認した。次はF-04で選択が保留だったPerformance AudioPathのWaves Reverb / InGainを確認する。[G-23の実施記録・配布候補](../development/rust-reconstruction-default-audiopath-2026-11-28.md)

G-24でPerformance AudioPathのWavesReverb / InGainを追加・編集・保存・別起動できるようにした。展開した同一候補で、空レーン・既定Linear・SineのSGPが現行版の3つの基準とバイト一致した。演奏は現行版と同じAudioPathの既定ゲインを使い、GPU＋JUCE、CPU＋JUCE、GPU＋CPALの4秒の収録が同じPCMになった。CTest 158件、Rust 8件、S2〜S6の範囲WAV 6本とVelocity Gainを再確認し、候補一式を長期保管した。次はTransportのDefault AudioPathの矢印に共通部品を適用し、WGUI-16-05のEcho Clock Timeと曲線操作を通常画面で照合する。[G-24の実施記録・配布候補](../development/rust-reconstruction-default-audiopath-2026-11-28.md#g-24-performance-audiopathのingain)

G-25でTransportのDefault AudioPathとParameterのプルダウン描画を共通化した。Rustテスト8件と、通常画面の展開・確定・取消し・無効、InGainの保存データと範囲WAVを再確認した。WGUI-16-05の音声比較では現行C++版とG-24展開候補のSfxAlarm 6条件が一致し、3つの発音境界を確認した。Use Clocktimeの切替とReference形式の曲線フォーム、複数選択・ドラッグは通常画面の比較を続ける。[G-25とWGUI-16-05の再開点](../development/rust-reconstruction-default-audiopath-2026-11-28.md#g-25-default-audiopathの共通描画)

G-26でEchoのUse ClocktimeとReference曲線の単独編集を接続した。現行版と展開したRust版のClocktimeオフ・Sine編集後のSGPとWAVが全バイト一致した。別起動で時計表示と保存値を読み戻し、CPU＋JUCE、GPU＋JUCE、GPU＋CPALの収録を現行版と照合した。CTest 158件、Rust 8件、S2〜S6の範囲6本とEchoの既存6条件を確認した。次はWGUI-16-05の曲線の複数選択・本体と端点ドラッグ・複製と狭いレーンでの表示を通常画面から照合する。[G-26の結果と長期保管先](../development/rust-reconstruction-echo-clock-2026-11-28.md)

G-27は展開候補の通常画面で、Echoの複数選択と本体移動、範囲外での解放取消しと右上端点の編集、Sine描画とEsc取消しを照合した。3ケースのSGPと範囲WAVが現行版と全バイト一致し、移動のUndo／Redoと別起動の演奏収録も一致した。CTest 158件、Rust 8件、S2〜S6の範囲WAV 6本とEcho既存6条件を通し、候補一式を長期保管した。Command付き複製はブリッジと履歴を照合済みで、実機ドラッグと解放前のプレビューの照合を残す。独立して進められる次の項目はWGUI-16-06のStart From Current、Flip Vertical、一定値曲線、Enable Playの旧形式再読込と曲線の再生順。[G-27の結果と配布候補](../development/rust-reconstruction-echo-clock-2026-11-28.md#g-27-離れた曲線の現行版比較基準) · [WGUI-16-06の比較資料](../development/wgui-16-06-2026-11-21.md)

G-28でEchoのStart From Current、混在の一括切替とFlip Verticalを接続した。展開した候補の通常操作で単独オン、一括反転・全オフ・全オン・履歴、一定値の無選択と旧形式Enable Playを照合した。別起動後の演奏収録は両版の範囲WAVと一致し、WGUI-16-06の範囲WAV 19件、S2〜S6の6件、CTest 158件、Rust 8件を通した。次はParameter ControlトラックのTrack Group Assignment・Flags・Objectを現行版の右クリック入口から確認し、保存グループ、対象名・PChannels、別起動と発音を照合する。浮動Curve(s)の項目別スピンと、開いたままの編集履歴は引き継ぐ。[G-28の受入と保管先](../development/rust-reconstruction-echo-clock-2026-11-28.md#g-28-echo曲線の初期値と評価順)

G-29ではRustのParameter Control Track Propertiesに3タブと単一グループ編集を接続した。グループ1→2の保存、画面を開いたままのUndo／Redo、グループ32と取消し、Enable Playだけの変更、別起動のEcho1・PChannel 11とCore Audioの再演奏を照合した。CTest 158件、Rust 8件、WGUI-16-06の19件とS2〜S6の6件の範囲WAVを確認して展開候補を保管した。次は縦型SegmentのEcho列とClocktimeの表示・保存を現行版で採取し、Rustの縦型Timelineに接続する。浮動Curve(s)の個別スピンとG-27の修飾付きドラッグは引き継ぐ。[G-29の実施記録と配布候補](../development/rust-reconstruction-echo-clock-2026-11-28.md#g-29-parameter-controlトラックのプロパティ)

G-30で縦型SegmentにEchoのFeedback・WetDryMix列とReference曲線の時刻編集を接続した。終了1,480→1,400 msの保存とUndo／Redoは対応する現行版のSGPと一致した。横型のテンポ換算表示を確認し、900 pt・CPUの別起動で縦型表示と保存値を復元した。JUCE再演奏の70,000 framesは範囲WAVと一致した。クリーン展開候補のCTest 158件、Rust 8件、範囲WAV回帰25件を確認し、候補を保管した。[G-30の実施記録・配布候補](../development/rust-reconstruction-echo-clock-2026-11-28.md#g-30-縦型echoの時刻編集と再演奏)

G-31では縦型Echoの両端・本体のドラッグと新規描画を照合し、曲線の右クリックにSnap Toを接続した。GridとNoneの操作、両版の保存と範囲WAV、900 pt・CPUの別起動とJUCE再演奏を確認した。CTest 158件、Rust 8件、範囲WAV回帰25件を確認し、展開候補を保管した。修飾キーを保持した実機ドラッグと、残響後の自然停止表示の現行比較を引き継ぐ。[G-31の実施記録・配布候補](../development/rust-reconstruction-echo-clock-2026-11-28.md#g-31-縦型echoのドラッグ比較)

G-32は現行版の浮動Curve(s)でFeedbackの終了値スピンによる即時適用と、画面を開いたままの保存値を採取した。次は同じ画面を表示中にTimelineまたはEditの履歴を実行し、表示と保存の追従を確認したうえで、Rustへ値スピンと即時適用を接続する。[G-32の比較基準](../development/rust-reconstruction-echo-clock-2026-11-28.md#g-32-浮動curvesの比較基準)
