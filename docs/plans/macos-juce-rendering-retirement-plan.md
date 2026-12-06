# macOS C++版のJUCE描画退役計画

**旧計画は2026-12-06に移管完了。** 実装済みの範囲と受入記録をここに保存する。横・縦Timelineの編集ホスト、残る共用部品とGUIリンクの撤去、既定Releaseの統合確認は後継計画で実施する。以下の「現在の残件」と受入手順は移管時点の記録。描画退役そのものの完了は後継計画で判定する。[後継の完了計画](macos-juce-rendering-retirement-completion-plan.md) · [現行コードの調査](../development/macos-juce-retirement-source-survey-2026-12-06.md)

2026-11-30策定。対象は `apps/desktop` のmacOS C++版。既存のWindowsクラシック外観・編集操作を基準に、アプリが所有するUIの描画命令、文字組版、部品、画面合成を段階的にJUCEから切り離す。最終配布候補では、それらを担うJUCEのソース、描画モジュール、実行経路を除去する。ウィンドウ・入力・アクセシビリティは、残っているJUCEの描画経路を外すために必要な範囲をAppKitへ移す。JUCEの音声・MIDI等はGUIを引き込まない依存として利用できる。C移植と音楽エンジンの全面置換は別計画とする。[ビルドの現状](../../apps/desktop/CMakeLists.txt) · [リポジトリ構成](../architecture/repository-layout.md)

## 現在の残件

画面ごとに、Reskia／AppKitへの描画移行と、JUCEによる組版・入力仲介・ウィンドウ提示・リンクの除去をそれぞれ記録する。作業を再開するときは下表の最初に着手できる行を選ぶ。6aの監査と6bの代表例は、個別画面の移行・受入と並行して進められる。受入が揃った範囲は既存の台帳と[進捗記録](#進捗と再開地点)へ記録し、この表は引き続き作業や検証が必要な範囲に更新する。[残存描画台帳](../development/macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

| 入口・状態 | 残るJUCE依存 | 次の操作 | 受入証拠 |
| --- | --- | --- | --- |
| 残るメニューのウィンドウと入力（段階4） | 主窓の見出しと最大化した子文書の3ボタンはAppKit窓へ直接配置した。一覧、macOSメニュー、各エディターとTreeの項目モデル、共用コンボの一覧と一括閉鎖をAppKitへ接続した。浮動ContainerのAlias欄からJUCEテキスト入力を外し、本文のラベルとキャッシュチェックをReskiaへ移した。旧コンボメニューの描画フックは比較構成で使う。Settingsの列メニューと狭いタブ一覧をAppKitへ移し、標準の旧メニューの直接生成・表示参照は0件で、項目モデルからJUCEのコマンド管理型を外した。Wave・Help・共用PropertiesのタブはReskia／AppKitを使い、標準の製品オブジェクトからJUCEタブ3型への直接参照は0件。製品固有の旧スタイルを比較構成へ移し、旧メニュー型の直接参照は0件。 | 共用部品と編集入力のJUCE依存を追う。親ホストを変更したときは右クリックメニュー、開閉とフォーカスを照合する。 | [主窓内メニュー](../development/macos-juce-retirement-main-appkit-menu-owner-2026-12-03.md) · [主窓への直接配置](../development/macos-juce-retirement-native-main-menu-placement-2026-12-05.md) · [項目モデル](../development/macos-juce-retirement-main-menu-model-2026-12-04.md) · [AppKit見出し](../development/macos-juce-retirement-appkit-menu-headings-2026-12-04.md) · [macOSメニューへの切替](../development/macos-juce-retirement-menu-dismissal-2026-12-04.md) · [旧コンボ一覧の描画](../development/macos-juce-retirement-retired-combo-style-2026-12-04.md) · [浮動ContainerのAlias欄](../development/macos-juce-retirement-container-alias-readout-2026-12-04.md) · [浮動Containerの本文](../development/macos-juce-retirement-container-reference-labels-2026-12-04.md) · [Settingsの列メニュー](../development/macos-juce-retirement-settings-header-menu-2026-12-04.md) · [旧スタイル参照の監査](../development/macos-juce-retirement-native-editor-palette-2026-12-05.md) |
| その他の個別画面と例外状態（段階2〜4） | Propertiesの共用・専用数値欄をAppKitへ移し、旧 `PropertyNumberEditor` と `ProducerInsetTextEditor` を比較構成へ移した。標準の製品オブジェクトからJUCEの旧入力欄を直接生成する参照は0件。共用 `LookAndFeel` と標準部品の配置・描画にJUCE依存がある。 | Propertiesの共用ラベルとページ、Project TreeとHelp目次の階層・選択、Help索引・検索とPlug-in Instrumentsの単一選択一覧を移した。複数選択とドラッグ付きの一覧、Settingsのショートカット、Script Variables、ChordMap Signpost、Band PChannel、AudioPath Routing、Styleの文書・Variation、ToolGraphの割当表を製品側に移した。ビューポート、操作ボタンと埋め込みpeerに残る参照を外す。独立ChordMapは和声鍵盤とDetails節点の入力を含めてAppKit文書枠へ直接載せた。独立Style Designerの一覧、操作部と文書枠をAppKitへ移した。独立Pattern／Motifのフォーム・ロール・操作部と文書枠をAppKitに直接載せた。専用Variation Choicesの文書枠と操作をAppKitへ移した。独立Wave文書の波形、操作部と文書枠をAppKitへ移した。独立方式の横Timelineでは親バー、ルーラーの切替と範囲入力、左端のトラック選択をAppKitへ移した。Sequence・CC・Pattern・Mute・Waveの開閉もAppKitへ接続した。Sequenceのピッチ、Mute、Waveレイヤーの縦バーもAppKitへ接続した。Sequenceと内蔵Patternのピアノロール・CCの高さ境界もAppKitへ接続した。Sequenceと内蔵Patternの楽器欄・Band actionsをAppKitへ接続した。Sequenceと内蔵Patternの鍵盤ズーム、Waveレイヤーの高さズームもAppKitへ接続した。Sequenceのパート見出しの選択とダブルクリックによる開閉もAppKitへ移した。Waveのレイヤー見出しの選択と右クリックもAppKitへ移した。内蔵PatternとWaveのVariation、Variation Choices、Compose ChordsもAppKitへ接続した。横Timeline本体を共通入力に整理し、Marker、Lyric、Tempo、TimeSig、Band、Groove、和声・参照、Script、Mute、Wave、Sequence音符とCC、Parameter曲線、内蔵Patternロール・CC・Switchのスコア入力をAppKitへ移した。Sequence鍵盤の押下・解放とEsc、Tempo・TimeSig・Bandのトラック名欄をAppKitへ接続した。時刻トラック9種とMute・Wave・Parameter・内蔵Pattern・Sequence CCの見出しを同じAppKit面に接続した。キーボードのフォーカス、スクロールバーの親ビュー、TreeからのWaveドラッグと編集本体の埋め込みpeerを続ける。 | [進捗記録](#進捗と再開地点) · [Properties共用入力](../development/macos-juce-retirement-properties-row-input-2026-12-04.md) · [Loop](../development/macos-juce-retirement-loop-number-input-2026-12-04.md) · [Echo曲線](../development/macos-juce-retirement-echo-number-input-2026-12-04.md) · [BandとLyric](../development/macos-juce-retirement-event-number-input-2026-12-04.md) · [ChordMap接続とPChannel](../development/macos-juce-retirement-connection-pchannel-input-2026-12-04.md) · [WaveとChord TrackのKey](../development/macos-juce-retirement-wave-key-number-input-2026-12-04.md) · [Note(s)とCurve(s)](../development/macos-juce-retirement-note-curve-number-input-2026-12-04.md) · [Motif](../development/macos-juce-retirement-motif-number-input-2026-12-04.md) · [DLS RegionとWaveの数値欄](../development/macos-juce-retirement-dls-wave-number-input-2026-12-04.md) · [Pattern Partと旧入力の参照](../development/macos-juce-retirement-comparison-only-text-editor-2026-12-04.md) · [独立Signpost表](../development/macos-juce-retirement-signpost-table-2026-12-04.md#2026-12-06の独立signpost表の入力) · [描画ログとリンク監査の基準](../development/macos-juce-retirement-property-row-audit-2026-12-03.md) |
| Timelineの可視更新（段階3・6c） | 横Timeline下端とWorkspaceツールバーのズーム入力をAppKitへ移し、同じボタンと素材で各々の画面反映p95を短縮した。Project Treeの行を直接配置した候補の8試行では全操作が反映し、横スクロールと縦ズームのp95が比較した先行を下回った。主窓の外枠移行後の計8試行では横・縦の全操作が反映し、48 kHzの欠落は0件だった。ズームのp95は先行より長かった。独立子文書の外枠を移行した計8試行でも全操作が反映し、音声の欠落は0件だった。独立方式の縦ズームでは提示から画面反映までのp95が伸びた。新しい親で描画同期を戻した候補の縦ズームは54.748〜57.550 msだった。共有子文書の外枠移行後の計8試行でも全操作が反映し、48 kHzの欠落は0件。横スクロールは41.721〜46.697 ms、縦ズームは47.267〜60.478 msだった。独立子文書で横Timelineを直接配置した計8試行でも全操作が反映した。続く計8試行では、横スクロールの追加描画を各24回から0回へ減らし、可視更新p95を60.078〜64.518 msから47.452〜48.616 msへ短縮した。左端のトラック選択を移した後の4試行では、周回中の横・縦スクロール24回とズーム14回がすべて反映し、48 kHzの欠落は0件だった。横ズームの画面反映p95は50.830→64.031 msで、専用面の描画p95は5.404→5.216 msだった。鍵盤・WaveのズームとSequence見出しを移した候補の4試行でも、各24回のスクロールと14回のズームはすべて反映し、48 kHzの欠落は0件だった。横ズームの可視更新p95は51.453→56.541 ms、縦スクロールは42.889→47.390 msだった。Variationと操作ボタンを含む候補の4試行でも全操作が反映し、48 kHzの欠落は0件だった。横ズームのp95は49.803→47.359 ms、縦ズームは38.622→43.937 msだった。統合候補でも試行差を追う。 | 統合候補で横・縦の操作列、描画・提示、48 kHz再生を揃えて再試験する。 | [横Timeline下端](../development/macos-juce-retirement-timeline-footer-input-2026-12-04.md) · [Workspaceツールバー](../development/macos-juce-retirement-workspace-zoom-input-2026-12-04.md) · [背景の直接配置後の再計時](../development/macos-juce-retirement-workspace-background-placement-2026-12-04.md) · [Project Tree行の直接配置後の再計時](../development/macos-juce-retirement-project-tree-rows-placement-2026-12-04.md#横縦timelineの再計時) · [主窓の外枠移行後の再計時](../development/macos-juce-retirement-main-content-host-2026-12-05.md#横縦timelineの再計時) · [独立子文書の再計時](../development/macos-juce-retirement-workspace-document-peer-2026-12-05.md#独立方式の横縦timeline) · [描画同期を戻した後の計時](../development/macos-juce-retirement-workspace-synchronous-display-2026-12-05.md) · [操作状態からの更新と再計時](../development/macos-juce-retirement-timeline-state-redraw-2026-12-05.md) · [独立方式の横Timeline直接配置](../development/macos-juce-retirement-native-independent-timeline-surface-2026-12-05.md) · [共有子文書の実測](../development/macos-juce-retirement-workspace-frame-model-2026-12-05.md#共有方式の横縦timeline) · [背面とスクロールバーの変更後の計時](../development/macos-juce-retirement-shared-timeline-scrollbar-timing-2026-12-05.md) · [トラック選択後の再計時](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#左端のトラック選択) · [ズームとSequence見出しの再計時](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#sequenceのパート見出し) · [Variationと操作ボタンの再計時](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#variation-choicesとcompose-chords) |
| 浮動Properties（段階4・6b） | 共用の浮動Propertiesから `DocumentWindow` と外枠の `Component` 継承、Wave項目・Trackの専用窓から `DialogWindow` を外した。Wave項目・Track・空表示を直接AppKit窓へ載せた。浮動Container参照、TreeのファイルProperties、Project Properties、共用の空表示、Script Routine、Segment Trigger、Lyric、Marker、Signpost Group、Groove Level、ChordMapのConnectionとChordmap Properties、埋め込みAudioPath、ScriptのScript／Info、外部Style参照、VelocityとEchoのParameter Curve、Segmentの先頭タブとLoop、二つの配置のBoundary、共用Track欄、Segment・Container・ToolGraphのInfo、Script／Segment Trigger／Signpost／MarkerのTrack、Parameter Control・Sequence・Styleの単一Track Group、Parameter ControlのObject、共用FlagsとEnable Play欄、Chord・Chordmapの32グループ、Sequence Part、StyleのSeed Variations、Chord TrackのKeyと鍵盤、Tempo、Time Signature、Var Switch Point、Patternの音符・カーブのVariations、SequenceとPatternのNote(s)、Curve Reset、PatternとSequenceのCurve(s)本文、Type一覧とController欄、TimelineとChordMapのChord InversionとChord/Scale、Bandイベント、BandのPChannelとDetails、独立WaveとDLSプール内WaveのInfo・Compression/Streaming・Sample、DLSのRegionとSample/Playback、Motifの全3タブ、内蔵Pattern Trackの全4タブ、ContainerとToolGraphの名前、埋め込みContainerのInfo、Mute、Chordmap参照、DLSとStyleの文書案内から埋め込みpeerを外した。共用窓の埋め込みpeerを生成する経路も外した。対応する本文がないときはAppKitの空表示を使う。 | 統合候補で空・不正データ、複数窓、ウィンドウの状態変化を照合する。残る入力用のコンポーネント依存は主窓と作業領域の行で追う。残るフォームではタブ・境界・参照先、即時確定、Undo、Tab・Escとフォーカス復帰を試験する。 | [共用の浮動Properties](../development/macos-juce-retirement-floating-properties-host-2026-12-04.md) · [Wave項目とTrackの外枠](../development/macos-juce-retirement-wave-properties-host-2026-12-04.md) · [Wave Trackの本文](../development/macos-juce-retirement-native-wave-track-pane-2026-12-05.md) · [Wave項目と窓](../development/macos-juce-retirement-native-wave-item-2026-12-05.md) · [Signpost Group](../development/macos-juce-retirement-native-signpost-group-2026-12-05.md) · [Signpost・Marker Track](../development/macos-juce-retirement-native-event-tracks-2026-12-05.md) · [Groove Level](../development/macos-juce-retirement-native-groove-pane-2026-12-05.md) · [ChordMap接続](../development/macos-juce-retirement-native-chord-connection-2026-12-05.md) · [Chordmap Properties](../development/macos-juce-retirement-native-chord-map-pane-2026-12-05.md) · [埋め込みAudioPath](../development/macos-juce-retirement-native-embedded-audiopath-2026-12-05.md) · [ScriptとInfo](../development/macos-juce-retirement-native-script-properties-2026-12-05.md) · [外部Style参照](../development/macos-juce-retirement-native-style-reference-2026-12-05.md) · [VelocityのParameter Curve](../development/macos-juce-retirement-native-parameter-curve-2026-12-05.md) · [EchoのParameter Curve](../development/macos-juce-retirement-native-echo-curve-2026-12-05.md) · [共用窓の本文接続](../development/macos-juce-retirement-properties-window-content-2026-12-05.md) · [Segment Loop](../development/macos-juce-retirement-native-segment-loop-2026-12-05.md) · [一般配置のBoundaryとTrack](../development/macos-juce-retirement-native-segment-property-rows-2026-12-05.md) · [単一Track Group Assignment](../development/macos-juce-retirement-native-single-track-group-2026-12-05.md) · [Parameter ControlのObject](../development/macos-juce-retirement-native-parameter-object-2026-12-05.md) · [共用FlagsとEnable Play](../development/macos-juce-retirement-native-track-flags-2026-12-05.md) · [ChordとChordmapの32グループ](../development/macos-juce-retirement-native-chord-track-groups-2026-12-05.md) · [Sequence Part](../development/macos-juce-retirement-native-sequence-part-pane-2026-12-05.md) · [Seed Variations](../development/macos-juce-retirement-native-style-seed-pane-2026-12-05.md) · [Segmentの先頭タブ](../development/macos-juce-retirement-native-segment-overview-body-2026-12-05.md) · [Segment Boundary](../development/macos-juce-retirement-native-segment-boundary-2026-12-05.md) · [Segment・Container・ToolGraphのInfo](../development/macos-juce-retirement-native-document-info-2026-12-05.md) · [Container参照の本文](../development/macos-juce-retirement-native-container-reference-pane-2026-12-05.md) · [共用・Wave項目の空表示](../development/macos-juce-retirement-native-empty-properties-2026-12-05.md) · [TreeのファイルProperties](../development/macos-juce-retirement-native-file-properties-2026-12-05.md) · [Project Properties](../development/macos-juce-retirement-native-project-properties-2026-12-05.md) · [Script Routineの独立窓](../development/macos-juce-retirement-script-routine-appkit-window-2026-12-04.md) · [Segment Triggerの独立窓](../development/macos-juce-retirement-segment-trigger-appkit-window-2026-12-04.md) · [Chord TrackのKey本文](../development/macos-juce-retirement-native-chord-track-key-2026-12-05.md) · [Tempo・Time Signature・Var Switch Pointの受入](../development/macos-juce-retirement-native-timing-and-switch-2026-12-05.md) · [Patternの音符・カーブのVariations](../development/macos-juce-retirement-native-pattern-variations-2026-12-05.md) · [Note(s)とCurve ResetのAppKit本文](../development/macos-juce-retirement-native-note-and-curve-reset-2026-12-05.md) · [PatternのCurve(s)とType一覧](../development/macos-juce-retirement-native-pattern-curve-2026-12-05.md) · [SequenceのCurve(s)とController欄](../development/macos-juce-retirement-native-sequence-curve-2026-12-05.md) · [Chord Inversionと試聴](../development/macos-juce-retirement-native-chord-inversion-2026-12-05.md) · [Chord/Scaleの鍵盤と入力欄](../development/macos-juce-retirement-native-chord-scale-2026-12-05.md) · [Bandイベント本文](../development/macos-juce-retirement-native-band-event-pane-2026-12-05.md) · [BandのPChannel・DetailsとWave Info](../development/macos-juce-retirement-native-band-wave-panes-2026-12-05.md) · [WaveのCompression/Streaming](../development/macos-juce-retirement-native-wave-streaming-pane-2026-12-05.md) · [Wave Sample](../development/macos-juce-retirement-native-wave-sample-pane-2026-12-05.md) · [DLS Sample/Playback](../development/macos-juce-retirement-native-dls-playback-pane-2026-12-05.md) · [DLS Region](../development/macos-juce-retirement-native-dls-region-pane-2026-12-05.md) · [MotifとLoop](../development/macos-juce-retirement-native-motif-pane-2026-12-05.md) · [内蔵Pattern](../development/macos-juce-retirement-native-pattern-track-pattern-2026-12-05.md) · [内蔵PatternのGroupとFlags](../development/macos-juce-retirement-native-pattern-track-group-flags-2026-12-05.md) |
| GUIリンクを変更する候補の監査（6a・並行） | クリーンな標準Releaseと `7cc5dc60…` の再監査で `juce_graphics` が18、`juce_gui_basics` が5。候補 `fd37e0fb…` では描画専用140オブジェクトのJUCEヘッダー参照が0件で、リンクマップから抽出したアプリ側73オブジェクトの描画・文字・画像への直接参照も0件。標準の製品オブジェクトで `TreeView`、`TreeViewItem`、`ComboBox`、`Slider`、`ListBox`、`TableListBox`、`Label`、`TextButton`、`ToggleButton` とタブ3型の直接生成参照は0件。Viewport・ScrollBarの直接生成、JUCE GraphicsメソッドとAlertWindow操作の直接参照は0翻訳単位。 | GUIのリンク元を変えた候補でコンパイル依存・リンク入力・未stripシンボルを再採取し、増減を展開候補に対応づける。 | [段階6aのクリーン構成とリンク監査](../development/macos-juce-retirement-stage6a-clean-audit-2026-12-03.md) · [主窓メニュー移行後の再監査](../development/macos-juce-retirement-main-appkit-menu-owner-2026-12-03.md) · [旧ボタンの生成参照監査](../development/macos-juce-retirement-legacy-button-inputs-2026-12-04.md) · [主窓の外枠移行後の再監査](../development/macos-juce-retirement-main-content-host-2026-12-05.md) · [Groove Level移行後の再監査](../development/macos-juce-retirement-native-groove-pane-2026-12-05.md) · [ChordMap接続移行後の再監査](../development/macos-juce-retirement-native-chord-connection-2026-12-05.md) · [Chordmap Properties移行後の再監査](../development/macos-juce-retirement-native-chord-map-pane-2026-12-05.md) · [独立子文書移行後の再監査](../development/macos-juce-retirement-workspace-document-peer-2026-12-05.md) · [埋め込みAudioPath移行後の再監査](../development/macos-juce-retirement-native-embedded-audiopath-2026-12-05.md) · [Script移行後の再監査](../development/macos-juce-retirement-native-script-properties-2026-12-05.md) · [外部Style参照移行後の再監査](../development/macos-juce-retirement-native-style-reference-2026-12-05.md) · [VelocityのParameter Curve移行後の再監査](../development/macos-juce-retirement-native-parameter-curve-2026-12-05.md) · [Echo移行後の再監査](../development/macos-juce-retirement-native-echo-curve-2026-12-05.md) · [共用窓変更後の再監査](../development/macos-juce-retirement-properties-window-content-2026-12-05.md) · [Segment Loop移行後の再監査](../development/macos-juce-retirement-native-segment-loop-2026-12-05.md) · [アプリ側の描画・組版参照の監査](../development/macos-juce-retirement-native-caption-font-metadata-2026-12-05.md) |
| 作業領域の提示と入力（6b） | 浮動子文書の枠とタイトル入力、最小化欄の本体・ボタン・横スクロール、背景と子文書の背面・影をAppKit主窓へ直接配置した。主窓の外枠をJUCEのコンポーネント階層から外した。独立子文書の外枠をAppKitに置き、編集本体を直接載せた。共有方式では標準の子窓のタイトル・境界・ボタンをAppKit主窓へ直接置き、矩形と重ね順を文書管理で保持する。独立子文書の横・縦TimelineのReskia面を外枠へ直接置いた。最小化帯、独立方式のクリップ矩形と外枠入力の所属窓は主窓のAppKit配置を使う。作業領域の寸法・選択・重ね順を管理するクラスからJUCEコンポーネント継承を外した。共有方式では作業領域に編集入力用のpeerを置く。独立方式では各子文書に編集用peerが残る。TreeのドロップはAppKitで窓と文書を選び、文書内の編集入力へ渡す。編集コンポーネントの配置・クリップと入力にJUCE依存がある。 | 両方式の編集本体・合成と入力から残るホスト依存を外す。共用経路を変えた候補で横・縦Timeline、浮動Properties、再生中の操作を再試験する。 | [作業領域の文書管理](../development/macos-juce-retirement-workspace-document-management-2026-12-04.md) · [AppKit面と計時](../development/macos-juce-retirement-workspace-appkit-surface-2026-12-04.md) · [浮動子文書のボタン](../development/macos-juce-retirement-child-controls-2026-12-04.md) · [最小化欄の復元と閉鎖](../development/macos-juce-retirement-minimised-controls-2026-12-04.md) · [最小化欄の直接配置](../development/macos-juce-retirement-native-minimised-strip-2026-12-05.md) · [Workspace背景と背面の直接配置](../development/macos-juce-retirement-workspace-background-placement-2026-12-04.md) · [主窓の外枠](../development/macos-juce-retirement-main-content-host-2026-12-05.md) · [独立子文書の外枠と実測](../development/macos-juce-retirement-workspace-document-peer-2026-12-05.md) · [共有子文書の外枠と実測](../development/macos-juce-retirement-workspace-frame-model-2026-12-05.md) · [主窓のAppKit配置](../development/macos-juce-retirement-native-window-layout-anchor-2026-12-05.md) · [共有子文書の外枠](../development/macos-juce-retirement-native-shared-document-chrome-2026-12-05.md) · [AppKitの背面と主窓状態](../development/macos-juce-retirement-native-workspace-underlay-2026-12-05.md) · [作業領域と編集入力](../development/macos-juce-retirement-native-workspace-controller-2026-12-05.md) · [Treeのドロップ判定](../development/macos-juce-retirement-native-tree-drop-routing-2026-12-05.md) |
| 浮動ツールバーの提示と入力（6b） | 全11ツールバーの本文・操作部と浮動の枠・入力をAppKitへ移し、浮動窓の埋め込みpeerを外した。主窓のAppKit配置に全11本のドック枠・操作を載せ、先行と同じAX位置、日英の再ドック、Esc、別起動、初回描画失敗からの復旧を照合した。 | 統合候補で複数ツールバーの配置と操作を再試験する。Output Statusの物理Option＋Spaceを引き継ぐ。 | [Synth Status](../development/macos-juce-retirement-native-synth-palette-2026-12-04.md) · [DLS Conditions](../development/macos-juce-retirement-native-dls-toolbar-2026-12-04.md) · [Transport Options](../development/macos-juce-retirement-native-transport-options-2026-12-04.md) · [Output Status](../development/macos-juce-retirement-native-output-status-2026-12-04.md) · [Bookmarks](../development/macos-juce-retirement-native-bookmarks-toolbar-2026-12-04.md) · [Workspaceツールバー](../development/macos-juce-retirement-native-workspace-toolbar-2026-12-04.md) · [標準ツールバー](../development/macos-juce-retirement-native-standard-toolbar-2026-12-05.md) · [Wave/MIDI Exportツールバー](../development/macos-juce-retirement-native-export-toolbar-2026-12-05.md) · [Transport Controls](../development/macos-juce-retirement-native-transport-toolbar-2026-12-05.md) · [Sequence Toolbar](../development/macos-juce-retirement-native-sequence-toolbar-2026-12-05.md) · [Secondary Segment Toolbar](../development/macos-juce-retirement-native-secondary-toolbar-2026-12-05.md) · [主窓のドック枠と取っ手](../development/macos-juce-retirement-native-toolbar-docks-2026-12-05.md) · [主窓のAppKit配置](../development/macos-juce-retirement-native-window-layout-anchor-2026-12-05.md) |
| 主窓の提示と入力（6b） | 標準の主窓から `TopLevelWindow` を外し、最大化した子文書の右上3ボタンをAppKitへ移した。共用の窓生成・背景・診断画像と警告の予備経路をAppKitへ集約した。ステータス欄の面とAX、Project Treeの行と枠・幅調整・取っ手をAppKitへ直接配置した。主窓状態・全画面・診断とシートの親もAppKit主窓を使う。主窓のpeerとMainのJUCEコンポーネント継承、標準版の旧コマンド管理とキーマップを外し、寸法・タイトル・フォーカスと既定ショートカットをAppKitへ接続した。主窓と浮動PropertiesはAppKit窓を直接所有する。共有方式のpeerは編集入力に限定した。 | 編集コマンドに渡すキー型と残る編集peer、クリップ・合成を追う。親を変更した補助窓とモーダル、画面反映を統合候補で再試験する。 | [主窓の外枠と計時](../development/macos-juce-retirement-main-window-host-2026-12-04.md) · [最大化した子文書のボタン](../development/macos-juce-retirement-main-child-controls-2026-12-04.md) · [共用窓と警告のキー操作](../development/macos-juce-retirement-native-window-key-actions-2026-12-04.md) · [主窓ステータス欄](../development/macos-juce-retirement-native-main-status-2026-12-05.md) · [ドックされたProject Tree](../development/macos-juce-retirement-native-docked-project-tree-placement-2026-12-05.md) · [AppKitの背面と主窓状態](../development/macos-juce-retirement-native-workspace-underlay-2026-12-05.md)  · [主窓のpeer除去](../development/macos-juce-retirement-native-window-editor-host-2026-12-05.md)  · [Mainのコンポーネント継承撤去](../development/macos-juce-retirement-native-main-controller-2026-12-05.md) · [主窓とPropertiesの所有](../development/macos-juce-retirement-native-window-lifecycle-2026-12-05.md) · [コマンドとショートカット](../development/macos-juce-retirement-native-application-commands-2026-12-05.md) |
| 共用入力ダイアログから始めるpeerの撤去（6b・並行） | `NativeEntryDialog` の全入口、StylePlayer、Script Message Window、Muteの割当、Output Statusの改名、PChannel一覧、新規ファイル、Add New Tracks、Add Parameter、Sequence Controller、Choose DLS Instrument、DLS／SignpostとFileOutputの警告、プロジェクトの保存確認、Add Wave Part(s)、Alternate Tempo、MIDI収録開始設定、Project Treeの行ドラッグ、Pattern Partの親窓と2つの選択子窓、Settings、Add/Remove Container Filesと音符配色の本文と入力をAppKitへ移した。残りの専用ダイアログ、浮動窓・子文書・主窓の提示と入力でJUCE peerを使う。 | 浮動Project Treeの本文とキーボード、ドック取っ手と幅調整をAppKitへ移した。残る専用ダイアログ、浮動窓と主窓の入力・画面合成を追う。 | [PChannel・新規ファイルと共用モーダル](../development/macos-juce-retirement-pchannel-new-file-appkit-windows-2026-12-03.md) · [Script Message Window](../development/macos-juce-retirement-script-message-appkit-window-2026-12-03.md) · [Output Statusの改名](../development/macos-juce-retirement-output-rename-2026-12-03.md#改名窓のjuce-peerを撤去) · [Tree行ドラッグ](../development/macos-juce-retirement-project-tree-appkit-row-window-2026-12-04.md) · [浮動Treeとキーボード](../development/macos-juce-retirement-tree-peerless-window-2026-12-04.md) · [Treeのドックと幅調整](../development/macos-juce-retirement-tree-native-dock-controls-2026-12-04.md) · [Sequence Controller](../development/macos-juce-retirement-sequence-controller-appkit-window-2026-12-04.md) · [DLS楽器選択](../development/macos-juce-retirement-dls-instrument-appkit-window-2026-12-04.md) · [DLS／Signpostの警告](../development/macos-juce-retirement-application-warning-appkit-window-2026-12-04.md) · [Alternate Tempo・MIDI収録開始設定](../development/macos-juce-retirement-transport-appkit-forms-2026-12-04.md) · [FileOutputの警告](../development/macos-juce-retirement-file-output-appkit-window-2026-12-04.md) · [プロジェクトの保存確認](../development/macos-juce-retirement-save-confirmation-appkit-window-2026-12-04.md) · [Wave Partの追加窓](../development/macos-juce-retirement-wave-part-appkit-window-2026-12-04.md) · [トラックの追加窓](../development/macos-juce-retirement-segment-tracks-appkit-window-2026-12-04.md) · [Add Parameterの独立窓](../development/macos-juce-retirement-add-parameter-appkit-window-2026-12-04.md) · [Pattern Partの親窓と選択子窓](../development/macos-juce-retirement-pattern-part-display-window-2026-12-04.md) · [音符配色](../development/macos-juce-retirement-native-note-colour-2026-12-05.md) |
| 旧構成の削除と配布候補の統合受入（6c） | アプリと同梱物のGUIリンク、比較ビルド、旧経路の切替。 | 6bと関連する画面・プラグインの受入後、既定Releaseのクリーン構成でGUIリンクを外し、同じ署名済み展開候補で統合検証する。 | [検証と完了判定](#検証と完了判定) |
| 統合受入の機器条件（6c） | MacBook Proの蓋が閉じ、アクティブな画面はEV2785の1台。内蔵マイクの8秒収録は無信号だった。 | 蓋を開くか必要な周辺機器を接続し、倍率の異なる物理画面間の移動と、同じ展開候補の音響録音・聴取を行う。 | [機器の確認と試験手順](../development/macos-juce-retirement-integration-hardware-2026-12-04.md) |

## 引き継ぐ基準

Reskia移行はJUCE描画の退役に着手できる段階まで進んだと記録する。起点はソース `680d341a` と、先行試験で使った展開済みarm64候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。同候補の134回の通常実行では描画名209種類を観測し、採取したログに暗黙のJUCE描画・合成は0件だった。Sequence、共通部品、編集画面、AppKit窓、Helpの既存証拠を比較基準にする。全画面・状態の網羅、横・縦Timelineの更新時間差、倍率の異なる物理画面間の移動は未確認範囲として新計画の該当段階へ引き継ぐ。先行候補の既定設定と当時の配布判断は履歴に残す。[従来の移行計画](macos-reskia-remaining-rendering-plan.md) · [残存描画台帳](../development/macos-reskia-remaining-rendering-inventory-2026-11-29.md) · [同候補の検証](../development/macos-reskia-workspace-release-2026-11-30.md#再実行と台帳への対応) · [配布判断](../decisions/0007-desktop-reskia-appkit-release-readiness.md)

## 起点コードの調査

`680d341a` ではReskia対応ビルドを `PRODUCER_DESKTOP_RESKIA` で選び、実行時の設定で描画と画面提示の経路を切り替える。明示的なJUCE描画・部品参照を検索すると `apps/desktop/src` の80ファイルが該当した。ファイル数は調査の規模を示す。退役の単位は画面・部品と表示状態から下表の依存までたどれる経路とする。[構成と切替](../../apps/desktop/CMakeLists.txt#L29) · [起点の描画先の切替](https://github.com/dolphilia/directmusic-producer-clone/blob/680d341adfbe4d763fb9df2fc9a05dced60771ee/apps/desktop/src/appearance/ReskiaRaster.cpp#L622)

| 残る依存 | 調査結果と退役時の対応 |
| --- | --- |
| 描画命令と図形 | `ReskiaRaster.cpp` の `RasterContext` は `juce::LowLevelGraphicsContext`、呼び出し側は `juce::Graphics`。色、矩形、パス、塗り、クリップ、画像はJUCEの値と処理を経てReskia C APIへ渡る。座標計算を描画から分け、移行する面の境界で製品の論理座標と描画状態を渡して直接Reskiaを呼ぶ。[起点のラスタ変換](https://github.com/dolphilia/directmusic-producer-clone/blob/680d341adfbe4d763fb9df2fc9a05dced60771ee/apps/desktop/src/appearance/ReskiaRaster.cpp#L126) · [横Timelineの呼び出し](../../apps/desktop/src/editors/Timeline.cpp#L8227) |
| 文字と入力表示 | 起点のラスタはJUCEから受け取ったグリフ配置と輪郭を使う。Helpは `juce::TextLayout`、共通入力欄は `TextEditor` の描画ツリーを再利用する。文字幅・折返し・ヒット判定・選択・キャレット・IME下線を、新しい組版の結果から一貫して求める。[起点のグリフ描画](https://github.com/dolphilia/directmusic-producer-clone/blob/680d341adfbe4d763fb9df2fc9a05dced60771ee/apps/desktop/src/appearance/ReskiaRaster.cpp#L356) · [Help組版](../../apps/desktop/src/appearance/HelpWindow.cpp#L267) · [入力欄](../../apps/desktop/src/appearance/ProducerLook.cpp#L428) |
| 表示とウィンドウ | `AppKitWindow` は `NSWindow` を作り、その中にJUCEの peer を埋め込む。`Software Renderer` の選択と `juce::Image` のバッキングでReskiaを動かす箇所も残る。画面を所有する `NSView` がピクセル、クリップ、重なり順、再描画を直接管理する形へ移す。[peerと描画先の選択](../../apps/desktop/src/appearance/AppKitWindow_mac.mm#L72) · [メイン窓への埋め込み](../../apps/desktop/src/appearance/AppKitWindow_mac.mm#L157) |
| 共通部品・短命な面 | `ProducerLook`、標準JUCE部品、`paintEntireComponent` を使うダイアログ、リスト、アラート、メニュー、ドラッグ像が残る。既存の部品状態とコマンドを取り出し、描画を所有するビューごとに移す。ポップアップ、ツールチップ、非活性子窓、ドラッグ終了の像も画面に出して確認する。[ポップアップとアラート](../../apps/desktop/src/appearance/ProducerLook.cpp#L27) · [ドラッグ像](../../apps/desktop/src/appearance/ReskiaDragImage.cpp#L188) |
| 描画の再利用と出力 | Timeline位置線の下地、`--snapshot` のPNG、SVGアイコン、カーソルの準備にも依存がある。画面と同じ描画処理を独立したReskiaサーフェスでも実行し、OSへの画像・印刷の引き渡しを確認する。位置線は下地の合成済み領域を利用し、全コンポーネントの再描画を避ける。[位置線](../../apps/desktop/src/editors/Timeline.cpp#L4159) · [診断用PNG](../../apps/desktop/src/Main.cpp#L3243) · [SVGとカーソル](../../apps/desktop/src/appearance/IconAssets.cpp#L75) · [Help印刷](../../apps/desktop/src/appearance/HelpPrint_mac.mm) |
| プラグインの窓とリンク | `juce_audio_processors` は `juce_gui_extra` を依存に持つ。アプリ側の `GenericAudioProcessorEditor` とプラグイン提供ビューの埋め込みもJUCE経由。ホストの汎用パラメーター画面をReskiaへ移し、AUとVST3の専用ビューをAppKitへ渡せる経路を検証する。JUCEのheadlessモジュールは処理側の候補とし、実行時の描画依存とプラグイン互換を個別に確認する。[CMake](../../apps/desktop/CMakeLists.txt#L23) · [JUCEのGUI依存](../../third_party/JUCE/modules/juce_audio_processors/juce_audio_processors.h#L54) · [headless側の依存](../../third_party/JUCE/modules/juce_audio_processors_headless/juce_audio_processors_headless.h#L54) · [専用／汎用エディター](../../apps/desktop/src/appearance/PluginInstruments.cpp#L371) |

## 採用する構成

- **ラスタ化は固定版ReskiaのC API。** `b7e15639ead362c657bc63224b20539c536ae0b5` の公開ヘッダーと同じ版のライブラリを使う。既存のCPU描画を起点に、製品が所有するバッファを `SkSurfaces_WrapPixels` 等でサーフェスに渡す。行ストライド、sRGB、プリマルチプライドアルファ、倍率、画像を提示し終えるまでのバッファ寿命を扱う。図形・クリップ・SVGのAPIは実際に移す画面が必要とする範囲で追加する。GPUはCPUで負荷が残った面の計測で評価する。[固定版ReskiaのC API](https://github.com/dolphilia/reskia/blob/b7e15639ead362c657bc63224b20539c536ae0b5/skia/capi/sk_surfaces.h) · [SkiaのCPUサーフェス](https://skia.org/docs/user/api/skcanvas_creation/#raster)
- **画面提示と入力はAppKit。** `NSView` と `NSWindow` が無効化、リサイズ、前後関係、イベント、フォーカスを扱う。初回は `drawRect:` のdirty rect内にReskiaの `CGImage` を提示し、画像転送や部分更新が支配的な場合は `updateLayer` と `CALayer.contents` を実測比較する。描画とヒット判定は同じ論理ptの矩形を共有する。OSのファイル選択・印刷ダイアログ・IME候補と、外部プラグインの描画は所有元の表示を使い、アプリ側の開閉と復帰を確認する。[NSViewの描画](https://developer.apple.com/documentation/appkit/nsview) · [レイヤーの更新](https://developer.apple.com/documentation/appkit/nsview/wantsupdatelayer)
- **クラシック部品は製品の描画と状態を使う。** 配色、罫線、余白、押下・無効・選択・フォーカスを既存の比較画面から再現する。部品のアクセシビリティはAppKitのロール対応APIで値・操作・通知を提供する。文字は固定版ReskiaのSkParagraphを第一候補とし、C版のフォントと文字位置の取得を参考にする。既存の文字幅、ベースライン、折返し、キャレット位置の再現性を早期に比較し、必要な面ではCore Textの行・グリフ情報を比較候補にする。カスタム入力欄では `NSTextInputClient` でmarked text、変換範囲と候補窓の画面位置をつなぐ。[C版の組版](../../apps/c-prototype/raster.c#L77) · [Core Text](https://developer.apple.com/documentation/coretext/) · [NSTextInputClient](https://developer.apple.com/documentation/appkit/nstextinputclient) · [AppKitのカスタム部品とアクセシビリティ](https://developer.apple.com/documentation/appkit/custom-controls)

C版の `CGImage` 提示とReskiaの文字組版、Rust版の描画・レイアウト・アクセシビリティの境界を参考にする。C版でのバッファコピーは寿命の比較例として使い、毎フレームの全域コピーを採用するかは実測で判断する。C++版は既存のレイアウトと編集座標を引き継ぐ。[C版の画面提示](../../apps/c-prototype/macos_window.m#L13) · [Rust版の描画](../../apps/rust-prototype/src/drawing.rs) · [Rust版の依存](../../apps/rust-prototype/Cargo.toml#L7)

## 実施順と受入条件

| 段階 | 実施と退役の区切り |
| --- | --- |
| 0. 比較基準と依存の台帳 | 署名・ハッシュが確認できる先行候補と再現素材を固定する。既存台帳に、描画命令・図形型、文字組版、UI生成元、サーフェスの所有元、最終提示、リンク元、状態別の証拠を追加する。画面に出る経路は描画ログと通常操作で照合し、未実行の経路もインクルード・ターゲットの依存から追う。 |
| 1. 横Sequenceの一画面を独立させる | `EditPosition.sgp` のピアノロールと鍵盤を、既存メイン窓内の専用 `NSView` に提示する。画面用の論理矩形、ルーラー・グリッドと音符・選択・位置線・文字を直接Reskiaへ渡し、実際の入力から既存の編集コマンドを呼ぶ。範囲を切るためのJUCEとの変換はホスト側に閉じ込める。下記の試作受入でこの描画面のJUCE経路を削除する。 |
| 2. 共通部品と文字入力 | Segment Propertiesの「セグメント」タブから、グループ枠、開始時刻欄、上下スピン、チェック、共通ラベルを移す。アクセシビリティ、Tab、Esc、Return、Undo／Redo、保存と復元を照合する。続いて一覧・表見出し・ポップアップ・進捗・警告を展開し、実機で使われる部品から `LookAndFeel` と標準JUCE描画を削除する。Tree改名、Help索引・検索、Script Sourceへ単行／複数行入力を展開する。日英のIME、選択範囲、折返し、コピー・貼り付けを確認する。 |
| 3. Timeline全体と文書 | 横Timelineの残りのトラックとCC、縦Timeline、Pattern／Motifを移す。位置線、スクロール、部分無効化と重ね順を照合する。Band、DLS、Wave、ChordMap、Style、AudioPath、Container、ToolGraph、Scriptの固有描画を、既存の素材・保存手順で受け入れる。描画と入力の幾何を揃え、旧部品は各文書の通常の入口から削除する。 |
| 4. アプリの外枠と短命なビュー | Project Tree、作業領域、子文書、浮動Properties、ツールバー、ステータス、補助窓、Help、日本語を含むメニューとサブメニュー、ドラッグ像、ツールチップ、警告をAppKitと製品の部品に移す。親子窓、ドック、キーボード、最小化・復元、ウィンドウの前後関係と保存確認を照合する。診断PNGとアイコン・カーソル生成を移し、起動とコマンドの受け口をAppKitに接続する。 |
| 5. プラグインとビルド依存 | 段階1と並行して、GUIを含まない音声ホストと専用UIの接続可否を合成VST3とAUで調べる。汎用画面はパラメーター状態を受け取って製品の部品で描く。専用画面はVST3の `IPlugView` を `NSView` に接続する方法、AUのネイティブビュー取得を検証する。headless側で同じインスタンスのUIを取り出せない場合は、その形式のホスト境界をSDK／OS APIに移す。パラメーター、バイパス、保存・再読込、再生、オフラインWAVが従来どおりであることを確認して、GUIを含むプラグインホストへの依存を削除する。[VST3のIPlugView](https://steinbergmedia.github.io/vst3_doc/base/classSteinberg_1_1IPlugView.html) · [AUのネイティブビュー](https://developer.apple.com/documentation/audiotoolbox/migrating-your-audio-unit-host-to-the-auv3-api) |
| 6. 最終退役と配布 | 6aで構成と監査を固定し、6bで代表画面からJUCE peerと共用の画面提示を外す。両方とも個別画面の作業と並行して進める。6cで残るGUIリンクと比較構成を削除し、既定macOS Releaseの署名済みarm64候補で統合受入を行う。 |

### 再開後の作業順

段階番号は上表の受入条件を指す。[現在の残件](#現在の残件)で次の入口と証拠を確認し、下表の依存順と受入条件で作業範囲を決める。段階0の台帳は各回で更新し、段階1の横Sequenceは親ビューや共用経路を変更した回に再試験する。受入済みの面は候補と変更された共用依存を確認し、[共用部品の再試験](#共用部品の再試験)から影響する状態を選ぶ。[直前までの受入記録](#直前までの受入と引継ぎ) · [残存描画台帳](../development/macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

| 順番 | 旧経路を外す範囲と最初の操作 | 受入時に確認すること |
| --- | --- | --- |
| 1a. Transportのコンボ（段階2） | Primary SegmentとDefault AudioPathの欄・一覧は移行済み。共用経路を変更した回は、PrimaryをPlayback Bookmarkで、Default AudioPathをProjectごとの設定で確認する。演奏中の状態は実機条件が揃った回に確認する。[Transportの受入と引継ぎ](../development/macos-juce-retirement-transport-combos-2026-11-30.md) | 値の文字幅、配置、アンカーと候補行のヒット領域、押下・無効・選択・フォーカス、重ね順、マウスとキーでの確定、Escを照合する。診断PNGと欄・候補一覧それぞれの失敗・復旧を確認する。 |
| 1b. 残るコンボと選択一覧（段階2） | [現在の残件](#現在の残件)と下記の順を参照し、次に着手できる欄へ進む。Timelineや文書の階層メニューは親の項目で扱う。 | 1aと同じ表示・入力・復旧に加え、編集可能コンボの入力・IME・フォーカスと一覧のスクロールを比較する。共用一覧の変更時は影響するPrimary／Default AudioPath、Segment／Motif Boundary、Secondary、Bookmarks、Metronome、Standard、DLS Conditions、Transition、MIDI/Performance、Settingsを再試験する。 |
| 2. 残りの共通部品と文字入力（段階2） | `Start Length Proof.pro` の `Segment1.sgp` から浮動Propertiesを開く。残るタブ、入力、スピン、ボタン、チェック、ラジオを確認し、Motif・Wave・DLS・Segment Lengthに共用部品を展開する。続いて表セルと未移行のスクロールバー、保存確認・複数ボタンの警告・FileOutputのアプリ所有UIを移す。 | 日英入力・IME・選択・折返し、Tab・Return・EscとAX、通常・押下・無効を照合する。共用の描画・入力・サーフェスを変更した回は、影響するSettings、ToolGraph、Properties、Tree改名、Help、Script、Timelineの受入済み状態を再試験する。 |
| 3. 横・縦TimelineとPattern／Motif（段階3） | Treeから `Windows Focus Baseline.pro` の `EditPosition.sgp` を開き、横Sequenceと親のクリップ、位置線の部分更新を確認する。横の残る共通ルーラー、見出し、開閉・要約、Variation、PropertiesとTrackの親子メニューへ進む。次に `Vertical Integration.pro` の縦表示で見出し、メニューとフォーカス、Wave・Velocity／Echo・ChordMap・Mute・Patternの編集を照合し、Pattern／Motifロールの残る鍵盤・位置線へ進む。 | 通常の編集入口、ドラッグと取消し、ズームとスクロール、Undo／Redo、保存・別起動を比較する。横・縦それぞれ同じ素材・表示・操作列でp95、描画・提示、更新範囲、入力反映数、音声コールバック欠落を採取する。 |
| 4. 文書の固有面（段階3） | `BandProject.pro` のTreeから `Standalone Band.bnp` を開き、PCh#とPCh Nameの下の行選択と編集から着手する。Band・DLS・Waveの親パネル、残る表・鍵盤・波形・エンベロープ、ChordMap・Styleのグラフと一覧に進み、AudioPath・Container・ToolGraph・Scriptの表セル、Palette、参照・編集部品を移す。 | 空・欠落・選択・無効、狭幅と前後関係、編集・取消し・履歴・保存・別起動を照合する。共用経路を変更した回はDLS InstrumentとWaveの専用面、Script Source、移行済みの文書表見出し・スクロールバーを影響に応じて再試験する。再生に触れる項目では範囲WAVとCore Audio実機を個別に記録する。[文書の比較素材](../development/macos-juce-retirement-document-table-headings-2026-11-30.md#候補と素材) |
| 5a. 外枠と短命なビュー（段階4） | `Windows Focus Baseline.pro` のTreeから文書を2つ開き、前面切替と最小化から着手する。Project Tree、作業領域、子文書、浮動Properties、ツールバー、ステータス、補助窓の順に親の描画と提示を移す。AppKitに起動・コマンドの受け口を移し、メニュー、ツールチップ、ドラッグと終了像、警告の窓、OSパネルの呼び出しと復帰を照合する。 | ドック・浮動、最小化・復元・前後関係、終了後のフォーカスを比較する。短命な状態を実際に出して、サブメニューの重なり、範囲外へのドロップ、Esc後の像と入力、OSパネルの確定・取消しを記録する。 |
| 5b. Help、画像生成と出力（段階4） | F1からHelpを開き、本文の組版・リンク・検索結果への移動と印刷を比較する。アイコンとカーソルの生成・提示、通常画面と同じ描画を使う診断PNGへ進む。5aで変更した外枠や子ビューと合わせて採取・合成を閉じる。 | Helpの画面組版と印刷、アイコンの倍率とカーソルのホットスポット、非活性子文書とポップアップの採取範囲を照合する。通常描画と診断PNGを対応づけ、初回・リサイズ失敗時の前フレーム保持または状態表示と再描画を確認する。 |
| 並行. プラグイン（段階5） | 先行プローブのParameter Probe／Editor Probeを使い、PChannelの割当から開く汎用パラメーター面を先に移す。AUは演奏中のAudio Unitからビューを取得し、VST3はSDK側が同じプラグインのcomponentとcontrollerを保持して `IPlugView` をAppKitに接続する方式を製品で検証する。 | 両形式の汎用・専用、開閉・フォーカス復帰、パラメーターとBypass、保存・別起動、Core Audioと範囲WAVを照合する。音声側からGUI付き `juce_audio_processors` を外し、アプリ側の汎用描画と専用ビューのホスト境界を台帳で確認する。[先行プローブ](../development/macos-juce-retirement-plugin-probe-2026-11-30.md) |
| 6a. クリーン構成とリンク監査 | 現行のReskia検証では、外部ディスク上の空のビルド先を使い、`macos-release` に `-DPRODUCER_DESKTOP_RESKIA=ON` を明示する。比較構成は独立したビルド先を使う。既定で配布構成を再現する判定は6cで行う。 | 有効な設定、コンパイル依存、リンクマップ、未stripシンボルと候補のハッシュを記録する。リンク元を変えた候補ではJUCEモジュールの入力と前回からの増減を照合する。再リンクで監査資料を作る場合は候補と `__TEXT,__text` を照合する。[外部ディスクの手順](../development/external-storage.md#rtl9210b-cgでビルドする) · [リンク監査の実例](../development/macos-juce-retirement-property-row-audit-2026-12-03.md) |
| 6b. 共用のpeerと画面提示の撤去 | 代表の `NativeEntryDialog` から、AppKit親子窓の表示、入力・モーダル結果、フォーカス復帰をJUCE peerから切り離す。受入後に共用ダイアログへ展開し、メニュー、浮動窓、子文書と主窓で残るpeer、JUCE画像仲介と合成を追う。 | 代表例は通常の入口から開き、マウス、Tab・Return・Esc、アクセシビリティ、フォーカス復帰、通常表示・診断・描画失敗からの復旧を照合する。当該画面で外れた依存を台帳に記し、影響する画面を再試験する。[現在のAppKitシート](../../apps/desktop/src/appearance/AppKitContentSheet.h) · [共用部品の再試験](#共用部品の再試験) |
| 6c. 旧構成の削除と配布判定 | 6bとアプリ所有面・プラグインの受入後、残るJUCE GUIリンク、比較ビルド、旧描画メニュー、環境変数、ビルドフラグ、旧経路専用の試験処理、JUCEへの障害時切替を削除する。 | 固定Reskiaの準備と外部ディスクの確認を済ませ、描画方式の追加指定や既存キャッシュに頼らず、`macos-release` で配布構成を再現する。全CTestを実行し、署名済みarm64 ZIPの新規展開から始めて、同じ候補で[検証と完了判定](#検証と完了判定)の全条件を照合する。 |

各面で、台帳の対象状態と既存の描画・組版・サーフェス・提示・リンク元を確認し、先行候補と新候補に同じ素材から個別の作業コピーを用意する。通常操作、診断出力、失敗と復旧を照合してから当該面の旧経路を削除し、Releaseと該当CTestを実行する。削除後の候補で影響する状態を再試験する。配置・クリック領域・重ね順・文字幅と輪郭の画素差を個別に記録する。`docs/development/` に候補と素材のSHA-256、起動設定、再現手順、画像・ログ、保存値・別起動、削除した呼び出し元と残るホスト依存を残す。台帳と[現在の残件](#現在の残件)に候補変更の影響と再試験範囲、次の台帳行と最初の操作を反映した時点を区切りとする。

Core Audio実機、音響録音・聴取、倍率の異なる物理ディスプレイ間の移動、Timelineの可視更新p95に未確認がある回は、台帳に対象状態・条件・再試験手順を残す。順番は共用経路の依存に適用し、機器や素材を待つ試験から独立した実装・比較と段階5は続ける。最終配布判定では保留した状態を含む全条件を同じ展開候補で照合する。

#### 1bの残りを外す順番

1. **Sequence PartとSnap。** `Windows Focus Baseline.pro` のTreeから `DenseStrips.sgp` を開き、Part 2を選んだときのPChannel 3への連動と、SnapのGrid／None、Escを比較する。続いて `EditPosition.sgp` でノートを選び、Snapを確定した直後にピアノロールで編集できることを確認する。その編集を保存し、別プロセスで同じ値を開く。
2. **編集可能なPChannel。** 同じSequence Toolbarで一覧内の値、一覧外の有効な手入力、無効値を試す。日英の入力、IMEの変換・取消し、Return／Esc、フォーカス復帰を比べ、手入力したPChannelの新規ノートを保存して別プロセスで確かめる。次にTime Signatureの `Divide Beat into` に展開し、手入力と候補選択のほか、拍の分割を示す記号も比較する。
3. **残るコンボとChoiceList。** PropertiesのTrack Groupと参照先、Add ParameterやSequence Controllerの選択欄、DLS・Wave・Style・AudioPathの文書内コンボへ進む。Wave Streaming、Script変数、DLS試聴プロファイルの次は、Motif Band、Project WaveのDLSへの追加、再生中のTransition、WAV書き出しを通常の入口から照合する。StylePlayerの8欄の次はChordMapのMap Detailsを開き、ページとページに連動する選択欄を照合する。次に `Batch Study.pro` の `Quantize Study.sgp` の音符からQuantizeを開き、Divide Beat intoの分割値と音価記号を比較する。その後、Segment TriggerのモーダルとモデルレスのBoundary・AudioPath、Segment・Style・Motif、Container FilesのSort Byへ進む。続いてScript RoutineのScript・RoutineとSignpost Group・Signpost Trackの一覧を照合する。同じ `S4 Integration.pro` の `Embedded.sgp` でGrooveイベントのF11からGroove Level Propertiesを開き、Repeat PatternとEmbellishmentを移す。次に `LangTraceTest.pro` の `Script5.spp` の子からScript Propertiesを開き、Language一覧での即時反映とEsc後の値を確認する。次に `Param Proof.pro` の `Velocity Arrangement.sgp` でParameter Curve Propertiesを開き、Typeと、その下にスクロールして表示するStart Modeを移す。続けてEchoの専用Parameter Curve PropertiesでType・開始条件・数値と反転を照合する。次にContainer Filesの3一覧でスクロールと所属を比較し、Pattern Part DisplayのLink To Existing PartとChoose Existing PartRefを開く。続いてAudioPathのAdd/Remove BusesとCreate New File(s)の種類一覧を照合する。次に内蔵Pattern TrackのPropertiesでPartタブを開き、Variation Lock ID、Variation Play Order、Default Play Mode、Chord LevelとFixed referenceの欄・一覧を移す。続いてSequenceとPatternのCurve Propertiesが共有するTypeを照合し、標準Releaseから共用コンボの旧一覧と試験切替を削除する。その後はToolGraphとMuteのPChannel一覧のコンパクトスクロールバー、Settingsの分類一覧、Choose DLS InstrumentのInstruments一覧、DLS Collections欄と候補、Bank／Patchの読取り値、枠とOK／Cancelの順に移す。続いてToolGraphのPChannel Groupで、グループ行・選択・割当表と連動するスクロールを移す。Tool Paletteの行・見出しとドラッグ像を同じ文書で照合する。続いてAudioPathのEffect Paletteを移し、台帳の独立・埋め込み一覧の残件へ進む。プラグインの割当一覧は並行項目と照合する。

この順で各欄・一覧の旧描画を外し、台帳の対象状態に削除と再試験の証拠を記録してから表の2へ進む。Standardの縦表示方式、DLS Conditions、Transition Options、Metronome、MIDI/Performance、Settingsの移行結果は[現在の再開地点](#現在の再開地点)に引き継ぐ。

### 最初の試作の受入

1. `Windows Focus Baseline.pro` の `EditPosition.sgp` を既存のTreeから開く。日本語900 ptと英語1280 pt、1×と2×で、同じ文書・倍率・スクロール・選択を現行Reskia候補と比較する。罫線、文字の寸法、鍵盤とノートの位置、クリック領域、重なり、クリップを照合する。
2. 白鍵・黒鍵で同じ時刻の半透明矩形が音高方向だけに移動し、横位置とtickを保持する。ノート選択、ドラッグの確定とEsc、水平・垂直スクロール、ズーム、Undo／Redoと保存・別起動を両方式で確認する。保存時刻など生成メタデータに差がある場合は、編集データを独立に照合する。
3. 試作の描画ターゲットとそのテストをJUCEのヘッダーおよびリンクなしでビルドする。アプリ上でも当該ビューの通常表示・撮影・部分更新を同じ直接描画で行い、その面で旧コールバックやJUCE合成が呼ばれないことを確認する。別の面を支える移行用ホストは台帳に記録する。
4. リサイズ時のサーフェス作成失敗を再現する。利用できる正常な前フレームを保持し、再作成後に正しい倍率と編集状態で再描画する。初回失敗時はAppKitで状態を報告でき、復旧後に編集・保存を続けられることを確認する。復旧はReskiaとAppKitの経路で完結させる。

描画するビュー、ピクセルの寿命、画面上の最終提示と実際の入力を一続きで確認できた時点で試作を受け入れる。

## 検証と完了判定

### 共用部品の再試験

各変更では、変更した共用経路を通る代表例と直接影響する画面を再試験し、候補と確認した状態を台帳に対応づける。

| 変更した経路 | 代表例と確認する状態 |
| --- | --- |
| メニューの計測・配置・入力 | ChordセルのKeep ConstantとScriptの変数・ルーチンで、長い日本語項目、幅・クリップ、サブメニューの位置、マウスとキー、Esc後のフォーカスを確認する。 |
| ウィンドウ・peer・共用入力 | 浮動Propertiesと子文書2つを開き、前面切替・最小化・復元、Tab・Esc、日本語IME、アクセシビリティと診断PNGを確認する。モーダルの変更時は代表の入力ダイアログで確定・取消し後の復帰を確認する。 |
| Timelineの描画・提示・位置線 | `Vertical Integration.pro` の横・縦表示で同じスクロール・ズーム操作列を使い、入力の画面反映数・可視更新p95、描画／提示時間、更新領域、再生中の音声欠落を比べる。[既存の操作列と計測](../development/macos-juce-retirement-horizontal-native-position-2026-12-03.md#横縦の入力から画面まで) · [ビルド停止中の再計測](../development/macos-juce-retirement-timeline-idle-timing-2026-12-03.md) |
| 共用サーフェス・画像出力 | 横Sequenceと重なった子文書、変更した短命な面で、通常表示とPNGの対応、初回・リサイズ失敗時の状態、復旧後の入力を確認する。 |

物理ディスプレイ間の移動と音響録音・聴取は、必要な機材・素材と実施できる時期を早めに確認し、対象状態と試験手順を台帳に記す。条件が揃うまで独立した作業を進め、配布判定では日英・窓幅・倍率を含む統合検証とともに、同じ展開候補へ試験結果を結び付ける。

### 配布候補の判定

- **ソースとビルド。** 移行済みの描画ターゲットにJUCEの描画操作・画像・パス・文字・スタイル・コンポーネントを持ち込まない。`compile_commands.json`、コンパイル依存、リンクマップと未stripのシンボル、配布バンドルの実行ファイルで確認する。`otool -L` は動的依存の照合に使う。最終段階では `juce_graphics` と `juce_gui_*` が静的リンクやアプリ同梱の補助プロセス経由でも入らず、JUCE由来の描画実装を別名で残していないことを確認する。OS／外部プラグイン所有のビューはホスト側の境界と開閉を追う。
- **画面と操作。** Releaseと全CTestに加え、アプリ所有面の通常・押下・無効・選択・フォーカス、短命なビュー、重ね順、PNGとHelp印刷を実機で検証する。英語／日本語、900／1280 pt、1×／2×、一台の倍率往復と倍率の異なる物理画面間の移動を、メイン窓・浮動Properties・Helpの代表ケースで確認する。台帳には試験時に画面へ出した状態と実行経路を対応づける。
- **性能と音声。** 横・縦Timelineの同一素材・同一表示・操作列で、入力から可視更新までのp95、描画／提示時間、更新領域、操作反映数、音声コールバックの欠落を比較する。先行候補で観測した時間差を引き継ぎ、図形・文字組版、バッキング更新、画像の提示のどの区間に属するかを測る。連続操作や再生を妨げる差は解消してから受け入れる。音声に触れた段階では固定範囲WAVとCore Audio実機の結果を個別に記す。[横Timelineの計時](../development/macos-reskia-wave-controls-integration-2026-11-30.md#横timelineの再生スクロールズーム) · [縦Timelineの計時](../development/macos-reskia-vertical-ime-integration-2026-11-30.md)
- **通常経路と復旧。** 署名済みの展開候補で、対象台帳の通常表示・保存・再起動、異常時の再描画と編集継続を確認する。アプリ所有の描画経路に未分類やJUCE参照が0件で、ビルド・出力・表示の三つの証拠が揃った時点で退役完了とする。未検証の機器条件は手順とともに残し、独立して進められる段階は継続する。

## 進捗と再開地点

各区切りでは `docs/development/` に候補・素材のハッシュ、対象状態、実行・保存結果、画像とログを残す。ここに受け入れた範囲と証拠を記録し、次の台帳行と最初の操作は[現在の残件](#現在の残件)に反映する。[継続用プロンプト](macos-juce-rendering-retirement-prompt.md)

### 現在の再開地点

**段階5の標準構成ではGUI付き音声ホストを外した。** 候補 `ee83327f…` は固定JUCEのheadless実装が保持する同じVST3インスタンスから `IPlugView` を取得し、AppKitの `NSView` に接続する。`Rack comparison.pro` のEditor Probe、Parameter Probe、Routing Probeで既存状態の読込み、専用・汎用画面での変更、保存と別起動、48 kHzでの再生と停止を確認した。専用ビューからの420×128→540×160 ptのサイズ変更と復元も確認した。比較WAVは各素材で全バイト一致した。標準160件と比較159件のCTestが通過し、標準のリンク入力から `juce_audio_processors` が外れた。[VST3専用ビューと音声専用ホスト](../development/macos-juce-retirement-plugin-probe-2026-11-30.md#2026-12-02のvst3専用ビューと音声専用ホスト)

候補 `555d3044…` の汎用VST3で、列挙入力の3択、数値だけの離散スライダー、初回描画失敗からの復旧、Esc、保存と別起動を照合した。48 kHzのCore Audio再演奏と、試験プラグイン単独区間のPCMがHalfで約半分になり他の演奏が変わらないことを確認した。専用窓は窓枠から縮小し、プラグインの最小寸法400×120 ptを適用した。[列挙入力と復旧](../development/macos-juce-retirement-plugin-probe-2026-11-30.md#2026-12-02のvst3列挙入力と初回描画の復旧)

候補 `ead2b470…` でアプリ拡張として登録した合成AUv3を、実際に別プロセスから製品のAppKit窓へ表示した。OSのコールバックを試験用に遅らせ、応答前の閉鎖、遅延応答後に窓が復活しないこと、再表示とフォーカス復帰を確認した。0.50の保存と別起動、48 kHzのCore Audio再演奏とStopを確認した。[別プロセスAUv3の製品試験](../development/macos-juce-retirement-plugin-probe-2026-11-30.md#2026-12-02の別プロセスauv3)

別プロセスAUv3を含むProjectの起動直後に範囲書き出しを指定すると、ラック初期化とCore Audioのコールバックが互いのロックを待つことを確認した。修正候補 `dbfd179b…` でラック準備をコールバックロックの外に移し、範囲WAVが先行と全バイト一致すること、別起動の保存値0.50、48 kHzの再演奏とStopを確認した。標準160件と比較159件のCTestが通過した。[停止の記録と修正候補](../development/macos-juce-retirement-plugin-probe-2026-11-30.md#2026-12-02の別プロセスauv3)

AUv2の汎用と専用Cocoaに続き、候補 `9b410af9…` でAUv3の非同期View ControllerをAppKit窓に接続した。合成AUv3を同一プロセス内に登録し、応答前の閉鎖、遅延応答後の再表示、nil時の汎用面への切替、値の保存・別起動と48 kHzの再生・停止を確認した。範囲WAVは先行ホストでの同じ保存状態の書き出しと全バイト一致した。標準160件、比較159件のCTestが通過した。[AUの製品経路](../development/macos-juce-retirement-plugin-probe-2026-11-30.md#2026-12-02のau汎用面とcocoaビュー) · [AUv3の実装と候補](../development/macos-juce-retirement-plugin-probe-2026-11-30.md#2026-12-02のauv3の非同期ビュー)

PChannel割当窓は候補 `bd3b8494…` で、行・選択、PChannel入力、Instrument候補と親窓をReskiaとAppKitへ接続した。英語1×／2×のScan、TabとEsc、初回・倍率変更時の失敗からの復旧、Assign／Remove、Open Editorへのフォーカス復帰、診断PNG、保存と別起動を照合した。Core Audioと範囲WAVの一致、標準160件と比較159件のCTestを確認した。[PChannel割当窓の実装と候補](../development/macos-juce-retirement-plugin-probe-2026-11-30.md#2026-12-02のpchannel割当窓)

候補 `3246eaaf…` で汎用エディターの二重ウィンドウを解消した。VST3のParameter ProbeとRouting Probeで0.65→0.50とBypass On→Off、割当窓へのフォーカス復帰、診断PNG、保存・別起動、48 kHzの再生・停止を照合した。英語2×の範囲WAVは両素材で先行と全バイト一致し、日本語1×から倍率往復した際の直前フレーム保持と復旧を確認した。標準160件と比較構成159件のCTestが通過した。[汎用画面の再試験](../development/macos-juce-retirement-plugin-probe-2026-11-30.md#2026-12-02の汎用画面の再試験)

段階2の共通部品では `Batch Study.pro` のVelocity／Quantizeの親フォームをReskiaとAppKitへ接続した。展開候補 `f52b46b5…` で文字と罫線を調整し、英語1×／2×と日本語1×の代表状態で分割・Strength、符号付きOffsetとLimit Range、無効・Tab・確定と取消し、履歴・保存と別起動を照合した。診断・初回失敗と倍率往復からの復旧、48 kHzの実機再演奏、先行と一致した保存SGP・範囲WAV、標準160件と比較構成159件のCTestを確認した。[一括編集の候補と検証](../development/macos-juce-retirement-note-batch-parent-2026-12-02.md)

音符配色の展開部は候補 `c056d330…` で色相、彩度・明度、プレビューとスライダーをReskia、RGB欄をAppKitへ移した。英語1×／2×の通常操作、診断PNG、初回・倍率変更失敗の復旧、取消し・Undo／Redo・保存と別起動を確認した。`52CD6A` と `247B5A` の保存SGPは先行候補と全バイト一致した。色面の画素差は実行記録に残した。[配色の展開部の候補](../development/macos-reskia-note-colour-2026-11-29.md#2026-12-02の展開部の退役)

共通部品では候補 `79bd570b…` でDLSリージョンの減衰とFine Tuneを、候補 `ee83327f…` でWave項目のPerformanceのスライダーと範囲ロック、Wave Track／Partの減衰スライダーをReskiaとAppKitへ接続した。日本語900 pt・1×／2×の代表操作でUndo／Redo、保存と別起動、診断と復旧を確認した。DLSとWaveの保存・範囲WAVはそれぞれ先行と一致し、48 kHzのCore Audioで再演奏と停止を照合した。[DLSリージョンの候補と受入](../development/macos-reskia-specialised-integration-2026-11-29.md#2026-12-02のdlsリージョンのスライダー退役) · [Wave項目の候補と受入](../development/macos-reskia-specialised-integration-2026-11-29.md#2026-12-02のwave項目の減衰と範囲ロック退役)

候補 `f6512c89…` でDLSプール内のToneと独立WaveのStereoのSampleスライダーを移し、Wave項目のロックと共に描画をJUCEに依存しない `PropertyFrame` に集めた。日本語900 pt・1×／2×で画素、診断、障害復旧、減衰17.1 dBとFine Tune 9.86のUndo／Redo・保存と別起動を照合した。保存DLP／WVPと範囲WAVは先行と全バイト一致し、48 kHzのDLS演奏と独立Wave試聴を確認した。[Sampleスライダーの候補と受入](../development/macos-reskia-specialised-integration-2026-11-29.md#2026-12-02のdlsとwaveのsampleスライダー退役)

候補 `ead2b470…` で同じ二つのSampleにある数値欄とスピンをAppKitとReskiaへ移した。日本語900 pt・1×／2×で増減、Return・Esc・Tab、ループと選択長のロック、Undo／Redo、保存・別起動、診断と障害復旧を照合した。先行と全バイト一致したDLP／WVPの変更は対象Waveの `wsmp` に限られた。[Sample数値欄の候補と受入](../development/macos-reskia-specialised-integration-2026-11-29.md#2026-12-02のdlsとwaveのsample数値欄退役)

同じSampleのラベル、Loop、再生方式、ロック、切り詰め・圧縮のボタンを専用Reskia面に接続した。ToneとStereoで矢印キー、Space、押下と無効、Undo／Redo、保存・別起動、診断と復旧を照合した。続いてInfoの文字入力、複数行欄、PCMの読み取り専用値、GUIDボタンをAppKitとReskiaに移した。日英1×／2×の代表操作で入力・取消し・フォーカス・保存を照合した。候補 `2131b429…` で表示を調整した4ケースの保存値を別起動で再確認した。[SampleとInfoの候補と受入](../development/macos-reskia-specialised-integration-2026-11-29.md#2026-12-02のdlsとwaveのsampleとinfoの本文)

候補 `6987c28d…` でToneとStereoの「圧縮・ストリーミング」をReskiaとAppKitへ移した。無効な圧縮欄、独立Waveの先読み376 ms・プリロール無効、Undo／Redo、保存・別起動、診断と初回・倍率変更時の復旧を確認した。保存WVPは先行と全バイト一致し、変更が `wavh` に限られることを独立検査で確認した。[圧縮とストリーミングの候補と受入](../development/macos-reskia-specialised-integration-2026-11-29.md#2026-12-02のwave-propertiesの圧縮とストリーミング)

候補 `37bf8b7b…` でMac ToneのリージョンのSample/PlaybackをReskiaとAppKitへ移した。Wave設定の継承と無効欄、ループ開始501・長さ1,200・Loop and Release、矢印キー、確定・取消し、Undo／Redo、保存・別起動、診断と復旧を照合した。DLPと両ケースの範囲WAVは先行と全バイト一致した。48 kHzのCore Audioで独立Wave試聴とDLS再演奏を確認し、標準160件と比較159件のCTestが通過した。[DLSリージョンのSample/Playbackの候補と受入](../development/macos-reskia-specialised-integration-2026-11-29.md#2026-12-02のdlsリージョンのsampleplayback)

候補 `c8d53312…` でMac Toneの「リージョン」タブをReskiaとAppKitへ移した。Wave LinkのPhase Group ID 25、MasterとMultichannel、Wave Channelの右、減衰12.3 dB・Fine Tune −7.25・Root Note D5の確定・取消し、保存・別起動を比較した。DLPと範囲WAVは先行と全バイト一致し、48 kHzのCore Audioで再演奏とStopを照合した。本文と一覧の診断・初回と倍率変更失敗からの復旧、Sample/Playbackの再試験、標準160件と比較159件のCTestを確認した。[DLSリージョンのWave Linkと上書きの候補と受入](../development/macos-reskia-specialised-integration-2026-11-29.md#2026-12-02のdlsリージョンのwave-linkと上書き)

候補 `4212c8fd…` で `Motif Workflows.pro` の `accordion` を使い、浮動Propertiesの「モチーフ」と「ループ」の本文をReskiaとAppKitへ移した。日英1×／2×で名前と日本語IME、長さ、Variation Reset、Startの行単位入力、有限とInfinite、ループ両端と全域リセット、診断と復旧を照合した。保存Styleと範囲WAVは先行と全バイト一致し、別起動で開始961 tick、ループ960〜2,304 tickと3回反復、48 kHzの再演奏とStopを確認した。標準160件と比較159件のCTestが通過した。[Motif Propertiesの候補と受入](../development/macos-juce-retirement-motif-properties-2026-12-02.md)

候補 `3efcfeb9…` でMotifの「境界」の本文を移した。日英1×／2×でMarker、説明、Default、コンボとラジオの重ね順・フォーカス、操作と履歴、保存と別起動を確認した。保存StyleとPlay Markerで起動する範囲WAVは先行と全バイト一致した。

候補 `65827bab…` では、Segment Startの描画と入力と浮動PropertiesのAppKit窓を標準経路にした。開始6,145 tickと拍子グループ2、Extend、別文書の無効状態、埋め込みAudioPath、保存・別起動を照合した。保存SGPと範囲WAVは先行と全バイト一致し、48 kHzのCore Audioと標準160件・比較159件のCTestを確認した。[Motif境界とSegment Startの候補と受入](../development/macos-juce-retirement-motif-boundary-segment-start-2026-12-02.md)

候補 `2d0507c8…` で「セグメント」の名前、Lengthボタンとラベル、Initial TempoをAppKitとReskiaへ移した。日英1×／2×、日本語IME、Startを含むTab順、確定・取消し、診断・初回と倍率変更失敗の復旧、保存・別起動を照合した。保存SGPと範囲WAVは先行と全バイト一致し、48 kHzのCore Audioと標準160件・比較159件のCTestを確認した。[Segmentの名前・Length・Initial Tempoの候補と受入](../development/macos-juce-retirement-segment-overview-2026-12-02.md)

候補 `db1954b6…` でSegment・ToolGraph・Containerの「情報」のラベル、Version見出し、破損時の警告とEdit GUIDボタンをReskiaへ移した。日英1×／2×、日本語IME、AppKit欄とのTab、GUIDの取消しと復帰、診断・復旧、保存と別起動を照合した。3文書のメタデータ保存と範囲WAVは先行と全バイト一致した。[Infoフォームの候補と受入](../development/macos-juce-retirement-document-info-form-2026-12-02.md)

候補 `55fc4332…` でSegmentの「ループ」の残る時刻ラベル・見出し、Resetと本文エラーをReskiaへ移した。両時間方式の端点、負数警告、最小391×200 ptでのスクロール、Resetの無効・押下とフォーカス、履歴・保存・別起動を照合した。保存SGPと範囲WAVは先行と全バイト一致し、48 kHzのCore Audioで3回の折り返し、自然終了と手動Stopを確認した。[ループ本文の候補と受入](../development/macos-juce-retirement-segment-loop-body-2026-12-02.md)

候補 `f43bb567…` で浮動Properties共用の縦スクロールバーをReskiaへ移した。「ループ」の日英1×／2×で矢印・ページ移動・つまみと本文の移動量、診断と障害復旧を照合した。狭いContainer Infoの読み取り専用パスと、VelocityのParameter Curveの開始モード、選択・取消し・フォーカスを再試験した。保存SGPと範囲WAVは先行と全バイト一致し、48 kHzのCore Audioで「ループ」の3回の折り返し、自然終了、手動Stopを確認した。[縦スクロールバーの候補と受入](../development/macos-juce-retirement-properties-scrollbar-2026-12-02.md)

候補 `225bad0c…` で、Parameter Control、Sequence、StyleのTrack Group Assignmentの共用枠、ラベル、説明をReskiaへ移した。Parameter Controlの日英1×／2×と埋め込み一覧の診断・復旧、Sequenceのマウス押下とStyleのReturnによる確定、Escとフォーカス、履歴・保存・別起動を照合した。3文書の保存SGPとParameter Controlの範囲WAVは先行と全バイト一致し、48 kHzのCore Audioの発音と停止、標準160件と比較159件のCTestを確認した。[Track Group Assignmentの候補と受入](../development/macos-juce-retirement-track-group-form-2026-12-02.md)

候補 `00c6a43a…` で共用 `TrackPropertiesPanel` のFlagsの4枠、チェックとラジオをReskiaへ移した。VelocityとSequenceのEnable Play、無効項目、フォーカス、マウスとSpace、履歴・保存・別起動、診断とサーフェスの障害復旧を照合した。保存SGPとVelocityの範囲WAVは先行と全バイト一致し、48 kHzのCore Audioの発音と停止、標準160件と比較159件のCTestを確認した。[共用Flagsの候補と受入](../development/macos-juce-retirement-track-flags-2026-12-02.md)

候補 `2533d452…` で `TrackPropertiesPanel` の32個のTrack Groupチェックと枠、Signpost Trackの単一グループのラベルと説明、Audition SettingsのActivity Level枠をReskiaへ移した。Chordmapの日英1×／2×で最後の解除拒否、グループ1と32、Tab、保存・別起動を照合した。Script Trackの無効、Signpostの一覧・取消し、Group 2とMedium Highの保存・別起動、初回と倍率変更時の復旧を確認した。[候補と受入](../development/macos-juce-retirement-track-group-pages-2026-12-02.md)

候補 `13186d52…` でChord Track PropertiesのKey入力と数値・16進欄をAppKitへ、上下ボタン、ラベル、Sharps／Flats、共用 `HarmonyKeyboard` の白鍵・黒鍵と状態表示をReskiaへ移した。日英1×／2×でTab、取消し、キー入力、スピン、鍵盤、履歴、保存と別起動を照合した。既存Chordの4段の鍵盤、診断と障害復旧、保存SGPと範囲WAVの全バイト一致、48 kHzのCore Audio、標準160件と比較159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-chord-key-2026-12-02.md)

候補 `9ea8c341…` で「Chord Inversion」の4段の原位置と転回形の鍵盤、見出し、Next・Legal・PlayをReskiaへ移した。日英1×／2×で候補切替、原位置の無効状態、第1転回形のLegal、Undo／Redo、保存と別起動を照合した。保存SGPは先行と全バイト一致し、48 kHzの転回形試聴で発音フレームとピークが一致した。標準160件と比較159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-chord-inversion-2026-12-02.md)

候補 `368c37d4…` で「Chord/Scale」の名前・数値入力をAppKitへ移し、ルート、移調、Sharps／Flats、Levelラベル、選択欄と試聴ボタンをReskiaへ移した。日英1×／2×、日本語IME、TabとEsc、移調、鍵盤、履歴・保存と別起動、診断・復旧を照合した。ChordMapのノードとSignpostの編集、先行と全バイト一致した保存SGP・CDPと範囲WAV、48 kHzのSignpost試聴、標準160件と比較159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-chord-scale-2026-12-02.md)

候補 `ab3bbb95…` でChordMapの「Connection Properties」と「Chordmap Properties」を移した。固定・可変モード、WeightとMin／Max Beatsの範囲、スピン、Chordmap Nameと日本語IME、Tab・Esc、診断・初回と倍率変更の復旧、履歴・保存と別起動を日英1×／2×で照合した。接続切替、保存CDP・生成SGP・範囲WAVの全バイト一致、48 kHzのCore Audio再演奏を確認した。標準160件と比較159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-chord-connection-2026-12-02.md)

候補 `75d87e6a…` で埋め込みAudiopath Propertiesの両タブの本文、枠、読み取り専用の名前とGUIDをReskiaへ移した。日英1×／2×、左右キーによるタブ切替、Treeでの親Segment選択、Designerとの往復、履歴・保存と別起動、診断と初回・倍率変更の復旧を確認した。改名したSGPと右チャンネルの範囲WAVは先行と全バイト一致し、48 kHzのCore Audio再演奏、標準160件と比較159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-embedded-audiopath-2026-12-02.md)

候補 `574088ff…` でAudioPath Designerの名前入力をAppKitへ、独立AUP・埋め込みの操作ボタン、区切り、案内をReskiaへ移した。日英1×／2×、IME・Tab、割当と幅変更、ルーティング表とTimelineの往復、診断と復旧、保存と別起動を照合した。保存AUP・SGPと範囲WAVは先行と全バイト一致し、48 kHzのCore Audio、標準160件と比較159件のCTestを確認した。背後に回った横Timelineの一部がルーティング表に残る問題を修正した。[候補と受入](../development/macos-juce-retirement-audiopath-designer-2026-12-02.md)

候補 `df5393ce…` でToolGraph Designerの名前入力をAppKitへ、区切り2本、両割当ボタン、案内と下段の操作部品をReskiaへ移した。日英1×／2×、狭幅のラベル、IME、Tab／Shift＋Tab、幅変更、未対応Tool、診断と復旧を確認した。独立・Segment直下・両AudioPath内の保存文書、割当・並べ替えと2本の範囲WAVは先行と全バイト一致した。共用化したAudioPath Designer、48 kHzのCore Audio、標準160件と比較159件のCTestを再試験した。[候補と受入](../development/macos-juce-retirement-toolgraph-designer-2026-12-02.md)

候補 `90bfd7a4…` でContainer Designerの名前入力をAppKitへ、No Loads、案内、操作ボタンとオブジェクト一覧をReskiaへ移した。日英1×／2×、IMEとキー、空の一覧と42行のスクロール、診断・復旧を照合した。独立・Segment内蔵・Script Contentの保存文書、Primary割当、実行用CONと範囲WAVは先行と全バイト一致した。別起動のPlay Aliasを48 kHzのCore Audioで確認し、標準160件と比較159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-container-designer-2026-12-02.md)

候補 `0c1ea3b5…` でScript SourceのAppKit入力を標準とし、Script Designerの見出し、状態表示と操作ボタンをReskiaへ移した。日英1×／2×、選択・IME・横スクロール・履歴、Script Properties・Container・Message Window・F1 Helpとの往復、診断と初回・倍率変更の復旧を照合した。保存SPPと2本の範囲WAVは先行候補と全バイト一致し、48 kHzのCore Audio、標準160件と比較159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-script-designer-2026-12-02.md)

候補 `b955a4a3…` でScript DesignerのRoutines・VariablesとScript Message Windowの背景、行・セル、操作部をReskiaへ移した。日英1×／2×、一覧の両端、選択とCall／Set、未対応Routine、診断PNGとClear、初回・倍率変更からの復旧を確認した。構文修復の履歴・保存と別起動、Script Trackのエラー後の継続、48 kHzのCore Audio、標準160件と比較159件のCTestを照合した。[候補と受入](../development/macos-juce-retirement-script-rows-2026-12-02.md)

候補 `dbac8d55…` で独立・埋め込みBandのPChannel行・セル、ミキサー、DLSキー範囲、親画面をReskiaへ移した。日英1×／2×、狭幅、列幅とスクロール、空・無効・選択、診断・復旧を比較した。Pan／Volumeとキー範囲の保存BNP・SGPと範囲WAVは先行候補と全バイト一致した。別起動の48 kHzのCore Audio、即時停止と自然終了、標準160件・比較159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-band-designer-2026-12-02.md)

候補 `6c6b699f…` でDLS Instrumentと親ビューポート、枠、背景、ラベルと操作部品をReskiaへ、13入力欄をAppKitへ移した。日英1×／2×、720 ptでの縦横スクロールとAXクリップ、Regionなしと無効、Tab・Esc、診断と初回・倍率変更の復旧、音名とEG1の履歴・保存・別起動を照合した。保存DLPと範囲WAVは先行と全バイト一致し、48 kHzの鍵盤試聴とStop、標準160件・比較159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-dls-instrument-panel-2026-12-02.md)

候補 `1febfb40…` でDLS CollectionのInstrument、Region、Sample / Loop、Envelope、PCM Editの親画面とPCMプレビューをReskiaへ、入力欄をAppKitへ移した。日英1×／2×、4コンボ、空・無効、Tab・Esc、診断・復旧、InstrumentとWave Poolとの往復を照合した。Alternate 660のループとPCM切り取り・貼り付け、Undo／Redo、保存・別起動を確認した。保存DLPと範囲WAVは先行候補と全バイト一致し、48 kHzのCore Audioで発音とStopを確認した。標準160件・比較159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-dls-collection-2026-12-02.md)

候補 `afb7223d…` でDLS Wave Poolと独立Waveの波形、操作部とWave Toolsの親画面をReskiaへ、入力欄をAppKitへ移した。日英1×／2×、ズーム、スクロール、PCM範囲、ループ、一覧と編集中のフォーカス、診断・復旧を照合した。Alternate 660のPCM削除と独立Stereoのループ・PCM音量の保存結果は先行候補と一致し、別起動、範囲WAVと48 kHzのCore Audioを確認した。標準160件・比較159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-wave-surfaces-2026-12-02.md)

候補 `0701f5c2…` でWave Track文書、Wave Properties、Wave Track Propertiesの親画面をReskiaへ、時刻・数値・Part名の欄をAppKitへ移した。日英1×／2×の4タブ、空Part、入力とフォーカス、診断・復旧を照合した。Variation Mode、配置元、Clock TimeとMusic Time、Part名の保存が先行候補と一致し、別起動、範囲WAV、48 kHzのCore Audioでの再生とStopを確認した。標準160件・互換159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-wave-track-surfaces-2026-12-02.md)

候補 `025689af…` でChordMapの共用グラフ、Palette、ルーラーとドラッグ像をReskiaへ移した。`Path Study.pro` の `EditMap` で日英1×／2×、横・縦スクロール、狭幅、Map Details、初回・倍率変更の復旧を照合した。節点移動・接続の付け替え・Paletteからの配置をUndo／Redoして保存し、節点の位置を別起動で確認した。保存CDPと範囲WAVは先行候補と一致した。48 kHzのCore AudioでDLSの発音とStopを確認し、標準160件・互換159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-chordmap-graph-2026-12-02.md)

候補 `a62cbda1…` でChordMapのSignpost表、Map Detailsの本文と文書背景・操作部をReskiaへ、フォーム入力をAppKitへ移した。日英1×／2×、760 ptのAXクリップ、診断と初回・倍率変更の復旧を照合した。Group F、空行からの追加、名前、Cadenceの保存CDPは先行と一致し、名前とCadenceを別起動で確認した。範囲WAVと48 kHzの発音・Stop、共用AppKit入力を使うWave画面の保存、標準160件と互換159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-chordmap-details-2026-12-02.md)

候補 `83fbfff0…` でStyle DesignerのPatterns・Motifs一覧、Chord Rhythm、範囲・フラグ、文書の操作部をReskiaへ、Style SettingsとTempo入力をAppKitへ移した。HeartlandとBandlessで日英1×／2×、狭幅、選択、診断と復旧を照合した。Tempoと改名の保存STPは先行候補と一致し、別起動、48 kHzのMotif試聴と自然停止、S4の範囲WAV、標準160件と互換159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-style-designer-2026-12-02.md)

候補 `c08f5844…` でPattern／Motif文書の背景・操作部、Motifのルーラー・折畳み時のノート、Variation Compatibilityの行・セルをReskiaへ、フォーム入力をAppKitへ移した。既存の子窓ホストで背面のStyle Designerが前面の鍵盤を覆う問題を修正し、Ctrl＋Tabでの前後切替と整列を確認した。改名とVariationの保存STPは先行と全バイト一致し、別起動と48 kHzのMotif試聴、標準160件と互換159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-pattern-motif-designer-2026-12-02.md)

候補 `02a9cc5f…` でPattern／Motifと横Timeline内蔵PatternのPiano Rollを直接Reskiaへ移した。鍵盤、拍線、音符、反復と重なり、再生位置線を照合し、標準Releaseから旧Roll描画を外した。音符の挿入・ドラッグ・Esc・履歴・別起動、診断・復旧を確認し、保存STP・SGPとS4の範囲WAVは先行と全バイト一致した。横Sequenceの回帰、48 kHzのMotif試聴、標準160件と互換159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-pattern-roll-2026-12-02.md)

候補 `6899e847…` で内蔵Patternの専用Variation Choicesを移した。日英1×／2×、選択、縦横スクロール、セルの取消しと編集、行コピー、IMA切替、無効行、保存と別起動、診断と復旧を照合した。横Timelineの描画面を共用の子窓クリップに接続し、前面子窓のタイトルが背面のルーラーに隠れる問題を修正した。内蔵Rollと横Sequence、先行と一致した保存SGPとS4範囲WAV、48 kHzの再演奏とStop、標準160件と互換159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-embedded-variation-choices-2026-12-03.md)

候補 `ec816b8f…` で横TimelineのMarkerとScriptの親子メニューを独立した前面ウィンドウで直接Reskiaから表示した。日英1×／2×、Mark AllのMeasures／Beats／Grids、PasteのMerge／Overwrite、子メニューと親メニューを順に閉じるEsc、確定・履歴・保存、診断と初回失敗からの復旧を照合した。保存SGPと別起動の範囲WAVは先行試作と一致し、標準160件と互換159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-timeline-marker-script-menus-2026-12-03.md)

候補 `3ff7f89d…` で横Timelineの内蔵PatternのPiano Roll、Variation、Var Switch Point、CCレーンのメニューをReskiaへ移した。日英1×／2×、親子のEsc、診断と初回失敗からの復旧を確認した。切替点、Variation、Pitch Bend曲線の編集・履歴・保存は先行候補と一致し、別起動の48 kHz再生・Stopと範囲WAVを照合した。標準160件と互換159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-embedded-pattern-timeline-menus-2026-12-03.md)

候補 `864c6e5b…` で横Timelineのポップアップ描画を共用化し、独立Pattern／Motif、専用Variation Choices、Style Designer、ChordMapとWave Toolsの文書メニューを移した。日英1×／2×、操作・履歴・保存、別起動、診断と初回失敗からの復旧を照合した。保存STP・SGP・CDP・WVPは先行または試作と全バイト一致した。Wave Toolsの48 kHzのAudition・Stopと横TimelineのMarker／Scriptを再試験し、標準160件と互換159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-document-context-menus-2026-12-03.md)

候補 `ffd24630…` で縦Timelineの鍵盤、ルーラー、移行済みトラック列・見出しを標準にし、共用の子窓クリップを適用した。`Vertical Integration.pro` のルーラーとCC見出しメニュー、英語1280 pt・日本語900 ptの1×／2×、Waveとの前後切替、診断と失敗復旧を確認した。続く候補 `00457409…` では背景と空の列も移し、旧Canvasの描画を標準から外した。Page Turnの部分更新・Stop、Marker・MuteとPatternの編集・履歴・別起動、外部Chordmapからの和声生成と再演奏を実機で照合した。スクロール24／24とズーム14／14の画面更新を確認し、48 kHzの実機再生の欠落は0件、範囲WAVは先行と全バイト一致した。標準160件と互換159件のCTestが通過した。[縦Timelineの候補と受入](../development/macos-juce-retirement-vertical-standard-2026-12-03.md)

候補 `302ee821…` で横・縦共用のTimelineメニューを直接描画へ移した。Snap Toの子から親へ戻るEsc、横・縦とSequence終端外の音符挿入・履歴・保存、日英と診断・初回失敗からの復旧を照合した。3ケースの範囲WAVは先行と全バイト一致し、縦の別起動は48 kHz再生とStopを確認した。縦のChordmap列での参照変更は先行と同じSGPになり、別起動で復元した。標準160件と互換159件のCTestが通過した。[共用Timelineメニューの候補と受入](../development/macos-juce-retirement-timeline-context-menu-2026-12-03.md)

候補 `11472bc2…` でWaveの配置行と縦Variation、Parameter行のメニューを直接描画へ移した。`Layer Study.pro` と `Param Proof.pro` で日英1×／2×の表示と診断、取消し、配置とParameterの削除、Variationの非表示・再表示と別起動を照合した。Undo／Redo後のSGPと範囲WAVは先行と全バイト一致し、48 kHzの実機再生の欠落は0件だった。標準160件と互換159件のCTestが通過した。[WaveとParameterの候補と受入](../development/macos-juce-retirement-wave-parameter-menus-2026-12-03.md)

候補 `f23c9440…` でProject Treeの右クリックとShift＋F10のメニューをReskiaへ移した。`Windows Focus Baseline.pro` でSort Treeの段階的なEsc、サイズ順と名前順、DenseStripsの改名・保存・別起動を照合した。ドックと浮動Treeで診断PNGを比較し、日本語1×／2×と初回作成失敗からの復旧を確認した。標準160件と互換159件のCTestが通過した。[Project Treeメニューの候補と受入](../development/macos-juce-retirement-project-tree-menus-2026-12-03.md)

候補 `3f62779e…` でProject Treeの行の文字・アイコン・選択枠をReskiaへ移した。`Windows Focus Baseline.pro` の日英1×／2×で選択・子の展開・改名の取消しと行ドラッグのEscを照合し、浮動Treeで親子メニューを再試験した。Shift＋F10から改名したSGPは先行と全バイト一致し、別起動で復元した。診断・初回失敗からの復旧、標準160件と互換159件のCTestを確認した。[Project Treeの行の候補と受入](../development/macos-juce-retirement-project-tree-rows-2026-12-03.md)

候補 `e3b6c6b4…` でProject Treeの枝線、開閉ボタン、背景、スクロールバー角、フォルダーのドロップ枠を移した。ドックのドラッグ像もAppKitの一時パネルに直接描く。日英とドック・浮動、900 ptで深いTreeの縦横スクロール、ドラッグのEscと浮動化、フォルダー移動・複製、診断と初回・倍率変更時の復旧を照合した。枝を閉じた背景は先行と全画素一致した。標準160件と互換159件のCTestを確認した。[Project Treeの枝線・背景とドック像の候補](../development/macos-juce-retirement-project-tree-dock-and-surface-2026-12-03.md)

候補 `3225441e…` でProject Treeの行ドラッグと終了時の像をReskiaへ移した。標準起動で保持中の行が表示されることを確認し、日英と初回障害、Escで戻る像、フォルダー移動・複製を照合した。浮動TreeからのWave配置・履歴・別起動、先行と同じSGP・範囲WAV、48 kHzの再演奏とStopを確認した。標準160件と互換159件のCTestが通過した。[行ドラッグの候補と受入](../development/macos-juce-retirement-project-tree-row-drag-2026-12-03.md)

候補 `42fdf824…` で幅ガイドとドック先をReskiaへ移した。通常とAppKit子文書の各12状態で先行と座標が一致した。分割線と右ドック枠、Esc後の消去、診断PNGの分割線が全画素一致し、別起動で幅と右ドックを復元した。通常窓・子文書側それぞれの初回障害からの復旧、標準160件と互換159件のCTestを確認した。[ガイドの候補と受入](../development/macos-juce-retirement-workspace-dock-guide-2026-12-03.md)

候補 `de8feda1…` でProject Treeの外縁、浮動枠、グリップ、幅調整の分割線をReskiaへ移した。日英1×／2×、分割線のフォーカスと矢印キー、外縁・グリップ・右ドック・浮動枠の画素、診断と初回障害後の操作を照合した。標準160件と互換159件のCTestが通過した。[枠と操作部の候補と受入](../development/macos-juce-retirement-project-tree-frame-2026-12-03.md)

候補 `8dba4c30…` でTree内部の挿入線と対象グループの枠を直接描画にし、標準起動でAppKit改名欄を開くようにした。DLSのWavesへのToneのドロップは保持・Esc・保存と別起動、PCM2本の一致を確認した。F2の日英入力、日本語変換とコピー・貼り付け、取消しと確定・フォーカス・保存と別起動を照合した。標準160件と互換159件のCTestが通過した。[挿入マーカーと改名の候補](../development/macos-juce-retirement-project-tree-insertion-and-rename-2026-12-03.md)

候補 `6b016026…` でツールチップをAppKitとReskiaへ移した。親窓と浮動Standard、日英1×／2×で位置とフォーカス、クリックと時間経過による閉鎖、再表示を照合し、診断PNGと実画面は最大1階調の差だった。初回障害からの復旧と標準160件・互換159件のCTestを確認した。[ツールチップの候補と受入](../development/macos-juce-retirement-toolbar-tooltip-2026-12-03.md)

候補 `c2a7b433…` でステータス行の文字とフィールド枠をReskiaへ移した。日英1×／2×、診断と初回・倍率変更障害の復旧、3回の折返しと自然終了、手動Stop、WaveのZoomと形式を照合した。48 kHzの期限超過・外部コールバック欠落は0で、範囲WAVは先行と全バイト一致した。標準160件と互換159件のCTestを確認した。[ステータス行の候補と受入](../development/macos-juce-retirement-status-bar-labels-2026-12-03.md)

候補 `1b256067…` でツールバーのドラッグ像をAppKitの表示から採取した。StandardのKeyboard FollowとTransportのPrimary Segmentを含む保持像、日英、Esc、浮動、上下の再ドック、初回枠障害後の操作を照合した。標準160件と互換159件のCTestを確認した。[ツールバーのドラッグ像の候補と受入](../development/macos-juce-retirement-toolbar-dock-drag-2026-12-03.md)

候補 `cbcb2b87…` でSynth StatusのCPU・Voices・Memory Use・Latency、WAV／MIDI収録先の表示欄とSynthの区切りを直接描画へ移した。48 kHzの単音・重奏とStop・Reset、収録ファイル名の確定、数値の入ったドラッグ像、日英・狭幅・診断と初回／倍率変更障害からの復旧を照合した。標準160件と比較159件のCTestを確認した。[読み取り欄の候補と受入](../development/macos-juce-retirement-toolbar-readouts-2026-12-03.md)

候補 `dfb6fd32…` でツールバーのベベル・区切り、ステータス上端、書き出し中だけ現れる行のベベルを直接描画へ移した。上下の再ドック・浮動・Esc、日本語900 ptの折返し、診断・初回と倍率変更時の復旧を照合した。1,000秒範囲の取消しと、両候補で同一になった96,000フレームの範囲WAVも確認した。標準160件と比較159件のCTestを確認した。[ベベルの候補と受入](../development/macos-juce-retirement-toolbar-bevels-2026-12-03.md)

候補 `70a5f79d…` で共用浮動パレットの枠・キャプションと閉じるボタンを移した。Standardで活性・非活性、押下、フォーカスとSpaceでの閉鎖、Transportで下部への再ドック、浮動Treeで外枠と本文の一致を確認した。日本語900 pt・1×と初回障害からの復旧、標準160件と比較159件のCTestを照合した。[浮動パレットの候補と受入](../development/macos-juce-retirement-floating-palette-2026-12-03.md)

候補 `7c454026…` で作業領域の背景と子窓の外に露出する影をReskiaへ移した。通常とAppKit子文書方式の移動・最小化・復元・全閉鎖、診断・障害復旧を照合した。横Sequenceの再生・ズーム・Stopを48 kHzで確認し、標準160件と比較159件のCTestを確認した。[作業領域の候補と受入](../development/macos-juce-retirement-workspace-background-2026-12-03.md)

候補 `2ad17065…` で子窓の枠・キャプション、リサイズ枠と最小化・最大化・閉じるボタンを移した。通常とAppKit子文書で活性・非活性、ホバーと押下、最大化・復元と個別閉鎖、枠のリサイズ、重なった窓のキャプションへの影を照合した。日英・診断・障害復旧、横Sequenceの48 kHz再生・ズーム・Stop、標準160件と比較159件のCTestを確認した。[子窓の候補と受入](../development/macos-juce-retirement-child-window-chrome-2026-12-03.md)

候補 `03141293…` で最小化欄の復元ラベル、閉じるボタン、横スクロールバーを移した。900 ptで5文書を最小化し、左右端、右端からの復元・閉鎖とTransport対象、日英・診断・初回と倍率変更時の復旧を照合した。標準160件と比較159件のCTestを確認した。[最小化欄の候補と受入](../development/macos-juce-retirement-minimised-documents-2026-12-03.md)

候補 `9212e82b…` でAppKitがメイン窓を所有する標準起動を受け入れた。移動・リサイズ、最小化・全画面からの復元、通常と全画面の別起動、OSパネルからの復帰、診断と日本語IME・改名の保存を照合した。横Sequenceの48 kHz再生・ズーム・Stop、標準160件と比較159件のCTestを確認した。[メイン窓の候補と受入](../development/macos-juce-retirement-appkit-main-window-2026-12-03.md)

候補 `ee1c5674…` でメイン窓の背景をAppKit配下の独立したReskia面に移した。ツールバーとステータス横の露出部、リサイズ、最小化・全画面と別起動、日英・診断・初回とリサイズ時の復旧を照合した。AppKit子文書方式の横Sequenceを48 kHzで再生してズームとStopまで確認し、標準160件と比較159件のCTestを確認した。[親窓背景の候補と受入](../development/macos-juce-retirement-appkit-main-backdrop-2026-12-03.md)

候補 `00840648…` でウィンドウ内のメニュー行とFile・ImportをReskiaからAppKitへ提示する。日英で6つの見出しの矩形、クリックとCmd＋E、見出し切替とEsc、最大化した子窓のアイコンを照合した。FileとImportの診断・障害復旧、OSパネルのCancel、保存後のProjectと子文書の一致、標準160件と比較159件のCTestを確認した。[メニュー行とFileの候補と受入](../development/macos-juce-retirement-main-menu-file-2026-12-03.md)

候補 `b38fd14d…` でImportの行を先行候補の矩形に揃え、Edit、View、Window、Add-Ins、Help、Chordmapと最大化した子窓のドロップダウンを移した。日英のWave Variation 32とAuto、EditのInsertとTrack、子窓メニューの無効項目と復元、Message WindowとHelp、ImportのOSパネルを照合した。標準の共有peerで子窓本文の下地と重なった影をReskiaへ移し、移動、最小化・復元、診断と障害復旧、横Sequenceの48 kHz再生・ズーム・Stopを確認した。標準160件と比較159件のCTestを確認した。[メニュー、子窓の下地と影の候補と受入](../development/macos-juce-retirement-workspace-menus-2026-12-03.md)

候補 `7e46c680…` でHelpの索引と本文検索を標準のAppKit入力へ移した。`Count Study.pro` のF1から日英の検索、候補・変換と取消し、貼り付け、TabとReturn、記事、印刷の取消しと文書への復帰を照合した。独立窓の診断PNG、枠の初回障害と倍率変更からの復旧、標準160件と比較159件のCTestを確認した。[Help入力の候補と受入](../development/macos-juce-retirement-help-query-2026-12-03.md)

候補 `0af94c91…` でHelpの索引・検索結果と空結果を専用Reskia面に移した。日英の一覧、End／Home、行からの記事表示、未一致、印刷の取消し、診断・障害復旧、標準160件と比較159件のCTestを照合した。[Helpの結果一覧の候補と受入](../development/macos-juce-retirement-help-results-2026-12-03.md)

候補 `48de23b9…` でHelpの目次行と開閉記号を専用Reskia面に移した。日英の21→1→21行の開閉、行選択からの記事表示、診断、初回障害復旧、標準160件と比較159件のCTestを照合した。[Help目次の候補と受入](../development/macos-juce-retirement-help-contents-2026-12-03.md)

候補 `4247c98a…` でHelpのナビゲーション枠を専用Reskia面へ移した。隠す・再表示、タブ切替、日英の診断、初回描画と倍率変更の障害復旧、標準160件と比較159件のCTestを照合した。[ナビゲーション枠の候補と受入](../development/macos-juce-retirement-help-navigation-frame-2026-12-03.md)

候補 `dfa81905…` でHelpの本文・表・リンクをReskiaへ移した。段落を幅・文字サイズごとに組版して再利用し、表示範囲を描画する。日英の段落と表、リンクのクリックとTab・Return、文字拡大・幅変更、ページ・つまみ・履歴、印刷プレビューの取消し、診断と障害復旧を照合した。標準160件と比較159件のCTestを確認した。[Help本文の候補と受入](../development/macos-juce-retirement-help-article-2026-12-03.md)

候補 `debdc357…` でHelpの背景と上段の6ボタンをReskia面へ移した。日英で先行と同じAX矩形、履歴と文字サイズ上下限の無効状態、本文リンク、印刷プレビュー、診断と初回・倍率変更の障害復旧を照合した。標準160件と比較159件のCTestを確認した。[Helpの背景と操作部の候補と受入](../development/macos-juce-retirement-help-window-background-2026-12-03.md)

候補 `68c6bd88…` でHelp窓をAppKit所有へ移した。移動・リサイズ、Cmd＋Wと閉じるボタン、再表示後の記事、日英の診断、日本語の変換・取消し、印刷プレビューと文書への復帰を照合した。標準160件と比較159件のCTestを確認した。[AppKit Help窓の候補と受入](../development/macos-juce-retirement-help-appkit-window-2026-12-03.md)

候補 `53f8af5f…` でHelp本文の下矢印を9 pt上げ、日英で上下とも1クリック16 ptの移動を照合した。カスタムカーソルをSVGからReskiaで生成し、分割線とトラック選択の画像・ホットスポット・操作、無効項目を含む子窓メニュー、標準160件と比較159件のCTestを確認した。[カーソルとHelpスクロールの候補と受入](../development/macos-juce-retirement-cursor-help-scroll-2026-12-03.md)

候補 `9b4da36d…` で横Timelineの開いたCC、Tempo、TimeSigの本体を標準経路にした。先行の試験切替ありの構成と、表示・編集・履歴・保存と別起動を照合した。3素材の範囲WAV、CCとTempoの48 kHzの再生・停止、標準160件と比較159件のCTestを確認した。[横CC・Tempo・TimeSigの候補と受入](../development/macos-juce-retirement-horizontal-cc-timing-2026-12-03.md)

候補 `0a38dc90…` で横TimelineのMarker、Lyric、Groove、Band、Mute、和声、Style、Trigger、Script、Parameter、Waveの本体から試験切替を外した。8素材の専用PNGは先行の切替ありの候補と全バイト一致した。標準のコンパイルとリンクから `juce_gui_extra` を外し、最近使ったProjectの並びと別起動、標準160件と比較159件のCTestを照合した。[横イベント行とリンクの候補と受入](../development/macos-juce-retirement-horizontal-event-rows-2026-12-03.md)

候補 `5c5f2b0e…` で横CCの見出し、開閉部品、要約と要約内の位置線をReskiaへ移した。英語2×の開閉・編集・別起動、閉じた状態での48 kHz再生と停止、日本語1×の初回障害復旧を照合した。保存SGPと範囲WAVは先行と一致した。標準160件と比較159件のCTestを確認した。[横CC見出しと要約の候補と受入](../development/macos-juce-retirement-horizontal-controller-summary-2026-12-03.md)

候補 `6b8e2c59…` までに横の時刻・イベント見出し、左端のトラック選択と共通罫線、Mute・Parameterの残る見出し、時計・小節ルーラーをReskiaへ移した。6素材の英語2×、見出し幅、日本語1×の初回障害復旧、Mute・Velocityの保存と別起動、範囲WAV、ルーラー切替と48 kHzの再生・停止を照合した。SignpostsのCompose Chordsは見出しと同じ面で描き、押下・取消しを再確認した。標準160件と比較159件のCTestを確認した。[行見出しとルーラーの候補と受入](../development/macos-juce-retirement-horizontal-headers-ruler-2026-12-03.md)

候補 `3af77b67…` で横WaveのVariation、見出し、レイヤー操作と折りたたんだ波形行をReskiaへ移した。切替・開閉・ズーム、Music TimeのドラッグとClock Timeの減衰、保存と別起動、範囲WAV、閉じた状態での48 kHzの再生と停止を照合した。標準160件と比較159件のCTestを確認した。[横Waveの候補と受入](../development/macos-juce-retirement-horizontal-wave-variation-2026-12-03.md)

候補 `be2e1433…` で横Sequenceの見出しと楽器・Band actions・鍵盤ズーム、折りたたみ表示をReskiaへ移した。全窓診断PNGは標準でAppKitから取得する。日英と倍率、子窓の重なり・復元、実画面とPNG、48 kHzの演奏・ズーム・停止を照合し、標準160件と比較159件のCTestを確認した。[横Sequenceと全窓PNGの候補と受入](../development/macos-juce-retirement-horizontal-sequence-appkit-diagnostic-2026-12-03.md)

候補 `0c4aa3f3…` で横Timelineの内蔵Pattern要約、見出しと開閉、反復背景と位置線をReskiaへ移した。2素材の開閉・拍線・反復音符、選択、48 kHzの再生と停止、標準160件と比較159件のCTestを照合した。[内蔵Pattern要約の候補と受入](../development/macos-juce-retirement-horizontal-compact-pattern-2026-12-03.md)

候補 `1769ae66…` で横の内蔵Patternを展開したVar Switch PointとCCをReskiaへ移した。切替点、Variation無効化、Pitch Bendの編集・Undo／Redo・保存、範囲WAV、別起動での48 kHz再生と停止、日本語1×の初回復旧を照合した。標準160件と比較159件のCTestを確認した。[Var Switch PointとCCの候補と受入](../development/macos-juce-retirement-horizontal-expanded-pattern-events-2026-12-03.md)

候補 `425ac10f…` で内蔵Patternの展開見出し、Variationの操作部、楽器欄と鍵盤ズームをReskiaへ移した。32個の操作部と選択画面の往復、切替点とVariation無効化の保存・Undo／Redo、日本語1×の初回復旧を照合した。標準160件と比較159件のCTestを確認した。[展開Pattern操作部の候補と受入](../development/macos-juce-retirement-horizontal-expanded-pattern-controls-2026-12-03.md)

候補 `6c068886…` で横Timelineの位置線を合成済みReskia面の反転へ移し、MarkerのドラッグプレビューとWaveドロップのバッジを同面で描く。位置線2〜3 ptの部分更新、ドラッグ・Esc・保存と別起動、日本語1×の復旧を照合した。48 kHz再生中の計時では、横・縦ともスクロール24回とズーム14回が画面に反映され、音声の欠落は0件だった。横スクロールの入力から表示までのp95は80.012→47.630 ms。標準160件と比較159件のCTestを確認した。[位置線・ドラッグ・横縦の計時](../development/macos-juce-retirement-horizontal-native-position-2026-12-03.md)

候補 `045e4027…` で横Timeline下端の時間ズームをReskiaへ移した。押下、拡大上限の無効、縦と横の往復、診断PNG、日本語1×の初回復旧、標準160件と比較159件のCTestを照合した。[下端の時間ズーム](../development/macos-juce-retirement-horizontal-time-zoom-2026-12-03.md)

候補 `eb4a1719…` でmacOSメニューバーをAppKitへ接続した。先行と英語AXの93項目を照合し、日英のサブメニュー・Settings・参照ProjectのOSパネルと、英語の未保存時の終了取消し・破棄を確認した。標準160件と比較159件のCTestが通過した。[AppKitメニューバー](../development/macos-juce-retirement-appkit-system-menu-2026-12-03.md)

候補 `86fcda60…` で標準アプリの起動、実行ループと終了要求をAppKitへ移した。直接起動・LaunchServices、最小化と復元、未保存の終了取消しと破棄、日本語1×のパネルと終了、48 kHzの再生・停止・再演奏を確認した。標準160件と比較159件のCTestを確認した。[AppKitの起動と終了](../development/macos-juce-retirement-appkit-application-2026-12-03.md)

候補 `9db2d2e8…` で標準のアプリバンドルを製品側のCMake定義へ移した。クリーンビルドで旧メニュー用Nibを外し、同じバンドル情報と119資源、署名と新規展開、起動・終了と48 kHzの再演奏、標準160件と比較159件のCTestを照合した。[標準CMakeバンドル](../development/macos-juce-retirement-appkit-bundle-2026-12-03.md)

候補 `b7684b79…` で参照ProjectのOpenパネルをAppKitへ接続した。日英でEsc、対象外のパスを指定したときの警告、同じ窓で有効なファイルの選び直し、参照の追加と解放を照合した。標準160件と比較159件のCTestを確認した。[参照Projectのパネル](../development/macos-juce-retirement-appkit-reference-project-2026-12-03.md)

候補 `8ba1af64…` で単一文書、複数挿入、MIDI・Waveの読込み、DLSへのWave挿入を共用AppKitパネルへ接続した。英語2×の各入口、日本語1×の複数挿入と参照Project、保存SGP参照、標準160件と比較159件のCTestを照合した。[文書と素材を開くパネル](../development/macos-juce-retirement-appkit-open-files-2026-12-03.md)

候補 `7ba02c3b…` で欠落Segment、別ProjectへのScriptイベント貼り付け、PerformanceのSoundFontをAppKitのOpenパネルに移した。英語2×で取消し、復旧したSGPと選択元の全バイト一致、Scriptの取込みと貼り付け先の保存、SoundFontパスの設定保存を確認した。標準160件と比較159件のCTestが通過した。[欠落参照とSoundFont](../development/macos-juce-retirement-appkit-open-references-2026-12-03.md)

候補 `2883b659…` で標準の保存パネルをAppKitへ接続した。Segmentの上書き取消し・確定、Projectの保存・複製、Wave・Runtime・SMFの保存、WAV／MIDIの収録を照合した。日英のファイル名入力、PCMとの独立比較、標準160件と比較159件のCTestを確認した。[AppKitの保存パネル](../development/macos-juce-retirement-appkit-file-panels-2026-12-03.md)

候補 `f8a55e5d…` で旧ウィンドウ全体描画の切替と専用コンテキストを削除した。署名展開候補を比較し、同じ診断PNG、最小化と復帰、終了警告、48 kHzでの再演奏、標準160件と比較159件のCTestを照合した。[ウィンドウ全体の旧経路](../development/macos-juce-retirement-whole-frame-2026-12-03.md)

候補 `e429df4b…` で旧部分画像の `RasterContext` と試験切替を削除した。9画面の診断PNGが先行と全バイト一致し、起動と終了確認、48 kHz再生、標準160件と比較159件のCTestを照合した。通常起動と設定の試行でクリップと交差したJUCE描画の名前を記録した。[部分画像の旧経路と残る描画の記録](../development/macos-juce-retirement-offscreen-raster-2026-12-03.md)

候補 `ff5daa69…` で標準のメイン窓からJUCEのDocumentWindowを外した。英語2×の座標、日本語1×の操作と全画面の別起動、F1のHelp、起動・終了と48 kHz再演奏を照合した。標準160件と比較159件のCTestが通過した。[メイン窓の文書ホスト](../development/macos-juce-retirement-appkit-main-content-2026-12-03.md)

候補 `ec5d86b4…` で通常のツールバーボタンの描画をReskiaへ移した。無効、ホバーと押下、日英のドック移動、初回復旧、48 kHz再生とWAV収録を照合した。標準160件と比較159件のCTestが通過した。[ツールバーボタン](../development/macos-juce-retirement-toolbar-buttons-2026-12-03.md)

候補 `8f558d3c…` で共用スピンの描画をReskiaへ移した。マウスとSpace、Undo／Redo、日英の保存SGPの全バイト一致、別起動と48 kHz再演奏を照合した。標準160件と比較159件のCTestが通過した。[共用スピン](../development/macos-juce-retirement-spin-buttons-2026-12-03.md)

候補 `bfc346a7…` で共用入力欄の枠をReskiaへ移した。選択と131.25 BPMの入力、日英で全バイト一致した保存SGP、別起動、初回障害からの復旧、Performance設定の回帰を照合した。[共用入力欄の枠](../development/macos-juce-retirement-inset-field-2026-12-03.md)

候補 `3f95522c…` でドック中のツールバーの下地をReskiaへ移した。横Timeline・Wave・Styleの診断PNGが先行と全バイト一致し、英語の浮動と再ドック、日本語の折返し、48 kHz再演奏、標準160件と比較159件のCTestを照合した。[ドック下地](../development/macos-juce-retirement-docked-background-2026-12-03.md)

候補 `36d174d9…` でSettingsの窓をAppKit、下地とページ枠をReskiaへ接続した。日英の分類操作、閉じた後のフォーカス、位置と設定を保持した別起動、初回復旧、専用の診断PNG、標準160件と比較159件のCTestを照合した。[Settingsの窓と枠](../development/macos-juce-retirement-settings-frame-2026-12-03.md)

候補 `de684b6c…` でSettingsのラベルをReskiaへ移した。日英の4分類、無効表示、設定と窓位置の別起動、初回復旧と診断、標準160件と比較159件のCTestを照合した。[Settingsのラベル](../development/macos-juce-retirement-settings-labels-2026-12-03.md)

候補 `a57a1d6a…` で共用チェックボックスの描画をReskiaへ移した。日英のマウス・Tab・Space、設定の別起動、初回復旧と診断、標準160件と比較159件のCTestを照合した。混合状態の表示はSwitch Pointの統合試験に引き継ぐ。[共用チェックボックス](../development/macos-juce-retirement-checkbox-2026-12-03.md)

候補 `79dfc33d…` で共用ダイアログボタンの文字と面をReskiaへ移した。日英の押下・無効・フォーカス、Spaceでの復帰、Performanceの取消しと確定、初回復旧、標準160件と比較159件のCTestを照合した。個別のアイコン描画を引き継ぐ。[共用ダイアログボタン](../development/macos-juce-retirement-dialog-buttons-2026-12-03.md)

候補 `6a1419f2…` で浮動パレットの窓と下地をAppKitとReskiaへ移し、共用ラジオをReskiaへ接続した。Secondaryのリサイズ、親窓追従と別起動、Standard・Transport・Treeの操作、メトロノームの選択・取消し・確定・別起動、日英・初回復旧、標準160件と比較159件のCTestを照合した。[浮動パレットとラジオ](../development/macos-juce-retirement-palette-radio-2026-12-03.md)

候補 `ec296d4d…` でSecondaryツールバーのスロット番号、件数欄の通常表示と区切りをReskiaへ移した。ドックと浮動、スピンと直接入力、試聴設定の取消し、別起動と初回復旧、日英、標準160件と比較159件のCTestを照合した。[Secondaryの件数欄と番号](../development/macos-juce-retirement-secondary-chrome-2026-12-03.md)

候補 `ec296d4d…` のHelpから日英のA4 PDFを保存し、全ページの描画と本文を照合した。英語の2ページは先行 `68c6bd88…` のレンダリング画像と抽出テキストに一致した。日本語の1ページは画像、PDFKitとpdfplumberで照合した。[Help印刷の出力](../development/macos-juce-retirement-help-print-2026-12-03.md)

候補 `e546ed10…` でSecondary Audition、Transition、Metronome、Performanceのグループ枠を共用Reskiaへ移した。日英、各フォームの操作と取消し、設定の再表示・別起動、初回復旧、標準160件と比較159件のCTestを照合した。[Transportの共用枠](../development/macos-juce-retirement-transport-group-frames-2026-12-03.md)

候補 `8365397b…` でTransport設定の共用ラベルをReskiaへ移した。日英のTransitionの条件別ラベルと取消し、Performanceの設定変更、初回復旧、標準160件と比較159件のCTestを照合した。[Transportのラベル](../development/macos-juce-retirement-transport-labels-2026-12-03.md)

候補 `863d7a91…` でTransport設定の5窓をAppKit、背景をReskiaへ移した。親子モーダル、日英の設定と取消し、初回復旧、9画面の診断PNG一致、標準160件と比較159件のCTestを照合した。[Transport設定のAppKit窓](../development/macos-juce-retirement-transport-dialogs-2026-12-03.md)

候補 `51030193…` でOutput Statusのメーターを表示域ごとのReskia描画へ移した。32チャンネルの横スクロール、日英の48 kHz再生時のMute／Solo、初回復旧、先行と一致した範囲WAV、標準160件と比較159件のCTestを照合した。[Output Statusのメーター](../development/macos-juce-retirement-output-meters-2026-12-03.md)

候補 `6623337e…` でOutput Statusの改名欄をAppKit入力とReskiaへ移した。日英のF2・取消し・確定・別起動、元のチャンネルへのフォーカス復帰、日本語IMEの変換・取消し、初回復旧、標準160件と比較159件のCTestを照合した。[Output Statusの改名欄](../development/macos-juce-retirement-output-rename-2026-12-03.md)

候補 `68e60d63…` でOutput StatusとSecondaryのバーをReskiaへ移した。32チャンネルの右端と左端、浮動Secondaryの末尾と先頭の操作、日英の状態と初回復旧、標準160件と比較159件のCTestを照合した。[Output StatusとSecondaryのバー](../development/macos-juce-retirement-status-scrollbars-2026-12-03.md)

候補 `93444fee…` でSecondaryの件数欄をAppKit入力へ移した。日英でスピン、Esc・Return・Tab、試聴設定の開閉、別起動と初回復旧、標準160件と比較159件のCTestを照合した。[Secondaryの件数入力](../development/macos-juce-retirement-secondary-count-2026-12-03.md)

候補 `8ed5617e…` で共用進捗バーを標準でReskia表示にした。日英の長時間WAV書き出しと取消し、完了と先行に一致する範囲WAV、初回復旧、標準160件と比較159件のCTestを照合した。[共用進捗バー](../development/macos-juce-retirement-progress-standard-2026-12-03.md)

候補 `1116b667…` でLyric Propertiesの歌詞欄と見出しを標準AppKit／Reskiaへ移した。日英の編集、IME変換・取消し、履歴・保存・別起動、初回復旧、48 kHzの歌詞通知と自然終了、先行に一致する範囲WAV、標準160件と比較159件のCTestを照合した。[Lyric Propertiesの歌詞欄](../development/macos-juce-retirement-lyric-standard-2026-12-03.md)

候補 `09f9ac57…` でFile Detailsの読取り専用パスと見出し、Lyric Propertiesの時刻欄をAppKit／Reskiaへ移した。日英のパスコピー・未生成情報、Containerの参照、時刻の取消し・スピン・履歴・保存・別起動と先行一致、3,846 tickの実機通知、初回復旧、標準160件と比較159件のCTestを照合した。[File DetailsとLyricの時刻欄](../development/macos-juce-retirement-file-lyric-fidelity-2026-12-03.md)

候補 `6458086d…` でFileOutput・Signpost・DLSの警告の窓をAppKitへ移した。日英の本文と閉じた後のフォーカス、長文スクロール、診断・初回復旧、48 kHzのCore AudioとFileOutputの再収録、標準160件と比較159件のCTestを照合した。[警告窓のAppKit所有](../development/macos-juce-retirement-warning-shells-2026-12-03.md)

候補 `a92e2854…` でTransportのCurrent TempoをAppKit入力とReskiaの枠へ移した。日英のEsc・Return・Tab、保存と別起動、48 kHzの実機再演奏中の無効表示と初回復旧、標準160件と比較159件のCTestを照合した。[Current Tempo](../development/macos-juce-retirement-current-tempo-2026-12-03.md)

候補 `7050d4bc…` でSave Projectの保存確認窓をAppKitへ移した。日英の取消し・選択保存・別起動、タイトルドラッグと診断・初回復旧、先行と一致した両SGP、標準160件と比較159件のCTestを照合した。[保存確認窓](../development/macos-juce-retirement-save-shell-2026-12-03.md)

候補 `538965c0…` で共用のNativeEntryDialogをAppKit親子窓へ移した。日英のIME・Tab・取消し、Bookmark・Container・Waveの保存と別起動、AudioPathのフォームと診断、Export Audioの取消しと先行に一致した範囲WAV、標準160件と比較159件のCTestを照合した。AudioPathの警告後にPaletteからReturnで開き直す経路は先行でも失敗し、次の候補で修正を確認する。[共用入力フォームの窓](../development/macos-juce-retirement-entry-shells-2026-12-03.md)

候補 `5e43bdb4…` でTree・Bookmarkの警告の二重表示を解消し、AppKit所有を確認した。日英で取消しと元ファイルの保持、復元、Bookmarkの別起動、診断・初回復旧を照合した。AudioPathは警告後のPaletteのReturn、Unicode入力・履歴・保存・別起動を確認した。標準160件と比較159件のCTestが通過した。[Tree・Bookmarkの警告とAudioPathの復帰](../development/macos-juce-retirement-alert-focus-2026-12-03.md)

候補 `4a848de9…` でMetronomeとAlternate Tempoの数値欄をAppKit／Reskiaへ移した。日英のスピン、Tab・Return・Esc、別起動と先行と一致した設定、初回復旧、標準160件と比較159件のCTestを照合した。[Transport設定の数値入力](../development/macos-juce-retirement-transport-numbers-2026-12-03.md)

候補 `74449488…` でBandイベントの名前と物理・論理時刻、見出しとスピンをAppKit／Reskiaへ移した。日英のIME・負のTick・履歴と別起動、保存SGPの独立照合、先行に一致する範囲WAVと48 kHzのCore Audio再演奏・Stop、初回復旧、標準160件と比較159件のCTestを確認した。[Bandイベントの名前と時刻](../development/macos-juce-retirement-band-event-2026-12-03.md)

候補 `8436f648…` で共通の生成警告と情報窓をAppKit所有にした。三択の取消し・保存・破棄、DLSとNew Projectの警告、About、日英の初回復旧と標準160件・比較159件のCTestを照合した。共用の配置とショートカットはJUCEアラートに依存する。[共通警告と情報窓](../development/macos-juce-retirement-generated-alerts-2026-12-03.md)

候補 `05418ed3…` で浮動Propertiesと共用タブページの背景を入力の背後へ移した。Band・Lyricの別起動と48 kHzの再演奏、日英のFile Detailsとパスコピー、ContainerとSegment Trigger、初回復旧、標準160件と比較159件のCTestを照合した。[Propertiesの背景](../development/macos-juce-retirement-properties-background-2026-12-03.md)

候補 `8802dfe0…` でMIDI収録の開始設定をAppKit窓に移した。日英の取消し・設定の別起動と初回復旧、48 kHzの再演奏と自然終了、先行と全バイト一致したSMF、標準160件と比較159件のCTestを照合した。[MIDI収録の開始設定](../development/macos-juce-retirement-midi-start-2026-12-03.md)

候補 `2da124b2…` でScriptのMessage WindowとClock Time警告をAppKit所有にした。日英の通知・Clear・フォーカス復帰、負数を取り消した後の5,000.5 msの保存・別起動、診断と復旧、先行と全バイト一致したSGP、標準160件と比較159件のCTestを照合した。[Message WindowとClock Time警告](../development/macos-juce-retirement-message-clock-2026-12-03.md)

候補 `d9bbe064…` でStylePlayerとEdit Variation SeedをAppKit所有にした。タイトルドラッグとAbout、日英の入力警告と別起動、48 kHzの試聴、生成SGPとSeedの先行一致、診断と初回復旧、標準160件と比較159件のCTestを照合した。標準のリンク入力には `juce_graphics` の2オブジェクトと `juce_gui_basics` の5オブジェクトが残る。[StylePlayerとEdit Variation Seed](../development/macos-juce-retirement-styleplayer-seed-window-2026-12-03.md)

候補 `59ad9ff8…` でWave Part追加をAppKitとReskiaに移した。日英のPChannel入力・スピン・取消し、初回復旧、PChannel 10の履歴と別起動、48 kHzの再演奏と先行一致のSGP・範囲WAV、標準160件と比較159件のCTestを照合した。[Wave Part追加](../development/macos-juce-retirement-wave-add-part-2026-12-03.md)

候補 `bf569c2e…` でEdit GUIDとAdd/Remove Container FilesをAppKit所有にした。日英の確定・取消し、ToolGraphとProjectの参照更新・別起動、Containerの所属・共用入口、診断・初回復旧、先行と一致したCOP、標準160件と比較159件のCTestを照合した。[Edit GUIDとContainer Files](../development/macos-juce-retirement-guid-container-files-2026-12-03.md)

候補 `b7fdf896…` でDLS InstrumentとSecondary試聴設定をAppKit所有にした。Tone 12の保存・別起動と範囲WAV、48 kHzのDLS再演奏とStop、Secondaryの境界・準備時間、日英の診断と初回復旧、標準160件と比較159件のCTestを照合した。[DLS InstrumentとSecondary試聴設定](../development/macos-juce-retirement-dls-secondary-window-2026-12-03.md)

候補 `57924a16…` で通常のWave Propertiesと空表示をAppKit／Reskiaへ移した。日英の取消し、25 tickの保存・Undo／Redoと別起動、先行と一致するSGP・WAV、48 kHzの再演奏・Stop、診断・初回復旧、標準160件と比較159件のCTestを照合した。[Wave Properties](../development/macos-juce-retirement-wave-properties-window-2026-12-03.md)

候補 `e1998a96…` で内蔵Pattern TrackのPatternタブの名前・拍子をAppKit／Reskiaへ移した。日英のTabと取消し、日本語IMEと別起動、診断・初回復旧、名前のみのRIFF変更、先行一致の範囲WAVと48 kHzの再演奏・Stop、標準160件と比較159件のCTestを照合した。[Patternタブ](../development/macos-juce-retirement-pattern-track-body-2026-12-03.md)

候補 `8104c50b…` と `6f828a2b…` で内蔵Pattern TrackのPartタブのPChannel、反転範囲、Part名とPChannel名をAppKit／Reskiaへ移した。日英の取消し、無効状態、スピン、Tab、別起動、初回復旧と先行と一致する保存SGPを照合した。独立RIFF検査でPartRefとProjectの保存先を確認し、両候補の標準160件と比較159件のCTestを確認した。[Partタブの入力欄](../development/macos-juce-retirement-pattern-part-fields-2026-12-03.md)

候補 `d158b28b…` で内蔵Pattern TrackのTrack Group AssignmentとFlagsの枠・説明、Groupの欄と一覧を移した。日英のEscとReturn、グループ2とEnable Playオフの保存・別起動、初回サーフェス失敗後の復旧、RIFFの独立検査、標準160件と比較159件のCTestを照合した。[Track GroupとFlags](../development/macos-juce-retirement-pattern-track-groups-2026-12-03.md)

候補 `338976d9…` でVar Switch PointのVariations枠・説明と共用Properties行のラベル・選択欄を移し、混合チェックの灰色を復元した。日英の画素、診断と初回復旧、複数マーカー・PBendの履歴と保存・別起動、先行と一致するSGPと範囲WAV、48 kHzの再演奏と即時停止、標準160件と比較159件のCTestを照合した。[混合チェックと共用Properties行](../development/macos-juce-retirement-property-mixed-check-2026-12-03.md)

候補 `8dd5c720…` と `71694a54…` でMarker・Tempo・Time Signatureの時刻と数値の入力と、Time Signatureの拍子ボタンを移した。日英の取消し、スピン、Tab、空小節、ダイアログからのフォーカス復帰と別起動を検証した。独立RIFF検査と先行一致の範囲WAV、48 kHzのTempo再演奏、診断、初回復旧、両候補の標準160件と比較159件のCTestを照合した。[時刻欄と拍子ボタン](../development/macos-juce-retirement-property-timing-2026-12-03.md)

候補 `36cc2909…` でSequence Track PropertiesのPartタブの読取り欄・Extra Barsの枠と値を移した。日英の取消しとフォーカス復帰、Extension 3の履歴・保存・別起動、診断と初回復旧、独立RIFF検査、標準160件と比較159件のCTestを照合した。[SequenceのPartタブ](../development/macos-juce-retirement-sequence-part-properties-2026-12-03.md)

候補 `2192b6ed…` で外部Style参照のMeasureとラベルを移した。日英の一覧の取消し、Measure 2への確定とスピン、初回復旧、診断、履歴と別起動、独立RIFF検査を照合した。先行一致のSGP・範囲WAV、48 kHzの再演奏と停止、標準160件と比較159件のCTestを確認した。[外部Style参照のProperties](../development/macos-juce-retirement-style-reference-properties-2026-12-03.md)

候補 `ded8bc52…` でScript PropertiesのName、Languageの見出しと読み込み設定、Chordmap参照の見出しを移した。日英のScript名・フラグ・Languageの保存と別起動、Chordmapの空一覧、診断と初回復旧を照合した。独立RIFF検査、先行一致のSPPと範囲WAV、48 kHzでのScript配送、標準160件と比較159件のCTestを確認した。[ScriptとChordmap参照](../development/macos-juce-retirement-script-chordmap-properties-2026-12-03.md)

候補 `f45aca8b…` と `ac290e74…` で共用Properties行の比較用コンボを外し、読取り欄をAppKitへ移した。日英のPBend・Project、ParameterのStart Mode、先行一致の保存、診断と復旧を照合した。通常操作で残るJUCE描画を確認し、署名候補と `__TEXT,__text` が一致したリンクマップから `juce_graphics` 18・`juce_gui_basics` 5の入力を確認した。描画専用31オブジェクトのJUCEヘッダー依存は0件。段階6ではアプリ本体の描画呼出しとpeerの退役を引き継ぐ。[共用行とリンク監査](../development/macos-juce-retirement-property-row-audit-2026-12-03.md)

候補 `845984b3…` で共用行の通常入力をAppKitへ接続した。`Curve Proof.sgp` のPBendで日英の下書き、PChannel 2への確定、履歴と別起動を確認した。独立RIFF検査、先行と一致する保存・範囲WAV、48 kHzのCore Audio callbackの自然終了、標準160件と比較159件のCTestを照合した。[共用行の通常入力](../development/macos-juce-retirement-property-editable-rows-2026-12-03.md)

候補 `414c9475…` でPropertiesの案内文をReskia背景へ移した。Muteの2行の案内、InfoとMuteの往復、日英の画面と専用PNG、初回失敗からの復旧、素材の無変更と標準160件・比較159件のCTestを照合した。[共通の案内文](../development/macos-juce-retirement-property-notice-2026-12-03.md)

候補 `155c48a5…` でCurve(s)とResetの共用パネルを移した。`Curve Proof.sgp` の日英のPBendで開始値250とReset値322、取消し・履歴と別起動、初回復旧、先行一致のSGPと範囲WAV、48 kHzでの自然終了、標準160件と比較159件のCTestを確認した。同じPBendの通常操作からラベルとテキスト欄の旧描画が消えた。[Curve(s)とResetの数値欄](../development/macos-juce-retirement-curve-properties-2026-12-03.md)

候補 `24c7071e…` でSequenceとPatternの音符欄を移した。`Curve Proof.sgp` で日英のC♯・Velocity 96の確定、取消しとTab、履歴、別起動、診断・復旧を照合した。先行一致のSGP、独立RIFF検査、範囲WAV、48 kHzでの自然終了、標準160件と比較159件のCTestを確認した。`Single.sgp` のNote(s)、Variations/Flags、Curve(s)・Reset・Variationsも照合した。[SequenceとPatternの音符Properties](../development/macos-juce-retirement-note-properties-2026-12-03.md)

候補 `cd6e967b…` でBandのPChannelタブを移した。日英のPan L12とVolume 93、取消し、履歴と別起動、初回復旧、診断、独立RIFF検査、先行一致の保存と範囲WAV、48 kHzでの自然終了、標準160件と比較159件のCTestを確認した。[BandのPChannel Properties](../development/macos-juce-retirement-band-pchannel-properties-2026-12-03.md)

候補 `ddbd4224…` でGroove LevelとParameter Objectを移した。日英のGroove Level 81・範囲1の確定・復元、Echo1・PChannel 11の表示、診断と初回復旧、先行一致のSGP・範囲WAVと48 kHzでの自然終了を確認した。[Groove LevelとParameter Object](../development/macos-juce-retirement-groove-parameter-object-2026-12-03.md)

候補 `36431285…` でBandsイベント・PartのBand操作・Band DesignerのPChannel行のメニューを移した。日英の通常表示、取消しとPropertiesへの遷移、診断・初回復旧を同一素材のハッシュで照合した。[Bandの3メニュー](../development/macos-juce-retirement-band-context-menus-2026-12-03.md)

候補 `8b0b91a0…` で時刻行の共用セルメニューを移した。横のGroove、Tempo、拍子で取消しとPropertiesへの遷移、日英の診断・初回復旧を照合した。[時刻行のセルメニュー](../development/macos-juce-retirement-timed-track-context-menus-2026-12-03.md)

候補 `ac255198…` でPropertiesとTimelineの楽器メニューを移した。日英・両入口のOrganサブメニューの取消し、Organ 2の確定・履歴と別起動、診断・初回復旧、独立RIFF検査と先行一致のSGP・WAV、48 kHzでの自然終了を照合した。[Bandの楽器メニュー](../development/macos-juce-retirement-band-instrument-menu-2026-12-03.md)

候補 `2a8e6928…` でDLS InstrumentのRegionとToolGraphのPChannel Group・Tool列のコンテキストメニューを移した。日英のメニューからPropertiesとPChannel編集を開き、取消し、診断と初回復旧、素材の無変更を照合した。[DLSとToolGraphのコンテキストメニュー](../development/macos-juce-retirement-dls-toolgraph-context-menus-2026-12-03.md)

候補 `1e3e4c9d…` でProject Treeのドラッグ終了像をAppKit一時パネルへ移し、終了用のJUCE peerとアニメーションを外した。日英のEscと対象外解放、初回復旧、フォルダー操作、浮動TreeからのWave配置・履歴と別起動を確認した。終了像の座標・透明度と先行一致のSGP・範囲WAVを照合した。[Project Treeのドラッグ終了窓](../development/macos-juce-retirement-tree-drag-dismissal-2026-12-03.md)

候補 `47564697…` でAudioPathセルとScript変数・ルーチンのコンテキストメニューを移した。日英のInsert Send・Set Variableの取消し、ルーチンでのCount更新と48 kHzの発音、診断・初回復旧、Project一式の無変更を照合した。[AudioPathとScriptのコンテキストメニュー](../development/macos-juce-retirement-audiopath-script-context-menus-2026-12-03.md)

候補 `e20a39d4…` で横TimelineのSegment Trigger、Mute、Wave LayerとSequence CCのメニューを移した。PBendとTriggerのProperties、Muteの無効値・先行一致の再割当・別起動、Wave Layerの追加と履歴、診断と初回復旧を照合した。[横Timelineのセルメニュー](../development/macos-juce-retirement-timeline-cell-menus-2026-12-03.md)

候補 `0737e2a7…` でChordセルの親メニューとKeep Constantを移した。日英のサブメニュー、子と親のEsc、Functionalityのチェック、Hide from Chord Rhythmの履歴・保存・別起動、画面PNG・初回復旧と先行一致のSGPを照合した。[Chordセルのメニュー](../development/macos-juce-retirement-chord-cell-menu-2026-12-03.md)

候補 `09a0686b…` でWAV収録ツールバーの音源選択と取消しをReskia面へ移した。日英でAutomaticからMix Outputへ切り替え、48 kHzの収録中にメニューから取り消した。診断・初回復旧、出力先の空と素材の無変更を照合した。[WAV収録の音源メニュー](../development/macos-juce-retirement-wav-capture-menu-2026-12-03.md)

候補 `46b65775…` で共用Reskiaメニューの項目幅計算もReskiaに移した。Chord・WAV収録・Bandで英語2×のAX座標と専用PNGが変更前後で一致した。日本語1×の初回復旧、Chord・Bandの先行一致の保存と別起動、48 kHzのWAV収録取消しを再試験した。[共用メニューの文字幅](../development/macos-juce-retirement-reskia-menu-layout-2026-12-03.md)

候補 `f60e2951…` でScriptの変数・ルーチンのメニューをAppKit所有にし、標準の両入口からJUCEポップアップを外した。日英で非活性パネルと親窓内のView、マウスとキー、診断・初回復旧、Count更新と48 kHzの発音、Project一式の無変更を照合した。[ScriptのAppKitメニュー](../development/macos-juce-retirement-script-appkit-context-menu-2026-12-03.md)

候補 `8cf881d9…` でToolGraphのツール列をAppKitパネルに移した。日英で無効項目、Propertiesと取消し、Move Laterの同一保存とUndo、診断と初回復旧、共用化したScriptのルーチン実行を照合した。[ToolGraphのAppKitメニュー](../development/macos-juce-retirement-toolgraph-appkit-context-menu-2026-12-03.md)

候補 `3f66176f…` でAudioPathセルのメニューをAppKitパネルに移した。Effectの9 pt区切り、キーと無効項目、Insert Sendの確定前の取消し、診断・初回復旧と素材の無変更を照合した。[AudioPathのAppKitメニュー](../development/macos-juce-retirement-audiopath-appkit-context-menu-2026-12-03.md)

段階6aのクリーン候補 `e6d7bb13…` で標準160件、署名済み展開実行ファイルと再リンクの `__TEXT,__text` の一致を確認した。`juce_graphics` 18、`juce_gui_basics` 5、GUI付きプラグインホスト0、描画専用31オブジェクトのJUCEヘッダー0件を記録した。[クリーン構成とリンク監査](../development/macos-juce-retirement-stage6a-clean-audit-2026-12-03.md)

段階6bの代表候補 `4ed73138…` でBookmarkの名前入力から専用JUCE peerとモーダル管理を外した。日英のTab・Esc、IME、初回復旧、Add Bookmarkへの復帰、先行一致の英語Project、日英の保存と別起動を照合した。[BookmarkのAppKitシート](../development/macos-juce-retirement-bookmark-appkit-sheet-2026-12-03.md)

候補 `5ed5179e…` でDLS RegionとToolGraphのPChannel GroupをAppKit所有にした。日英の無効項目、区切り、Propertiesとグループ編集、Esc、初回復旧を照合した。英語2×の専用PNGは両メニューとも先行と一致した。[DLSとToolGraphのAppKitメニュー](../development/macos-juce-retirement-dls-toolgraph-appkit-context-menu-2026-12-03.md)

候補 `351a0f39…` でNew ProjectをAppKitシートにした。日英の取消し、IME、空欄警告、作成・保存と別起動、Bookmarkの回帰を照合した。[New ProjectのAppKitシート](../development/macos-juce-retirement-new-project-appkit-sheet-2026-12-03.md)

候補 `24888b3e…` でWAV収録のメニューをAppKit所有にした。日英の音源切替、選べない見出しとチェック、初回復旧、先行一致の専用PNG、48 kHz収録の取消しと出力先が空であることを照合した。[WAV収録のAppKitメニュー](../development/macos-juce-retirement-wav-capture-appkit-context-menu-2026-12-03.md)

候補 `4adab9c6…` でTreeとMotifの改名、Compose ChordsのSeed入力をAppKitシートへ移した。日英の事前選択・取消しと初回復旧、英語の範囲外警告、先行一致の英語STP・SGPと別起動を確認した。[Mainの単一欄シート](../development/macos-juce-retirement-main-text-entry-appkit-sheets-2026-12-03.md)

候補 `4c3e791a…` でMotif LengthとScript Content Identifierの専用peerを外した。日英の事前選択・キー・初回復旧、長さの数値制限、識別子の重複警告・履歴、先行一致のSTP・SPPと別起動を確認した。[文書の単一欄シート](../development/macos-juce-retirement-document-entry-appkit-sheets-2026-12-03.md)

候補 `a34db663…` でExport Audioの範囲入力を共用AppKitシートへ移した。日英で範囲、Tab、取消し、無効入力、初回復旧、保存先を照合した。両言語で出力WAVが独立のオフライン出力と先行候補に一致した。共用化後のBookmarkの取消しも確認した。[Export Audioの範囲入力](../development/macos-juce-retirement-export-audio-appkit-sheet-2026-12-03.md)

候補 `35d8e257…` でScript Variable、Wave Streaming、DLS Audition Target、Project内選択とTool Propertiesを共用AppKitシートに移した。初期確定ボタン、日英のTab・取消し・診断、初回復旧、保存・別起動と先行一致のWVP・TGPを照合した。TransitionのBridge経由の切替を48 kHzのCore Audioで確認した。[型付き選択フォーム](../development/macos-juce-retirement-typed-choice-appkit-sheets-2026-12-03.md)

候補 `b6621962…` でContainer ReferenceとAudioPathの入力・Buses・Insert New Effectを共用AppKitシートに移し、`NativeEntryDialog` を削除した。移動後のAX座標、警告、日英の復旧、履歴、保存と別起動、先行一致のCOPと生成GUIDを除くAUPを照合した。同じ候補でChordのAppKit親子メニューを日英の入力と初回復旧、配置と画素差、先行一致のSGPで受け入れた。[シートと親子メニュー](../development/macos-juce-retirement-sheet-menu-ax-2026-12-03.md)

候補 `59624051…` でEdit GUIDとEdit Variation Seedを浮動PropertiesのAppKitシートに移した。日英のキー・診断・初回復旧、ToolGraphのGUIDとProject参照の更新・履歴・別起動、範囲外の警告からの復帰、先行一致のSeed保存SGPを照合した。[GUIDとSeed](../development/macos-juce-retirement-guid-style-seed-appkit-sheets-2026-12-03.md)

候補 `b3d73e53…` でWave配置とParameter行の親子メニューをAppKitへ移した。日英のSnap To・取消し・初回復旧、履歴、先行一致のSGP、48 kHzのCore Audioと範囲WAVを確認した。候補 `66794b2a…` でProject Treeへ展開し、ドックと浮動のSort Tree・Import、Shift＋F10からの改名、先行一致の保存・別起動、日本語の初回復旧を照合した。[Wave・Parameter・Project Tree](../development/macos-juce-retirement-wave-parameter-tree-appkit-menus-2026-12-03.md)

候補 `c6b9639e…` で縦TimelineのWave Variations・CC・時間ルーラーをAppKitへ移し、表示、操作、先行一致の保存・別起動を確認した。DLS Wave GUIDも保存・別起動で一致した。同候補の再リンクで実行コードを照合し、`juce_graphics` 18、`juce_gui_basics` 5、描画専用ターゲットのJUCEヘッダー0件を確認した。[縦TimelineとDLS Wave](../development/macos-juce-retirement-vertical-menus-dls-guid-2026-12-03.md)

候補 `78aaec16…` でTree分割線とトラック選択のカーソル画像をAppKitに直接渡した。1×・2×で先行と同じ画素範囲とホットスポット、通常矢印への復帰、Tree幅の往復とトラック選択を確認した。[AppKitカーソル](../development/macos-juce-retirement-static-appkit-cursors-2026-12-03.md)

候補 `21cdac20…` で縦横Sequenceの親子メニューとノート・Waveループ端のカーソルをAppKitへ移した。Snap To、PasteのMerge／Overwrite、終端外からの挿入、履歴と先行一致のSGP／WAV、48 kHzの再演奏を確認した。Treeドラッグ中の手は候補 `18c009ab…` で先行と同じ1×・2×の画素範囲・ホットスポットになった。[Sequenceとカーソル](../development/macos-juce-retirement-sequence-menus-and-cursors-2026-12-03.md)

候補 `6be6453b…` で独立Pattern／MotifのPiano RollとWave ToolsのメニューをAppKitへ移した。日英・診断・初回復旧と、先行一致のPattern挿入STP、WaveのCopy・Deleteと保存WVPを確認した。[PatternとWave Tools](../development/macos-juce-retirement-pattern-wave-appkit-menus-2026-12-03.md)

候補 `18c009ab…` でStylePlayerのモーダル窓からJUCE peerを外した。タイトルドラッグ、日英の入力、Tab、Aboutからの復帰、初回復旧、先行とGUID以外が一致した生成・保存、Recomposeの別起動と48 kHzの再演奏を確認した。再リンクの実行コードは展開候補と一致し、`juce_graphics` 18入力、`juce_gui_basics` 5入力、描画用33オブジェクトのJUCEヘッダー0件を記録した。[StylePlayerとリンク監査](../development/macos-juce-retirement-styleplayer-modal-2026-12-03.md)

候補 `a60253b9…` でStyleのPatterns／Motifs一覧とVariation ChoicesのメニューをAppKitへ移した。Pattern Aの複製、Variationの状態切替・行コピー・IMA、先行一致の保存STP／SGP、別起動を照合した。[Style一覧とVariation Choices](../development/macos-juce-retirement-style-list-variation-appkit-menus-2026-12-03.md)

候補 `175afab1…` でChordMapのChord Path・SignpostとBandのPChannel表をAppKitへ移した。ChordMapのEnd Signpostと貼り付け、独立BandのPChannel削除、埋め込みBandでの取消し、先行一致のCDP／BNPと別起動を確認した。[ChordMapとBand](../development/macos-juce-retirement-chordmap-band-appkit-menus-2026-12-03.md)

候補 `cbdd0871…` で縦横Timelineの時刻セルメニューをAppKitへ移した。横のTempo／TimeSig／Lyric／GrooveとPropertiesを照合した。縦のTempo 120と4/4の挿入は、独立RIFF比較、先行一致の保存SGPとProjectの別起動からの範囲WAVで確認した。[時刻セルの受入](../development/macos-juce-retirement-timed-appkit-cell-menus-2026-12-03.md)

候補 `1884d1a4…` でMarkerの範囲操作とScript Track／Segment Triggerの親子メニューをAppKitへ移した。日英1×／2×、段階的なEsc、初回復旧、MarkerのBeats、Script TrackのMerge、Segment Triggerの削除の履歴・保存を確認した。先行と同じSGPと、別起動で192,000フレームの範囲WAVそれぞれを照合した。[Marker・Script・Segment Trigger](../development/macos-juce-retirement-marker-reference-appkit-menus-2026-12-03.md)

候補 `168b29db…` でScript Message WindowのJUCE peerを外した。英語2×と日本語1×で診断・上下の行・選択・Clear・⌘Wとフォーカス復帰、初回描画失敗と倍率往復の復旧、描画枠のリサイズを確認した。実行操作の48 kHz Core Audioに欠落はなく、再リンクの実行コードは展開候補と一致した。標準160件と比較159件のCTestが通過した。[Script Message Windowとリンク監査](../development/macos-juce-retirement-script-message-appkit-window-2026-12-03.md)

候補 `7ddc339c…` で内蔵Patternのロール・Variation・CC・Switch PointとSequence CCのメニューをAppKitへ移した。先行と同じ保存SGP、範囲WAV、初回復旧と診断、別起動の48 kHz再生・停止と標準160件／比較159件のCTestを確認した。[内蔵PatternとSequence CC](../development/macos-juce-retirement-timeline-pattern-cc-appkit-menus-2026-12-03.md)

候補 `24f27f27…` でTimelineのBand・Mute・Wave LayerのメニューをAppKitへ移した。英語2×／日本語1×のBand PropertiesとPart、Wave Layerの診断と初回復旧・挿入・履歴、Muteセルからの取消し・宛先6の確定・履歴と別起動を確認した。Wave LayerとMuteの編集SGPは先行と一致した。[Band・Mute・Wave Layer](../development/macos-juce-retirement-timeline-band-mute-layer-appkit-menus-2026-12-03.md)

候補 `21e1eaa5…` でMuteのRemap PChannel窓からJUCE peerを外した。日英、数値とスピン、先行と同じ窓位置、初回復旧と診断、タイトルバーからの閉鎖、先行と同じSGP・範囲WAV、48 kHzのCore Audioと別起動を照合した。一台で倍率を切り替えた操作に続き、障害注入での復旧を追試する。[Mute割当窓とリンク監査](../development/macos-juce-retirement-mute-remap-appkit-window-2026-12-03.md)

候補 `74356ba7…` でTimelineとPropertiesの音色メニューをAppKitへ移した。日英1×／2×でOrgan 2を確定・保存し、初回復旧、別起動、先行と同じSGP・WAV、48 kHzでの再演奏を照合した。縦Timeline、ドラムセット、Other DLSは後続の候補で履歴・保存・別起動と範囲WAVを照合した。[音色メニューの候補と受入](../development/macos-juce-retirement-band-instrument-appkit-menu-2026-12-03.md)

候補 `317fe873…` のStandard・Transportツールバーと4,224 tickのMarkerで、ドラッグ保持中と閉鎖後のカーソルを英語1×／2×で採った。差分矩形・画素数・ホットスポットは先行と同じで、Esc後と再ドック後に矢印へ戻り、Projectのファイルは一致した。[カーソルと動作の照合](../development/macos-juce-retirement-sequence-menus-and-cursors-2026-12-03.md#ツールバーとmarkerのドラッグ)

候補 `fe3e72c7…` で主窓内のドロップダウンをAppKitへ移した。日英、ホバーと矢印の見出し切替、⌘E、Fileのシステムパネル、Viewの3階層、子窓の復元、Help・Message Window・Chordmap、メニュー行とViewの初回障害からの復旧を確認した。標準160件／比較159件のCTestが通過し、展開実行ファイルから旧ポップアップ実装のシンボルが外れた。[主窓内メニューの受入と監査](../development/macos-juce-retirement-main-appkit-menu-owner-2026-12-03.md)

候補 `0ddb1a63…` でOutput Statusの改名窓からJUCE peerを外した。PChannel 5で英語2×の右クリック・F2・TabとSpace、日本語1×の初回復旧・Kotoeriの取消しと2段階のReturn、元のフォーカス、別起動の名前を照合した。標準160件／比較159件のCTestが通過した。[Output Statusの改名窓](../development/macos-juce-retirement-output-rename-2026-12-03.md#改名窓のjuce-peerを撤去)

候補 `947f7885…` でPChannel一覧とCreate New File(s)からJUCE peerを外した。ToolGraph・Band・Muteの複数選択と保存・別起動、日英の新規文書の作成・保存、Project名の引き渡しを照合した。共用モーダルでMuteの1×への切替時の障害復旧と、親窓の入力の遮断、StylePlayerのAboutとタイトルドラッグを確認した。再リンク監査の描画用37オブジェクトにJUCEヘッダーは0件、標準のリンクに `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[PChannel・新規ファイルの受入と監査](../development/macos-juce-retirement-pchannel-new-file-appkit-windows-2026-12-03.md)

同じ候補 `947f7885…` でSignPostの挿入とChordMap参照の削除をメニューから実行し、日英の履歴・保存と別起動、先行と同じSGP・範囲WAVを照合した。[SignPostとChordMap参照](../development/macos-juce-retirement-timed-appkit-cell-menus-2026-12-03.md#signpostとchordmap参照の追試)

候補 `b8363396…` でScriptとSegment Triggerの無効な時刻欄の枠をReskiaへ移した。英語2×の各5欄が先行と画素一致し、日本語1×の初回復旧と同一画面の倍率往復を確認した。`TimedEventDialogs.cpp` のJUCE Graphics直接参照が外れた。[無効な時刻欄の受入](../development/macos-juce-retirement-disabled-timed-fields-2026-12-03.md)

候補 `0b4dfe09…` で横Segmentの旧JUCE描画とPatternのリピート背景を比較構成に分離した。横Pattern・CCの編集と保存・別起動、縦のBand操作メニューとTempoの保存、48 kHzの再生・停止を照合した。内蔵PatternとCCの範囲WAVは先行と全バイト一致した。JUCE Graphicsのシンボル行は1,010から893に減り、`PatternRoll.cpp` の直接参照が外れた。[横Timelineの比較描画と縦Bandの受入](../development/macos-juce-retirement-timeline-comparison-paint-2026-12-03.md)

候補 `060a5d12…` でProject Treeの行を保持するAppKitパネルを終了像にも使い、透明JUCE画像と一時peerを外した。日英のEscと解放、初回復旧、フォルダー移動と複製、浮動TreeからのWave配置と履歴・保存・別起動を照合した。アプリ側オブジェクトの `ComponentPeer` 直接参照は0件になった。同候補でScript／Triggerの時刻欄をAppKit入力へ移し、負のTick、Tab・Shift+Tab、スピンと履歴、先行と全バイト一致した保存SGPを両入口で確認した。[Treeの保持と終了像](../development/macos-juce-retirement-project-tree-appkit-row-window-2026-12-04.md) · [時刻欄の受入](../development/macos-juce-retirement-timed-position-input-2026-12-04.md)

候補 `83f39b37…` でAdd New CC TrackのJUCE peerを外した。日英の一覧、RPN／NRPN、無効値・スピン・Tab、確定・取消し、診断と障害復旧、先行と全バイト一致した保存SGP・範囲WAV、別起動の48 kHz再演奏とStopを照合した。[Sequence Controllerの独立窓](../development/macos-juce-retirement-sequence-controller-appkit-window-2026-12-04.md)

同候補でScript／Triggerのラベルとグループ枠をReskiaに移し、保存したBoundaryを別起動で照合した。候補 `cbbd2d23…` で編集中以外の時刻値をReskiaで描き、文字とフォーカス枠を調整した。両入口の保存SGP・範囲WAVは先行と全バイト一致し、48 kHzの再生と停止を照合した。[時刻欄・ラベル・境界](../development/macos-juce-retirement-timed-position-input-2026-12-04.md)

候補 `d9c55119…` でChoose DLS InstrumentからJUCE peerを外した。長い一覧、Bank／Patch、空のCollection、日英の表示、マウスとキー、診断と初回復旧を確認した。Other DLSの割当、履歴、保存・別起動を照合し、保存BNPが先行と一致した。[DLS楽器選択の独立窓](../development/macos-juce-retirement-dls-instrument-appkit-window-2026-12-04.md)

候補 `4a2ae791…` で空のDLS Instrumentと、Compose Chordsの参照欠落・不一致の警告からJUCE peerを外した。日英の表示、クリック・キーとフォーカス復帰、初回復旧、倍率変更時の直前フレーム保持と再表示を確認した。標準160件と比較構成159件のCTestが通過した。[DLS DesignerとSignpost TrackのAppKit警告窓](../development/macos-juce-retirement-application-warning-appkit-window-2026-12-04.md)

候補 `c8ba20a6…` でAlternate TempoとMIDI収録開始設定からJUCE peerを外した。日英の入力と初回復旧、再表示・設定保存と別起動、48 kHzの再生、リードインと小節1からの先行一致のSMFを照合した。同候補でVariationの旧描画を比較構成に分け、内蔵Pattern・独立Motif・Waveの表示一致と操作を確認した。`StyleEditor.cpp` のJUCE Graphics直接参照が外れた。[TransportのAppKitモーダルとVariationの再試験](../development/macos-juce-retirement-transport-appkit-forms-2026-12-04.md)

候補 `8c123f07…` でPropertiesの数値スピンとSeed Variationsのボタンを標準のReskia描画へ揃えた。無効状態、Seedの保存と別起動、Segment Loopのスピンと履歴、先行一致のSGP・範囲WAVを確認した。`ProducerProperties.cpp` のGraphics直接参照が外れた。[PropertiesのスピンとSeed](../development/macos-juce-retirement-properties-spin-seed-2026-12-04.md)

候補 `f0f4386c…` でFileOutput警告からJUCE peerを外し、診断PNGの先行一致、長文スクロール、倍率変更時の復旧、解除後の48 kHz再収録を照合した。縦表示中に横の操作面を隠し、横・縦の往復中の音声と操作部のAXを確認した。`Timeline.cpp` のJUCE Graphics直接参照が外れた。[FileOutputとTimelineの検証](../development/macos-juce-retirement-file-output-appkit-window-2026-12-04.md)

候補 `b598f6d2…` でプロジェクトの保存確認をAppKitへ移し、日英の確定・取消し、別起動、診断PNGの画素一致を照合した。Project Treeの描画をReskiaに固定し、ドック・浮動と初回復旧を確認した。標準の `Main.cpp` からJUCE Graphicsの直接参照が外れ、アプリ側では `LegacyPaint.cpp` と `ProducerLook.cpp` に残る。[保存確認とProject Treeの検証](../development/macos-juce-retirement-save-confirmation-appkit-window-2026-12-04.md)

同じ候補で他の製品試験を停止して横・縦Timelineを再計測した。8試行すべてでスクロール24回とズーム14回が反映され、48 kHz再生の欠落は0件。入力から画面反映までのp95の差が残り、更新要求から画面表示までの区間を引き継ぐ。[試行順を入れ替えた再計測](../development/macos-juce-retirement-timeline-idle-timing-2026-12-03.md#他の製品試験を停止した状態での8試行)

候補 `e3e2f77e…` でAdd Wave Part(s)のJUCE peerを外した。英語2×と日本語設定1×で空欄、スピン、Tab、追加後の候補値、初回復旧を照合した。先行一致のSGP・範囲WAVと別起動の48 kHz再生を確認した。`WarningDialogWindow` は比較構成に分離した。[Wave Part追加の独立窓](../development/macos-juce-retirement-wave-part-appkit-window-2026-12-04.md)

候補 `69bfa5ba…` でTimelineの全体更新要求と画面フレームを照合した。入力間隔を越えた横ズーム1回を、次のズーム処理が始まる前の表示フレームへ対応づけた。横・縦とも候補のズームは各14件、48 kHz再生の欠落は0件。入力から処理開始までと描画後の待ちを引き継ぐ。[更新要求と画面フレームの計測](../development/macos-juce-retirement-timeline-idle-timing-2026-12-03.md#更新要求から描画と画面反映まで)

候補 `0fae8577…` でAdd New TracksのJUCE peerを外した。範囲の伸縮、Tab、日英の初回・倍率変更からの復旧、既存Timelineと新規Segmentの入口を照合した。英語2×の一覧の画素、保存SGPと範囲WAVは先行と一致し、別起動の48 kHz再演奏とStopを確認した。[トラック追加の独立窓](../development/macos-juce-retirement-segment-tracks-appkit-window-2026-12-04.md)

候補 `d1a4adb2…` にAppKitのイベント受信時刻を記録する診断を追加した。横縦各2試行で操作が反映され、48 kHz再生の欠落は0件。ズームで入力受信から処理開始までと、描画後の画面反映までの両区間に待ちを計測した。[入力受信と画面反映の区間](../development/macos-juce-retirement-timeline-idle-timing-2026-12-03.md#appkitが入力を受けてからの時間)

候補 `6739168c…` でAdd ParameterのJUCE peerを外した。日英、3欄とDMOs／Toolsの連動、障害復旧、Velocity GainとEcho Feedbackの履歴・保存と別起動、先行一致の範囲WAVを照合した。候補 `d0f6ee32…` で初期フォーカスと無効欄を先行と画素で照合した。[Add Parameterの独立窓](../development/macos-juce-retirement-add-parameter-appkit-window-2026-12-04.md)

候補 `d2ba60ba…` で横Timeline下端のズームのポインター入力とAXをAppKitへ移した。同じ下端ボタンの4試行でズーム14回とスクロール24回が反映され、48 kHz再生の欠落は0件だった。入力から画面反映のズームp95は先行111–116 ms、候補90–101 msだった。Workspaceツールバーの共用ズームを引き継ぐ。[横Timeline下端のズーム](../development/macos-juce-retirement-timeline-footer-input-2026-12-04.md)

候補 `5342e885…` でWorkspaceツールバーのズーム入力をAppKitに移した。ドックと浮動、横・縦Timelineと独立Wave・DLS Wave Poolで照合した。8試行のズーム画面反映p95は横147–173 msから108–109 ms、縦120–121 msから81–93 msに短縮した。全操作が反映され、48 kHz再生の欠落は0件だった。[Workspaceツールバーのズーム](../development/macos-juce-retirement-workspace-zoom-input-2026-12-04.md)

候補 `82b24a52…` で内蔵PatternのSet Pattern LengthをAppKitへ移した。日英の入力範囲とフォーカス復帰、初回・倍率変更の復旧、17小節の保存・別起動、先行一致の範囲WAVと48 kHz再演奏を確認した。[Pattern Lengthの独立窓](../development/macos-juce-retirement-pattern-length-appkit-window-2026-12-04.md)

候補 `aa45e28f…` でSegment Length、Set Extra Bar Length、Set Part LengthのJUCE peerを外した。新規Segmentからトラック追加への進行、日英の小節・時計時刻、混在値、診断と復旧、先行一致のSGPと範囲WAV、別起動の48 kHz再演奏とStopを照合した。[SegmentとPartの長さの独立窓](../development/macos-juce-retirement-segment-length-appkit-window-2026-12-04.md)

候補 `19c83fdf…` でSegmentと内蔵Patternの拍子・グリッド設定からJUCE peerを外した。日英、11分割の直接入力、TabとEsc、先行と全画素一致の両コンボ、診断と復旧、先行一致のSGP・範囲WAVと別起動の48 kHz再演奏を照合した。[拍子とグリッド設定の独立窓](../development/macos-juce-retirement-time-signature-appkit-window-2026-12-04.md)

候補 `7a8c6390…` でMetronome OptionsのJUCE peerを外した。日英、128音一覧、無効値警告、先行と全画素一致の音符欄・一覧、診断と復旧、保存と別起動を照合した。6/8の6拍と72,000フレーム後の楽曲開始を48 kHzのミックス収録で確認した。[Metronomeの独立窓](../development/macos-juce-retirement-metronome-appkit-window-2026-12-04.md)

候補 `d852687f…` でTransition OptionsのJUCE peerを外した。日英、無効欄、一覧の確定・取消しとフォーカス、診断と復旧を照合した。同じ候補の48 kHz再生で、指定した小節境界でHostからBridgeに移り、Secondの自然終了までを確認した。[Transition Optionsの独立窓](../development/macos-juce-retirement-transition-options-appkit-window-2026-12-04.md)

候補 `df420d8c…` で作業領域の文書管理を共用し、標準の製品オブジェクトから `MultiDocumentPanel` の直接参照を外した。通常・独立AppKitビューの各8状態と日英・復旧を照合した。横・縦Timelineの8試行で各回のスクロール24回とズーム14回が反映され、48 kHzの音声欠落は0件だった。[作業領域と計時](../development/macos-juce-retirement-workspace-document-management-2026-12-04.md)

候補 `d852687f…` で作業領域のAppKit面をJUCEヘッダーに依存しない描画ターゲットへ移した。通常・独立方式の位置と寸法、Transportの再ドック、診断と復旧を照合した。横・縦8試行で全操作が反映され、48 kHzの欠落は0件だった。横ズームの一試行はp95が150.1 msで、入力受信と提示後の時間差を統合候補で追う。[作業領域のAppKit面](../development/macos-juce-retirement-workspace-appkit-surface-2026-12-04.md)

候補 `f7068092…` で標準のWorkspaceから子窓の `DocumentWindow` と `ResizableWindow` を外した。二つの表示方式で移動・リサイズ、最小化・最大化、閉じるキー操作とAX位置、日英の描画復旧を照合した。横・縦8試行で全操作が反映され、48 kHzの欠落は0件だった。縦スクロールのp95は51.3–61.9 msから69.2–72.1 msとなり、区間別の計時を統合検証に引き継ぐ。[子窓フレーム](../development/macos-juce-retirement-workspace-child-frame-2026-12-04.md)

候補 `60b92370…` でScript Routine Propertiesの独立窓からJUCE peerを外した。日英、一覧のキー操作、診断と復旧、先行と一致したSGP・範囲WAV、別起動での48 kHz再演奏を照合した。[Script Routineの独立窓](../development/macos-juce-retirement-script-routine-appkit-window-2026-12-04.md)

候補 `bffba462…` でSegment Triggerの独立窓からJUCE peerを外した。日英、Accent Motifの参照、Primary Queueと境界、診断と復旧、先行に一致したSGPと範囲WAV、別起動の48 kHz再生でのTrigger発火を確認した。[Segment Triggerの独立窓](../development/macos-juce-retirement-segment-trigger-appkit-window-2026-12-04.md)

候補 `c7d3dc80…` でAdvanced Echoの独立窓からJUCE peerを外した。8行の機器とPChannel範囲、親子の取消し、設定復元、診断と復旧を照合した。仮想Core MIDI入力2本でPChannel 17／32と33／48、別起動で48と17を48 kHzのCore Audio callbackで確認した。[Advanced Echoの独立窓](../development/macos-juce-retirement-advanced-echo-appkit-window-2026-12-04.md)

候補 `0ffe2116…` でMIDI/Performance Optionsの親フォームからJUCE peerを外し、Advanced EchoとSoundFontのシステム窓を接続した。日英、親子の下書きと取消し、声数・MIDI Thru・SoundFontの別起動、診断と復旧を確認した。48 kHz再生中のAudio欄の無効状態と復帰、仮想Core MIDI入力2本のPChannel 17／32・33／48への配送と再起動を照合した。[MIDI/Performance Optionsの親フォーム](../development/macos-juce-retirement-midi-performance-appkit-window-2026-12-04.md)

候補 `c5f0a1ac…` で標準の浮動Propertiesから `DocumentWindow` と `ResizableWindow` を外した。移動、リサイズ、閉じる操作での主窓復帰、別起動の位置と寸法、日英の時刻入力を照合した。浮動Script／Triggerの保存SGPは先行と一致し、独立フォームとClock Time警告からの復帰、診断と描画復旧も確認した。本文は埋め込みpeerを使う。[浮動Propertiesの外枠](../development/macos-juce-retirement-floating-properties-host-2026-12-04.md)

候補 `f44188c3…` でWave項目・Wave Trackの専用窓から `DialogWindow` を外した。日英、右下の移動、閉鎖と前面復帰、空の表示、診断と描画復旧を確認した。Start TickとPart名の保存SGPは先行と一致し、別起動で復元した。固定範囲WAVの一致と48 kHzの再演奏・停止を照合した。[Waveの浮動Properties](../development/macos-juce-retirement-wave-properties-host-2026-12-04.md)

候補 `72150bc4…` で標準の主窓から `TopLevelWindow` を外し、キーウィンドウの通知をAppKitへ接続した。日英、全画面の別起動、最小化・復元、未保存の終了、F1 Helpと日本語IME、初回・リサイズ障害からの復旧を確認した。二つの子窓方式と横・縦の各2回比較で可視反映と48 kHzの音声欠落を照合した。本文の埋め込みpeerと横操作の時間差を引き継ぐ。[主窓の外枠と計時](../development/macos-juce-retirement-main-window-host-2026-12-04.md)

候補 `f9448889…` でClock Timeの負数警告からJUCE peerを外し、DLS／Signpostと共用のAppKit警告窓へ移した。日英で入力への復帰、保存・別起動で5000.5 ms、先行と全画素一致の診断PNG、初回・倍率変更からの復旧を確認した。DLSとSignpostも同じ候補で再試験した。[Clock Timeの負数警告](../development/macos-juce-retirement-clock-time-appkit-warning-2026-12-04.md)

候補 `393945ba…` でEdit VelocityとQuantizeの親フォームからJUCE peerを外した。日英、数値と分割一覧、取消し・確定、Undo／Redo・別起動、診断と倍率変更の復旧を照合した。分割一覧の画素と両編集のSGP・範囲WAVが先行と一致し、48 kHzの実再生と停止を確認した。[Edit VelocityとQuantizeの独立窓](../development/macos-juce-retirement-note-batch-appkit-window-2026-12-04.md)

候補 `2274c509…` でSecondary Segment Audition OptionsからJUCE peerを外した。日英、ドックと浮動、境界と開始位置、準備時間、確定・取消し、診断と倍率変更の復旧を照合した。48 kHzで待機中の取消し、Cue AとChimeの同時再生と個別停止、再ドック後の設定を別起動で確認した。[Secondary試聴設定の独立窓](../development/macos-juce-retirement-secondary-audition-appkit-window-2026-12-04.md)

候補 `77fb9dff…` でHelpの外枠から `DocumentWindow` を外した。位置、リサイズ、F1からの表示と文書への復帰、日英の索引・検索・履歴、AppKit印刷プレビュー、診断と倍率変更の復旧を照合した。本文とナビゲーションは埋め込みpeerを使う。[Helpの外枠](../development/macos-juce-retirement-help-window-host-2026-12-04.md)

候補 `99951aa7…` で浮動ツールバーとProject Treeの外枠から `TopLevelWindow` を外した。Secondaryのリサイズ・親窓移動・別起動で先行の寸法と一致し、AppKitのキー状態に合わせたキャプション色を確認した。日英のTree・Transport・Standardの操作、初回復旧と主窓への復帰を照合した。本文は埋め込みpeerを使う。[浮動ツールバーとTreeの外枠](../development/macos-juce-retirement-floating-palette-host-2026-12-04.md)

候補 `1c3b807a…` でSettingsの外枠から `DocumentWindow` を外した。日英の4分類、Workspaceツールバーと位置の別起動復元、Audio / MIDIの親子窓、Closeによる文書復帰、診断と倍率変更時の復旧、Helpの共用配置を照合した。本文は埋め込みpeerを使う。[Settingsの外枠](../development/macos-juce-retirement-settings-window-host-2026-12-04.md)

候補 `f9e4a144…` でAdd/Remove Container Filesの外枠から `TopLevelWindow` を外した。移動と別起動を含む画素の一致、独立Container・Script Content・Segment Links、日英、診断と復旧、先行と同じ保存COP・Undo／Redoを照合した。本文とモーダルは埋め込みpeerを使う。[Container Filesの外枠](../development/macos-juce-retirement-container-files-window-host-2026-12-04.md)

候補 `f696d73a…` でプラグイン割当と汎用パラメーター窓の外枠から `DocumentWindow` を外した。日英、Open Editorへのフォーカス復帰、ParameterとBypassの別起動、診断と復旧、先行に一致する範囲WAVと48 kHz再演奏を照合した。本文は埋め込みpeerを使う。[プラグインの外枠](../development/macos-juce-retirement-plugin-window-hosts-2026-12-04.md)

候補 `a2941e0d…` でPattern Partと音符配色の外枠から `DialogWindow` を外した。日英、親子窓と配色展開の先行一致の寸法、取消し・履歴・保存と別起動、診断と復旧を照合した。Pattern編集後の範囲WAVと48 kHz再演奏、配色後のSGPは先行と一致した。本文とモーダルは埋め込みpeerを使う。[Pattern Partと配色の外枠](../development/macos-juce-retirement-pattern-colour-window-hosts-2026-12-04.md)

候補 `51263f94…` で単一ボタンの共通通知をJUCE peer不要のAppKit窓へ移した。Aboutと埋め込みToolGraphの画素、破損文書の警告の位置・寸法が先行候補と一致した。日英、文書への復帰、診断と復旧を照合した。共用AppKit外枠からも `TopLevelWindow` の直接参照を外した。[単一ボタンの共通通知](../development/macos-juce-retirement-classic-message-window-2026-12-04.md)

候補 `d38dce26…` で文書の未保存確認、参照Projectの閉鎖、実行用出力先、収録先の置換も同じAppKit窓に移した。未保存確認は英語2×の全画素と保存SGPが先行と一致し、日本語1×で初回障害から復旧してDiscardを選んだ。実行用ToolGraphのバイト一致、参照の保持と閉鎖、WAV収録の48 kHzと上書きを確認した。長いパスの警告幅は次候補で追試する。[共通確認の候補と受入](../development/macos-juce-retirement-classic-confirmation-window-2026-12-04.md)

候補 `69f629cc…` でTreeの削除確認・Revert to SavedとRemove All BookmarksもAppKitモーダルへ移した。取消し、Revert、Bookmark削除後の保存と別起動、日本語1×での復旧を照合した。長い実行用出力先と参照パスの折返しを再試験し、候補 `669d0f2e…` ではDelete ProjectとBookmarkの全画素が先行と一致した。[TreeとBookmarkの候補と受入](../development/macos-juce-retirement-project-action-confirmation-2026-12-04.md)

候補 `669d0f2e…` でDLS試聴先、Variationの行コピー、ChordMapの重複接続と内蔵Patternの削除確認をAppKitへ接続し、旧 `NativeMessageBoxBody` を撤去した。日英の試聴先の訂正・別起動、障害復旧、VariationとChordMapの入力保持、Pattern削除の履歴と別起動を確認した。[編集画面の警告](../development/macos-juce-retirement-editor-notices-2026-12-04.md)

候補 `8ca6bfdf…` で独立子窓の背景をAppKitへ移し、`Workspace.cpp` のJUCE Graphics直接参照を外した。共有と独立の窓操作、重なり、日英、倍率変更からの復旧、48 kHzの再生中のズームと停止を確認した。[独立子窓の背景](../development/macos-juce-retirement-document-background-2026-12-04.md)

候補 `8abd22ff…` でScriptの外部Source取り込み確認と、内蔵PatternのVelocity／QuantizeからJUCE peerを外した。日英のScriptの取消し・取り込み・Undo、先行と一致するSPP、内蔵Patternの入力・履歴・別起動、初回描画障害からの復旧を確認した。[Scriptと内蔵Pattern](../development/macos-juce-retirement-script-pattern-actions-2026-12-04.md)

候補 `1f66fd8b…` でSequence Part追加の窓と子文書の枠入力をAppKitへ移した。序数の使用済み判定、追加・Undo／Redo・保存・別起動、先行一致のSGP、日英と倍率変更時の復旧、共有・独立の枠ドラッグと窓操作を照合した。標準製品オブジェクトにデスクトップ窓型と `ComponentPeer` の直接参照は0件。製品は `juce_graphics` 18・`juce_gui_basics` 5オブジェクトを静的にリンクする。[操作とリンク監査](../development/macos-juce-retirement-sequence-part-workspace-input-2026-12-04.md)

同じ候補系列でStyle・Pattern・Motif・ChordMapの共用フォームから旧ラベル描画を外した。日英で入力・履歴、先行一致のSTP・CDPと別起動、ChordMapの初回障害からの復旧を確認した。独立子文書の再生中のズームと別起動したMotifの自然終了で48 kHzのCore Audioを確認し、3候補を検証資料とともに保管した。[Style系フォーム](../development/macos-juce-retirement-sequence-part-workspace-input-2026-12-04.md#style系のフォーム)

候補 `a4029e91…` でTimelineとBand音色の項目モデルを分離した。Chordの親子と保存SGP、縦WaveのVariationと日英の表示、縦CC、縦Bandとドラム音色の履歴と別起動を確認した。標準の `Timeline.cpp` と `BandInstruments.cpp` の `juce::PopupMenu` 直接参照は0件。[メニュー項目モデルの候補と監査](../development/macos-juce-retirement-timeline-menu-model-2026-12-04.md)

候補 `edb7445e…` でTreeとStyle、Pattern Roll、Band、Wave、ChordMapのコンテキストメニューも共通モデルへ移した。日英のTreeの親子・復旧、名前変更と別起動、STP・CDP・BNP・WVPの先行一致、Waveの48 kHz試聴を照合した。[Treeとエディターの候補と監査](../development/macos-juce-retirement-editor-tree-menu-model-2026-12-04.md)

候補 `9cc3420f…` で主窓内とmacOSのメニューの項目モデルを共通化し、標準から `juce::MenuBarModel` を外した。日英の主窓操作と復旧、macOSメニューの先行一致のAX、保存確認からの復帰と終了を照合した。この候補の主窓内の見出しは入力とAXにJUCEホストを使う。[主窓とmacOSメニュー](../development/macos-juce-retirement-main-menu-model-2026-12-04.md)

候補 `2ee280b7…` で共用コンボの旧JUCE一覧への切替と直接参照を標準から外した。英語2×・日本語1×のDLS候補と復旧、先行一致のDLPと別起動、Sequence ControllerのRPN保存と履歴を確認した。[共用コンボの提示](../development/macos-juce-retirement-classic-combo-popup-2026-12-04.md)

候補 `f0ac6e33…` で主窓内の見出しのポインター入力とAXをAppKitへ移した。先行と同じAXロール・矩形、直接AXPress、日英のマウス・キー、最大化した子文書メニュー、初回障害からの復旧を確認した。[主窓内の見出し](../development/macos-juce-retirement-appkit-menu-headings-2026-12-04.md)

候補 `75ac14cd…` で子文書のタイトルの移動・ダブルクリック最大化を既存のAppKit枠入力へ接続した。共有・独立で移動、サイズ変更、最大化と復元、閉鎖を確認した。日本語1×の独立ビューでは倍率変更障害からの復旧と48 kHz再生中のズームを照合した。[子文書のタイトル入力](../development/macos-juce-retirement-document-caption-2026-12-04.md)

候補 `f6389628…` でmacOSメニューへの切替と終了時の一覧の閉鎖をAppKitへ移した。先行ではmacOSのFileを開いても主窓内の一覧が残り、候補では日英とも閉じた。一覧からの終了と編集後の保存確認を再試験した。標準の `Main.cpp` に `juce::PopupMenu` 自身の直接参照は0件。[メニューの切替と閉鎖](../development/macos-juce-retirement-menu-dismissal-2026-12-04.md)

候補 `01d7f72a…` で旧JUCE文書窓のボタン生成・配置と、タイトル・リサイズ枠の描画を比較構成へ移した。共有・独立のタイトル操作、日英の診断と倍率変更からの復旧、標準と比較構成のオブジェクトを照合した。[旧窓の描画入口](../development/macos-juce-retirement-legacy-window-faces-2026-12-04.md)

候補 `086aac7c…` で浮動子文書のタイトルボタンの入力とAXをAppKitへ移した。英語2×の共有・独立で通常・ホバー・押下の画素とAX座標が先行と一致し、日英の操作・倍率障害からの復旧を確認した。共用したズームの横・縦8試行は全操作が反映され、48 kHzの欠落は0件。横ズームの画面反映p95は先行89.6–103.6 ms、候補98.5–111.2 msで、統合計測へ引き継ぐ。[浮動子文書のボタンと計時](../development/macos-juce-retirement-child-controls-2026-12-04.md)

候補 `a71ec864…` で最大化した子文書の右上3ボタンを主窓のAppKit入力・Reskia描画へ移した。共有・独立で枠外リリース、AXPress、最小化・復元・閉鎖、先行一致の画素・AX矩形、日英のメニューと復旧、48 kHzの再生・停止を確認した。標準の旧タイトルボタン生成を撤去した。[主窓の子文書ボタン](../development/macos-juce-retirement-main-child-controls-2026-12-04.md)

候補 `6af5120f…` で旧コンボ一覧の5フックを比較構成へ移し、JUCEメニューにReskia面を重ねる旧経路を撤去した。日英のDLS一覧と初回復旧、Sequence Controller、Chordの子階層の全画素、3画面の履歴・保存・別起動を照合した。標準の `ProducerLook.cpp` で `PopupMenu::Options` 自身を呼ぶ直接参照が0件になった。[旧コンボ一覧の受入](../development/macos-juce-retirement-retired-combo-style-2026-12-04.md)

候補 `6194f642…` でDLSプール内と独立WaveのInfoから7つの旧入力部品を外した。日英、読み取り専用値、Tab・確定・取消し、倍率変更と初回復旧、Undo／Redoと別起動を確認した。DLP・WVPは先行と全バイト一致し、編集前と同じPCM・形式・ループを独立に確認した。[Wave Infoの受入](../development/macos-juce-retirement-wave-info-fields-2026-12-04.md)

候補 `c2fc531f…` でProject Tree改名の標準経路から旧JUCE入力を外した。日英のドック、浮動Tree、IMEと取消し、フォーカス復帰、先行一致の保存SGPと別起動を確認した。標準の `Main.cpp` でJUCEの `TextEditor` を直接生成する参照は0件になった。[Tree改名の受入](../development/macos-juce-retirement-tree-rename-only-2026-12-04.md)

候補 `d2845768…` でPropertiesの共用行から旧テキスト部品を外した。日英のInfoと破損Version、同拍Tempo、履歴・保存・別起動、48 kHzの再生と停止を照合した。Segment・Container・ToolGraphの保存とTempo・拍子を変更したSGPが各々先行と全バイト一致した。[Properties共用行の受入](../development/macos-juce-retirement-properties-row-input-2026-12-04.md)

候補 `cebfea0e…` で最小化した文書の復元と閉鎖をAppKitへ移した。7文書でボタン上からのスクロール、枠外リリースとAXPress、日英の復旧と48 kHzのズーム・停止を確認した。同条件の5領域の色チャンネル最大差は4だった。[最小化欄の受入](../development/macos-juce-retirement-minimised-controls-2026-12-04.md)

候補 `1f1196f6…` でGrooveの3数値欄から旧JUCE入力を外した。日英の確定・取消し、履歴と別起動、初回描画障害からの復旧を確認した。先行と保存SGP・範囲WAVが全バイト一致し、48 kHzのCore Audioで自然終了した。[Groove数値入力の受入](../development/macos-juce-retirement-groove-number-input-2026-12-04.md)

候補 `694039e9…` でSegment Loopの11数値欄から旧JUCE入力を外した。日英、有限・無限、時計時刻と音楽時刻、警告からのフォーカス復帰、倍率と初回障害からの復旧を照合した。両方式の保存SGPと範囲WAVは先行と一致し、別起動した時計時刻の演奏は48 kHzで自然終了した。[Loop数値入力の受入](../development/macos-juce-retirement-loop-number-input-2026-12-04.md)

候補 `7cffbc82…` でEcho曲線の14数値欄から旧JUCE入力を外した。日英と両時刻方式、無効欄をまたぐTab、診断と初回復旧、先行一致の画面・保存SGP・範囲WAV、別起動の48 kHz再演奏を照合した。[Echo曲線の数値入力](../development/macos-juce-retirement-echo-number-input-2026-12-04.md)

候補 `fad22b1b…` でBandイベントとLyricの各5時刻欄から旧JUCE入力を外した。日英、物理・論理時刻のRIFF検査、履歴と別起動、先行一致の保存SGP、初回障害からの復旧を確認した。Bandの範囲WAVと再演奏、Lyricの3,846 tickの通知を48 kHz環境で照合した。[BandとLyricの時刻入力](../development/macos-juce-retirement-event-number-input-2026-12-04.md)

候補 `8f758019…` で最小化欄の横スクロールからJUCE Viewportを外した。7文書でホイール、左右矢印と長押し、つまみ、ページ送り、AXの値操作と復元・閉鎖を照合した。日英の初回・倍率変更からの復旧、右端41画素に最大差2、独立子文書の48 kHz再生中のズームと停止を確認した。[最小化欄の横スクロール](../development/macos-juce-retirement-minimised-scroll-2026-12-04.md)

同じ候補でChordMap接続3欄とBand PChannelの5欄から旧数値入力を外した。日英、範囲外入力・無効欄、Tabとスピン、初回障害からの復旧、先行一致のCDP・SGP・範囲WAV、再生成と48 kHzの自然終了を照合した。[ChordMap接続とPChannel](../development/macos-juce-retirement-connection-pchannel-input-2026-12-04.md)

候補 `85d56979…` で浮動ContainerのAlias欄をAppKitへ移した。日英で埋め込み別名の表示、初回障害からの復旧、リンクの参照パス、キャッシュ設定の履歴と別起動を確認した。保存COPは先行と全バイト一致した。標準の `ObjectGraphEditor.cpp` から `juce::TextEditor` の生成参照が外れた。[浮動ContainerのAlias欄](../development/macos-juce-retirement-container-alias-readout-2026-12-04.md)

候補 `5cbb5de4…` でWaveのDecompressed StartとRead Ahead、Chord TrackのKey RootとKey Signatureから旧数値欄の生成を外した。日英で無効・範囲外・確定と取消し、診断、初回復旧、先行一致の保存と別起動、範囲WAVと48 kHzの再演奏を照合した。WaveのEditメニューによるUndo／Redoで301→300→500→300→301 msを照合した。[WaveとChord TrackのKey](../development/macos-juce-retirement-wave-key-number-input-2026-12-04.md)

候補 `a676f664…` でSequenceとPatternのNote(s)・Curve(s)・Resetから旧数値欄の生成を外した。日英の音名・速度、PBendの入力中表示とReset、初回復旧、履歴・別起動を確認した。先行と一致する保存SGP・範囲WAVと48 kHzの自然終了、Patternの所属とVariation切替を照合した。[Note(s)とCurve(s)の候補と受入](../development/macos-juce-retirement-note-curve-number-input-2026-12-04.md)

候補 `6326a922…` でMotifの開始位置、ループ両端、Repeatsから旧数値欄の生成を外した。日英の行確定・取消し、有限とInfinite、全域リセットのUndo、保存・別起動を照合した。Start 961、Loop 960〜2,304 tick、Repeats 3のStyleと範囲WAVが先行と一致し、48 kHzの別起動で再生・停止を確認した。[Motifの数値入力](../development/macos-juce-retirement-motif-number-input-2026-12-04.md)

候補 `81c04a0c…` で浮動ContainerのDesign・Runtime・CacheのラベルとキャッシュチェックをReskiaへ移した。日英の復旧、埋め込みとリンク、先行一致のCOPと履歴・別起動を確認した。三つの試行で共用ラベルのJUCE描画は観測されなかった。[浮動Containerの本文](../development/macos-juce-retirement-container-reference-labels-2026-12-04.md)

候補 `b685dfe0…` で作業領域の背景と子文書の背面をAppKitへ直接配置し、2つのJUCE子コンポーネントを外した。英語2×の共有・独立表示、移動・最小化・最大化、日英の描画復旧と診断、48 kHzの再生と停止を照合した。横・縦の全8試行で24スクロールと14ズームが反映し、音声欠落は0件だった。ズームの画面反映p95の差を統合検証に引き継ぐ。[背景と背面の候補・計時](../development/macos-juce-retirement-workspace-background-placement-2026-12-04.md)

候補 `ed7bc8c1…` で子文書枠もAppKitへ直接配置した。独立表示のフォーカス変更後に編集peerがボタンを覆う問題を修正し、共有・独立の各13状態でボタンとスクロールバーのAX配置、日英の診断と復旧、48 kHzの再生中のズームと停止を照合した。[子文書枠の直接配置](../development/macos-juce-retirement-document-frame-placement-2026-12-04.md)

候補 `bf109ceb…` でDLS RegionとWave Sampleから旧数値欄の生成を外した。日英の入力・取消し・履歴と別起動を照合し、先行と一致するDLP／WVPと4本の範囲WAV、48 kHzのDLS再演奏とWave試聴を確認した。[DLS RegionとWaveの数値欄](../development/macos-juce-retirement-dls-wave-number-input-2026-12-04.md)

候補 `f07ad12f…` で内蔵Pattern PartのPChannelと反転範囲をAppKitへ直接接続し、旧数値欄と `ProducerInsetTextEditor` を比較構成へ移した。日英の数値と名前、初回復旧、保存・別起動を照合した。標準オブジェクト70件の直接生成参照は0件だった。再リンクでは `juce_graphics` 18入力と `juce_gui_basics` 5入力を引き継ぐ。[Pattern Partと標準の入力参照](../development/macos-juce-retirement-comparison-only-text-editor-2026-12-04.md)

候補 `8bddddb5…` でSettingsの列見出しと右クリックメニューをAppKitへ移した。日英の2項目、Esc、クリップと分類切替、日本語の初回復旧を確認した。DLSの旧スライダーLookAndFeelも外し、同じドラッグ結果と保存DLPを照合した。メニュー関連のJUCE直接参照を含む製品ソース単位は5から4だった。[Settingsの列メニューとDLSスライダー](../development/macos-juce-retirement-settings-header-menu-2026-12-04.md)

候補 `2a7afbaa…` でSecondaryのスロット数から旧スライダーを外した。日英の入力と別起動、長押しと1〜99の上下限を照合した。48 kHzの待機・重ね再生と個別停止、浮動化・再ドック、先行と一致するCue Aの範囲WAVを確認した。メニュー型を直接参照する製品ソースは4から3だった。[Secondaryのスロット数](../development/macos-juce-retirement-secondary-count-control-2026-12-04.md)

候補 `778320a3…` で幅に収まらないPropertiesタブの一覧をAppKitへ移し、Waveスライダーの旧LookAndFeelを外した。狭いWave Track子文書で日英の項目・キー・復旧を確認した。Waveの3つの減衰と保存・別起動、先行一致の範囲WAV、48 kHzの再演奏と停止を照合した。メニュー型を直接参照する製品ソースは3から2だった。[Propertiesのタブ一覧とWave](../development/macos-juce-retirement-property-tabs-overflow-2026-12-04.md)

候補 `e140f457…` で共用のJUCEメニューと入力欄の旧描画フックを比較構成へ移した。標準製品オブジェクト70件から旧ポップアップの直接生成・表示参照は0件。日英の主窓メニュー、狭いWave Trackのキーとマウスによるタブ選択、Scriptの変数とルーチン、48 kHzの実機再生を照合した。[共用描画フックの退役](../development/macos-juce-retirement-comparison-style-hooks-2026-12-04.md)

候補 `0481ed16…` で一般とWaveの空のPropertiesからJUCEラベルを外し、Pattern PartのLock IDとPlayをReskiaで描画した。一般とWaveの日英の空表示、開閉、復旧を確認し、先行と一致する保存SGPと別起動を照合した。Patternの両言語の編集と別起動では共用ラベルのJUCE描画ログが0件だった。[空のPropertiesとPattern Part](../development/macos-juce-retirement-property-labels-direct-2026-12-04.md)

候補 `2bab212a…` でProject Treeの枠をAppKitへ直接配置した。英語2×の左ドック・浮動・右ドックと横縦スクロール、日本語1×の初回復旧を確認した。枠の比較領域は先行と全画素一致した。[Project Tree枠の直接配置](../development/macos-juce-retirement-project-tree-frame-placement-2026-12-04.md)

候補 `01b3aaea…` でProject Treeの行をAppKitへ直接配置した。日英の選択・開閉、浮動、ドラッグ像、縦横スクロールと初回復旧を照合した。同じ候補の横・縦8試行は全操作が反映され、48 kHzの欠落は0件だった。横のスクロールと縦のズームは先行の2試行より速く、横ズームの提示から画面反映は試行間の幅を引き継ぐ。[Project Tree行とTimelineの再計時](../development/macos-juce-retirement-project-tree-rows-placement-2026-12-04.md)

候補 `b89f0228…` でProject TreeとWave文書タブの幅計算をReskiaへ揃えた。先行と同じTreeの縦横スクロール位置と英語タブの配置、狭いWave文書の日英のキー・マウス選択と初回復旧を照合した。[Reskiaの文字幅](../development/macos-juce-retirement-reskia-width-metrics-2026-12-04.md)

候補 `7bddd59b…` で標準メニューの項目モデルからJUCEのコマンド管理型を外した。日英の主窓内メニュー、子窓の復元・最小化・閉鎖、macOSメニューの階層操作と設定、英語のショートカットと編集後の終了確認を照合した。[メニュー項目とコマンド](../development/macos-juce-retirement-menu-command-binding-2026-12-04.md)

候補 `83191f57…` でProject Treeの描画更新を選択・開閉・ビューポート・ドロップなどの通知へ移した。英語の通常・選択・展開・ドラッグ取消し後の行領域は先行と全画素一致し、日本語の初回復旧、浮動Tree、両スクロール、フォルダー移動と複製を照合した。[Project Treeの更新通知](../development/macos-juce-retirement-project-tree-row-invalidation-2026-12-04.md)

候補 `ee767f9e…` でContainer、時刻イベント、Velocity曲線のPropertiesボタンを共用Reskia面へ移した。Containerの復旧と別起動、両方向の反転と先行一致のSGP、英語のSegment Triggerと日本語のScript Routineの履歴を照合した。[Propertiesの操作ボタン](../development/macos-juce-retirement-property-action-buttons-2026-12-04.md)

候補 `b5919dae…` で音声書き出しの進捗欄をJUCE描画の更新コールバックから外し、Cancel Exportを共用Reskiaボタンへ移した。1×／2×の進捗のAX値、初回復旧、長時間書き出しの取消し、先行と一致した48 kHzの範囲WAVを照合した。[音声書き出し進捗](../development/macos-juce-retirement-export-progress-control-2026-12-04.md)

候補 `a6589256…` でステータスバーからJUCEラベルと文字幅計算を外した。英語2×のTransportとWaveのAX値、画素の最大差2階調、日本語1×の初回復旧と48 kHzの実機再生・有限ループ・Stopを照合した。[ステータスバー](../development/macos-juce-retirement-status-readouts-2026-12-04.md)

候補 `1ee35c45…` でSynthとWAV／MIDI出力先の表示からJUCEラベルを外した。英語の画素・AX一致、ツールチップ、日本語の初回復旧、48 kHzで演奏を続けたままDiscard MIDI Takeを実行し、ファイルが残らずStop後のピークが0になることを照合した。[ツールバーの表示とMIDI収録破棄](../development/macos-juce-retirement-toolbar-readouts-midi-discard-2026-12-04.md)

候補 `f2043005…` で共用PropertiesとContainer参照のJUCEラベルを外した。NoteのAX・画素、日英のNote・Curve・Pattern Partの保存一致、Echo・ChordMap接続・Container参照の編集と別起動を照合した。[共用Propertiesのラベル](../development/macos-juce-retirement-native-property-labels-2026-12-04.md)

候補 `70e38252…` で時刻イベントと演奏境界のキャプションを共用の表示専用コンポーネントへ移した。英語のSegment Triggerと日本語のScript Routine、初回復旧、先行と一致する保存SGP、Segmentの演奏境界を確認した。[時刻イベントのキャプション](../development/macos-juce-retirement-timed-event-captions-2026-12-04.md)

候補 `45e0eaab…` で共用PropertiesのJUCEタブバーと専用LookAndFeelを外した。英語のタブの画素・フォーカス一致、日本語320 ptの初回復旧、MotifとDLS、Infoの先行一致の保存と別起動を照合した。継承した旧メニューの参照元は `ProducerLook.cpp` の1翻訳単位になった。[共用Propertiesのタブ](../development/macos-juce-retirement-properties-tab-strip-2026-12-04.md)

候補 `87ecf33d…` でWaveのラベルとグループ枠からJUCEのラベル・グループ部品を外した。英語2×のAX・狭幅一覧と日本語1×の初回復旧、Wave項目・Track・Partの音量の履歴、先行一致の保存と別起動を照合した。[Waveのラベルと枠](../development/macos-juce-retirement-wave-property-labels-2026-12-04.md)

候補 `0792cef8…` でWave文書・項目・Trackの選択ページの表示と配置から `juce::TabbedComponent` を外した。日英の狭幅一覧、初回障害の復旧、先行一致のAXと保存、音量の別起動を照合した。[Waveページの配置](../development/macos-juce-retirement-wave-page-container-2026-12-04.md)

候補 `656a7179…` でFile Details、浮動Container、モデルレスのSegment Triggerを共用のタブとページに移した。File Detailsの日英コピーと初回復旧、ContainerのCache、TriggerのBoundaryとAudioPath、先行と一致するCOP・SGPと別起動を確認した。[専用Propertiesの共用ページ](../development/macos-juce-retirement-native-property-pages-2026-12-04.md)

候補 `d1915a8e…` でHelpの目次・索引・検索からJUCEのタブとページを外した。英語2×の画素・AX・リサイズ一致、日本語1×の初回復旧、日英の検索、印刷取消しと文書への復帰を確認した。[Helpのページとタブ](../development/macos-juce-retirement-help-page-deck-2026-12-04.md)

候補 `e485c750…` でWave文書・配置項目・Trackのタブを共用Reskia面へ移し、標準の製品オブジェクトでJUCEタブ3型への直接参照を0件にした。日英の狭幅一覧と初回復旧、先行と一致するAXと保存、音量の別起動を照合した。[Waveのタブバーとリンク監査](../development/macos-juce-retirement-wave-native-tabs-2026-12-04.md)

候補 `bcb8e265…` でProject Treeの描画側が開いた項目から行矩形と枝線の座標を計算するようにした。英語の8状態で画素とAXが先行と一致した。深いDLS階層の縦横スクロール、浮動Tree、日本語の初回復旧、参照Projectとドラッグを照合した。[Project Treeの描画用行座標](../development/macos-juce-retirement-project-tree-row-layout-2026-12-04.md)

候補 `74bd5709…` でWave配置・Track・PartのスライダーからJUCEのスライダー型を外した。日本語のドラッグ、矢印・ホイール・Tab、先行と一致する画素・AX・保存、独立RIFFと別起動を照合した。継承した旧メニューの参照元は `ProducerLook.cpp` の1翻訳単位になった。[Waveの値と入力](../development/macos-juce-retirement-wave-value-sliders-2026-12-04.md)

候補 `3cc28672…` でDLS Region、Wave Sample、Note Colour、汎用プラグインを共用のスライダーへ接続した。標準の製品オブジェクトのJUCEスライダー生成参照は0件。日英のドラッグと解放、ダブルクリックでの既定値、初回復旧、保存・別起動、先行一致のWAV、48 kHz再演奏と停止を照合した。[共用スライダーと受入](../development/macos-juce-retirement-application-value-sliders-2026-12-04.md)

候補 `c598cde6…` と `6a6e4bc7…` でProject Treeの右クリック、改名、ドラッグ像とドロップ、長い行の横表示に描画と同じ行座標を使った。日英・ドックと浮動・参照Project、移動とコピー、改名済みSGPの別起動を照合した。独立Waveのレールは先行と画素が一致した。[行座標の入力とWaveの再試験](../development/macos-juce-retirement-project-tree-row-input-layout-2026-12-04.md)

候補 `c96e5a6a…` で共用コンボの項目・選択・変更通知を製品側に移し、標準の製品オブジェクトから `juce::ComboBox` の生成参照を外した。DLSとSegment Triggerの日英の一覧と有効状態、初回復旧、先行一致の画素・AX・保存と別起動を照合した。横SequenceのPChannelで文字入力の確定・拒否・取消しも確認した。[共用コンボの選択と変更通知](../development/macos-juce-retirement-application-combo-model-2026-12-04.md)

候補 `05c05e4e…` でHelp目次の階層、開閉と選択、キーボード、AXからTreeViewを外した。英語の9状態のAXと安定8状態の画素、日英の検索と印刷取消し、日本語の初回復旧を照合した。[Help目次の階層と入力](../development/macos-juce-retirement-help-outline-2026-12-04.md)

候補 `bae5e30e…` でProject Treeの階層・入力とAXを製品側へ移し、標準の製品オブジェクトから `TreeView` と `TreeViewItem` の生成参照が外れた。ドックと浮動の操作、日英、参照Project、改名とWave配置の保存・別起動、DLSのドロップとPCMを照合した。候補 `afc0d194…` で深い階層の縦横スクロールと画素・AXを先行に揃えた。[Project Treeと共用ビューポート](../development/macos-juce-retirement-project-tree-outline-2026-12-04.md)

候補 `afc0d194…` で共用ダイアログとツールバーを `TextButton` の描画から切り離し、日英のCompose Chords、AudioPath、Pattern拍子とTransportを照合した。横・縦Timelineの8試行では毎回24回のスクロールと14回のズームが画面に反映され、48 kHzの音声欠落と期限超過は0件だった。縦ズームに残る試行差を記録した。[共用ボタンと統合計時](../development/macos-juce-retirement-button-bases-and-timeline-timing-2026-12-04.md)

候補 `8e2c2ba6…` でHelp索引・検索とPlug-in InstrumentsからJUCEの単一選択一覧を外し、汎用エディターとNote Colourのキャプションを共用表示へ移した。日英のHelp、割当とBypass、RGBの別起動、先行と同じプラグインの範囲WAVを確認した。[単一選択一覧](../development/macos-juce-retirement-single-selection-lists-2026-12-04.md)

候補 `80ab41e6…` で標準から開閉ボタンの旧描画、Variationの `TextButton` 基底、Settingsの `Label` 生成を外した。日英のSequence Part、Settingsの初回復旧、Pattern Variationの切替・ソロ・履歴と48 kHz再生を確認した。[Timelineの開閉・VariationとSettings](../development/macos-juce-retirement-timeline-variation-settings-2026-12-04.md)

候補 `8f82e280…` でToolGraphとAudioPathのPaletteからJUCEの一覧と見出しを外した。英語2×で画素とAX、ドラッグ像、Esc・枠外・確定、Returnとダブルクリック、保存・別起動を確認した。[DesignerのPalette](../development/macos-juce-retirement-designer-palettes-2026-12-04.md)

候補 `cd460bf8…` でScriptルーチンを共用の複数選択一覧へ移した。英語の画素・AX、日英の実行・初回復旧・Message Window、48 kHzのDLS発音とProject一式の一致を確認した。[Scriptルーチンの一覧](../development/macos-juce-retirement-script-routine-list-2026-12-04.md)

候補 `eae5ab9b…` でToolGraphのPChannel Group、ChordMapのPalette、Settingsの分類からJUCEの一覧を外した。48グループの左右同期と履歴、Settingsの画素・AX、日英のChordMapドラッグと保存を照合した。標準の直接 `ListBox` 生成参照は共用選択欄とContainerの2翻訳単位に残る。[ToolGraph・ChordMap・Settings](../development/macos-juce-retirement-chordmap-settings-lists-2026-12-04.md)

候補 `edf56d40…` でPattern Partを選ぶ2つの子窓をAppKitへ直接つないだ。短い一覧の画素、長い一覧、日英のキーとダブルクリック、親への復帰、初回復旧、保存・別起動を確認した。親のAdd New Part Displayには埋め込みpeerが残る。[Pattern Partの選択子窓](../development/macos-juce-retirement-pattern-part-native-chooser-2026-12-04.md)

候補 `721ed6e8…` でGrooveとContainerの一覧を移し、標準の製品オブジェクトで `ListBox` の直接生成参照が0件になった。Containerの所属・並び替えと別起動、Grooveの無効行を飛ばすキー、先行一致の画素と保存値を照合した。表の7翻訳単位と共用ビューポートを追跡する。[標準製品のListBox直接生成](../development/macos-juce-retirement-application-selection-lists-2026-12-04.md)

候補 `9198fe92…` でAdd New Part DisplayもAppKitへ直接つないだ。日英の数値・スピン・フォーカス、子窓の確定と取消し、保存・履歴・別起動、初回障害からの復旧を照合した。親子3窓の埋め込みpeerを外し、描画専用61オブジェクトのJUCEヘッダー参照は0件だった。[Pattern Partの親窓と選択子窓](../development/macos-juce-retirement-pattern-part-display-window-2026-12-04.md)

候補 `3b7ba168…` で、Settingsのショートカット表の行・セル・列見出しとAXを製品側へ移し、標準で `TableListBox` を直接生成する翻訳単位を7から6へ減らした。日英の選択と列メニュー、縦スクロール、初回失敗からの復旧を照合した。横スクロール端の画素差は共用表で追試する。[Settingsのショートカット表](../development/macos-juce-retirement-settings-shortcut-table-2026-12-04.md)

候補 `05981a88…` で固定列の表を共用し、Script Variablesの行とセルを移した。日英の変数編集とRun、48 kHzの再演奏、初回復旧、Settingsの横移動とセルの画素を照合した。標準の表の直接生成は5翻訳単位で、JUCEによるビューポートとGUIリンクを追跡する。[SettingsとScriptの固定列の表](../development/macos-juce-retirement-fixed-tables-2026-12-04.md)

候補 `64d641c7…` でChordMapのSignpost表とセルの操作を共用の表に移した。Group・Signpost・Cadence、貼り付け・履歴・別起動、先行一致の画素と保存CDP、初回復旧を確認した。標準の表の直接生成は4翻訳単位で、Band・AudioPath・Style・ToolGraphを引き継ぐ。[ChordMapのSignpost表](../development/macos-juce-retirement-signpost-table-2026-12-04.md)

候補 `efc5ecc2…` でBandのPChannel表と列幅変更を共用表へ移した。日英の独立・埋め込み、選択と列ドラッグ、保存・別起動、48 kHzの停止と自然終了を確認した。標準の表の直接生成は3翻訳単位で、AudioPath・Style・ToolGraphを引き継ぐ。[BandのPChannel表](../development/macos-juce-retirement-band-column-table-2026-12-04.md)

候補 `0331991b…` でAudioPathのRouting表とEffectsセルを共用表へ移した。日英の並べ替え、Esc・枠外・履歴、接続解除、初回復旧と保存・別起動を照合した。標準の表の直接生成は2翻訳単位で、StyleとToolGraphを引き継ぐ。[AudioPathのルーティング表](../development/macos-juce-retirement-audiopath-routing-table-2026-12-04.md)

候補 `388e5d57…` でStyleのPatterns、MotifsとVariation Compatibilityを共用表へ移した。選択・編集・縦横移動・履歴、保存と別起動、48 kHz試聴、日本語の初回復旧を照合した。標準の表の直接生成はToolGraphの1翻訳単位。[Styleの表](../development/macos-juce-retirement-style-column-tables-2026-12-04.md)

候補 `ad674a1c…` でToolGraphの割当表と列ドラッグ、幅変更を共用表へ移した。日英の確定・Esc・枠外・Undo・保存と別起動、左右48グループの同期とTool Paletteからのドロップを照合した。標準の製品オブジェクトから `TableListBox` の直接生成参照が0件になった。ビューポートとGUIリンクの撤去を引き継ぐ。[ToolGraphの割当表](../development/macos-juce-retirement-toolgraph-matrix-table-2026-12-04.md)

候補 `f4c83f72…` までにSettingsの本文・分類・ショートカット表と入力を独立したAppKit窓に移した。日英の縦横移動、列メニュー、設定と位置の別起動、診断と復旧を照合した。MIDI/Performance Optionsを閉じた後はSettingsへフォーカスが戻る。標準の `Viewport` 直接生成は18から17翻訳単位に減った。[Settingsの独立窓](../development/macos-juce-retirement-settings-appkit-window-2026-12-04.md)

候補 `19736085…` までにAdd/Remove Container Filesの3一覧、Sort Byと操作部、モーダル結果をAppKitへ移した。独立Container・Script Content・Segment Linksの共有入口、先行一致の画素とCOP、日英の初回・倍率変更時の復旧と診断を照合した。[Container Filesの独立窓](../development/macos-juce-retirement-container-files-appkit-window-2026-12-04.md)

候補 `26d5d238…` までにAudioPath・ToolGraph・Containerの通知とWave・Scriptの表示ラベルを共用部品へ移した。ToolGraphの未知クラス、AudioPathの接続解除、Waveのズーム、日英Scriptと48 kHz試聴を照合した。標準の `Label` 直接生成は11から7翻訳単位に減った。[Designerのラベル](../development/macos-juce-retirement-designer-labels-2026-12-04.md)

候補 `fd6dc86d…` でDLSとFile Detailsの表示ラベルを共用部品へ移した。DLSループの保存・別起動と48 kHzの鍵盤試聴、日英のパスコピーと読み取り専用、Container参照のDesign／Runtime／Cacheを照合した。標準の `Label` 直接生成は7から5翻訳単位に減った。[DLSとFile Detailsのラベル](../development/macos-juce-retirement-file-details-dls-labels-2026-12-04.md)

候補 `5cb570e4…` でBand、Style、ChordMap、Inversion Constraints、横TimelineのPatternの表示ラベルを移した。日英の操作・復旧、保存・別起動と48 kHzの再演奏を照合し、標準の `Label` 直接生成は5から0翻訳単位になった。[ラベル最終候補の受入](../development/macos-juce-retirement-label-components-2026-12-04.md)

候補 `566c8880…` で浮動ツールバーの閉じるボタン、Secondaryの枠番号と各Designerの操作ボタンを共用入力型に移した。日英の浮動・閉鎖・再ドック、48 kHzの待機取消し、同時再生・個別停止、設定の別起動と先行一致のWAVを照合した。標準の `TextButton` 直接生成は9から4翻訳単位に減った。[ボタン入力の受入](../development/macos-juce-retirement-button-input-hosts-2026-12-04.md)

候補 `3ce65787…` でPlug-in Instrumentsの外枠と本文から埋め込みpeerを外した。日英の汎用窓との往復、初回復旧、Scan・Assign・Remove、11行のHome／End、別起動と48 kHz再演奏を照合した。標準の `Viewport` 直接生成は17から16翻訳単位に減った。[Plug-in Instrumentsの独立窓](../development/macos-juce-retirement-plugin-assignments-appkit-window-2026-12-04.md)

候補 `dcd1f799…` で標準の `TextButton` と `ToggleButton` の直接生成を0件にした。横Timeline、ChordMap、Style、Wave、DLS、Inversion Constraintsで日英の操作と復旧、保存・履歴と再演奏を照合した。[旧ボタンの最後の参照](../development/macos-juce-retirement-legacy-button-inputs-2026-12-04.md)

候補 `7d9fae1f…` までに汎用プラグイン窓の本文・操作とスクロールをAppKitへ移した。日英の連続値・Bypass、離散値の確定・取消し、別起動と48 kHz・範囲WAVを照合した。標準の `Viewport` 直接生成は16から15翻訳単位に減った。後続候補 `f49e63cc…` で長いグループの開閉と矢印長押しを確認した。[汎用プラグイン窓の受入](../development/macos-juce-retirement-plugin-parameters-appkit-window-2026-12-04.md)

候補 `f49e63cc…` でHelp本文の組版・スクロール・リンク・フォーカスをAppKitへ直接接続した。英語2×の本文画素一致、日英のリンクと履歴、検索・印刷、F1での表示と文書復帰、診断と倍率往復からの復旧を照合した。[Help本文の受入](../development/macos-juce-retirement-help-reading-view-2026-12-04.md)

候補 `764049b3…` でHelpのナビゲーションとウィンドウの埋め込みpeerを外した。日英でF1から検索・リンク・印刷・文書復帰を照合した。英語では目次をキーで移動し、倍率変更とリサイズからの復旧を確認した。日本語では検索のかな変換と初回失敗からの復旧を確認した。英語の本文698,880画素は先行と一致した。標準のビューポート直接生成は15から14翻訳単位に減った。[Help独立窓の受入と監査](../development/macos-juce-retirement-help-appkit-window-2026-12-04.md)

候補 `78a112fa…` でOutput Statusの横スクロールとSecondaryのドック・浮動スクロールをAppKitへ移した。32チャンネルと17枠の両端、可視ボタンのAX、日英のMute／Solo、Secondaryの待機取消しと個別停止、別起動と先行一致のWAVを照合した。標準のビューポート直接生成は14から12翻訳単位に減った。[ツールバーの受入とリンク監査](../development/macos-juce-retirement-status-secondary-scroll-2026-12-04.md)

候補 `1381630d…` でProject Tree、共用表、Band・DLS・Pattern・浮動Propertiesのクリップと可視範囲を共用化した。Treeの横・縦移動と復帰の画素、ToolGraphの48グループ、日英の入力・保存・別起動、DLS鍵盤の48 kHz試聴と停止を照合した。標準のビューポート直接生成は12から2翻訳単位に減った。[共用クリップと文書フォームの受入](../development/macos-juce-retirement-document-form-scroll-2026-12-04.md)

候補 `51624d8e…` で標準のJUCEビューポート直接生成が2から0翻訳単位になった。ChordMapのPathの縦横移動・Details復帰とSignpostの編集を照合し、横・縦Timelineの8試行で全操作が反映した。48 kHz再生の欠落は0件で、縦ズームの計時差を最終候補で再確認する。[ChordMap・Timelineの受入と計時](../development/macos-juce-retirement-timeline-chordmap-scroll-2026-12-04.md)

候補 `fb0a7753…` で共用枠・ズーム・旧スクロール描画とTimelineの旧描画を比較構成へ移した。製品の標準オブジェクトのJUCE Graphicsメソッド直接参照は0翻訳単位。Treeの画素、日英のDLS・Properties、横・縦Timelineと48 kHz再生を照合した。JUCEの描画・GUIモジュールはリンクに残る。[旧描画の分離と実機確認](../development/macos-juce-retirement-paint-comparison-only-2026-12-04.md)

候補 `de5d9220…` で主窓・浮動窓の生成と提示を共用AppKit側へ集約し、標準の警告の予備経路を `NSAlert` へ移した。日英の全画面・最小化・別起動、共有・独立の子文書と48 kHz再生、Secondaryの親窓追従と位置の復元、通知のReturn・Escと閉鎖を検証した。[共用窓と警告のキー操作](../development/macos-juce-retirement-native-window-key-actions-2026-12-04.md)

候補 `1f96836d…` でSynth Statusの読み取り欄・Resetと浮動窓をAppKitへ移し、浮動時に本文の埋め込みpeerを作らない構成にした。日英の再生・Stop・Reset、浮動時のEsc、再ドック、別起動、先行と一致する画素とAX矩形、Wave項目のEscと保存の回帰を確認した。[Synth Statusの受入](../development/macos-juce-retirement-native-synth-palette-2026-12-04.md)

候補 `8e91fcc4…` で標準のScrollBar直接生成が3から0翻訳単位になった。Treeの4状態は先行と画素が一致し、ChordMap、DLS、Output StatusとSecondaryの操作を照合した。横・縦Timelineの8試行で全操作が反映し、48 kHzの欠落と期限超過は0件だった。[スクロール部品と計時](../development/macos-juce-retirement-scroll-control-2026-12-04.md)

候補 `55eb4227…` でTree・ツールバーのSVG読み込みをAppKitへ移し、旧アイコンオブジェクトを標準のリンク入力から外した。Treeの画素、フォルダーのドラッグ、ツールバーと48 kHzの再生、DLSフォームのキーと取消しを照合した。[アイコンの受入](../development/macos-juce-retirement-native-icon-assets-2026-12-04.md)

候補 `f08a108c…` でDLS Conditionsの試聴先と浮動窓をAppKitへ移した。日英で選択・取消し、主窓シートからのフォーカス復帰、浮動位置の別起動と再ドック、設定の保存を確認した。先行と同じ48 kHz・44.1 kHzの範囲WAV、実機試聴の発音と停止を照合した。[DLS Conditionsの受入](../development/macos-juce-retirement-native-dls-toolbar-2026-12-04.md)

候補 `e9cd310c…` でTransport OptionsのAudioPath一覧、4ボタンと浮動窓をAppKitへ移した。英語2×・日本語1×で選択・取消し、設定と浮動位置の別起動、再ドックを確認した。Standard Monoで48 kHzのDLS発音と停止を照合し、コールバック欠落と期限超過は0件だった。[Transport Optionsの受入](../development/macos-juce-retirement-native-transport-options-2026-12-04.md)

候補 `f08a108c…` と `e9cd310c…` でOutput Statusのメーター、入力、浮動窓をAppKitへ移した。日英のミュート・ソロ・改名・48 kHz再生、32チャンネルの横スクロールとキー配送を照合した。Option＋SpaceはAppKitイベント試験でドック・浮動の両方が成功し、実アプリの物理キーを引き継ぐ。[Output Statusの受入とキー試験](../development/macos-juce-retirement-native-output-status-2026-12-04.md)

候補 `d3599877…` でBookmarksの一覧と3個のボタンをAppKitへ移し、浮動窓の埋め込みpeerを外した。日英で取消しとフォーカス復帰、追加と更新、同じ項目の再呼び出し、別起動でのCue Aと浮動位置、全削除の取消しと確定、再ドックを確認した。英語の追加・更新後のProjectは先行と全バイト一致した。[Bookmarksの受入](../development/macos-juce-retirement-native-bookmarks-toolbar-2026-12-04.md)

候補 `cc1d8353…` でProject Treeの行ドラッグ中の移動・解放をAppKitへ移した。日英でプレビュー、解放とEsc、初回障害、フォルダーの移動と複製を照合した。浮動TreeからのWave配置、Undo／Redo、別起動、先行と全バイト一致したSGP・範囲WAV、48 kHz再演奏を確認した。[Project Treeのドラッグ追跡](../development/macos-juce-retirement-tree-appkit-pointer-2026-12-04.md)

候補 `43929d9f…` でProject Treeのクリック、開閉、右クリック、ドラッグ開始をAppKitへ移した。日英のF2、右クリックの並べ替え・改名、深いTreeの縦横スクロールと浮動窓の最初のクリックを照合した。浮動Treeから保存したWave配置、別起動での48 kHz再生と先行一致の範囲WAVを確認した。[行のAppKit入力](../development/macos-juce-retirement-tree-native-first-click-2026-12-04.md)

候補 `014a43f1…` でProject Treeの行ごとのJUCEコンポーネントを外し、AX行・選択・展開・メニューとホイール入力をAppKitへ移した。英語2×・日本語1×の操作、深いTreeの縦横座標、浮動TreeからのWave配置と先行一致の48 kHz範囲WAVを照合した。[AX行の受入](../development/macos-juce-retirement-tree-native-ax-2026-12-04.md)

候補 `1b78eba2…` でProject Treeの表示範囲と縦横スクロールバーをAppKitへ移した。深いTreeの縦横位置は先行と一致し、矢印4個の16 ptの移動と復帰を確認した。日英のAXと行操作、ドックと浮動、フォルダー操作、Wave配置の別起動と48 kHzの範囲WAVを照合した。[縦横バーと表示範囲の受入](../development/macos-juce-retirement-tree-native-viewport-2026-12-04.md)

候補 `e4cd8b10…` でProject TreeのキーボードをAppKitへ移し、浮動窓の埋め込みpeerを外した。日英の行操作とAX、タイトルのEsc、閉鎖・再表示、右への再ドック、F1でHelpを確認した。浮動TreeからのWave配置、履歴と別起動、先行と全バイト一致したSGP・範囲WAV、48 kHzのCore Audioでの再生・停止を照合した。主窓の取っ手と分割線を次に照合する。[キーボードと浮動窓の受入](../development/macos-juce-retirement-tree-peerless-window-2026-12-04.md)

候補 `a51a60de…` でProject Treeのドック取っ手・分割線をAppKitへ移した。左右で29 ptの幅変更、ガイドとEsc、矢印操作、AXの幅変更、初回失敗からの復旧、浮動化と右への再ドックを確認した。Wave配置と別起動、先行に一致する範囲WAV、48 kHzでの再演奏と停止を照合した。[ドック入力と幅調整の受入](../development/macos-juce-retirement-tree-native-dock-controls-2026-12-04.md)

候補 `8f7e83ea…` でWorkspaceツールバーの本文と浮動窓をAppKitへ移した。日英で横・縦Timelineのズーム、Properties、再ドック、別起動、初回失敗からの復旧、Wave／DLSのズームを確認した。48 kHz再生中のBeatとBarは先行と同じtickで停止し、Panicとモニター欠落0件を照合した。[Workspaceツールバーの受入](../development/macos-juce-retirement-native-workspace-toolbar-2026-12-04.md)

候補 `8519e5ca…` で標準ツールバーの本文と浮動窓をAppKitへ移した。日英のTree、縦表示とPage Turn、英語のファイルパネルとSettings、2文書の横・縦整列とCascade、別起動、初回失敗の復旧、Workspaceのズームと停止を確認した。ドック中の11操作部は先行とAX座標が一致した。[標準ツールバーの受入](../development/macos-juce-retirement-native-standard-toolbar-2026-12-05.md)

候補 `94eb81c2…` でWave/MIDI Exportツールバーの本文と浮動窓をAppKitへ移した。日英のWAV音源・取消し・確定、MIDIの開始設定と別起動、先行一致のSMF、48 kHzでのFileOutput警告からの再試行と2出力を照合した。[Wave/MIDI Exportツールバーの受入](../development/macos-juce-retirement-native-export-toolbar-2026-12-05.md)

候補 `4ff3f0ef…` でTransport Controlsツールバーの本文と浮動窓をAppKitへ移した。現在テンポのEsc・確定・スピン・Undo／Redo・別起動、日英のAlternate Tempoと初回復旧、48 kHzの再生・停止とHost → Bridge → Secondを照合した。[Transport Controlsの受入](../development/macos-juce-retirement-native-transport-toolbar-2026-12-05.md)

候補 `726d7198…` でSequence Toolbarの本文と浮動窓をAppKitへ移した。日英のPart・Snap・PChannel、一覧の初回復旧、2文書間の切替、2種類の保存SGPの先行一致、別起動と再ドック、48 kHzの再生・停止を照合した。[Sequence Toolbarの受入](../development/macos-juce-retirement-native-sequence-toolbar-2026-12-05.md)

候補 `e05131e6…` でSecondary Segment Toolbarの本文と可変サイズの浮動窓をAppKitへ移した。日英の枠数と試聴設定、初回復旧、17枠の縦横スクロール、再ドックと別起動、Bookmarkの保存Projectの先行一致、48 kHzの待機取消し・同時再生・個別停止と先行一致の範囲WAVを照合した。全11ツールバーの浮動窓の埋め込みpeerを外した。[Secondaryの受入](../development/macos-juce-retirement-native-secondary-toolbar-2026-12-05.md)

候補 `a7d99018…` で主窓ステータス欄をAppKitへ直接配置した。英語のAXと座標の先行一致、日本語の初回復旧、非表示、Wave・Bandの文書別表示と48 kHzの再生・停止を照合した。[主窓ステータス欄の受入](../development/macos-juce-retirement-native-main-status-2026-12-05.md)

候補 `7557851f…` で全11ツールバーの主窓ドック枠と取っ手をAppKitへ移した。Standard・Transportの日英でEsc・浮動・上下への再ドックと別起動を照合し、先行との位置一致、初回復旧と48 kHzの再生・停止を確認した。[ドック枠と取っ手の受入](../development/macos-juce-retirement-native-toolbar-docks-2026-12-05.md)

候補 `d7e9f1b1…` で最小化欄を直接配置し、音符配色のモーダルから埋め込みpeerを外した。7文書のスクロール・復元・閉鎖、日英の描画復旧、横Timelineの48 kHz再生を照合した。音符配色は日英の表示と復旧、2つのAX見出し、取消し・履歴・別起動、先行と全バイト一致したRGB・色相面・スライダーの3保存物を確認した。[最小化欄の受入](../development/macos-juce-retirement-native-minimised-strip-2026-12-05.md) · [音符配色の受入](../development/macos-juce-retirement-native-note-colour-2026-12-05.md)

候補 `a97fa32e…` で浮動Wave Track Propertiesの埋め込みpeerを外した。日英の4タブ、初回・倍率変更時の復旧、Wave項目との切替、減衰のUndo、先行一致の2種類のSGPと別起動を照合した。Projectは保存した子SGPの更新時刻欄以外が一致した。[Wave Trackの本文と受入](../development/macos-juce-retirement-native-wave-track-pane-2026-12-05.md)

候補 `de1bb036…` で浮動Container参照の3タブと共用・Wave項目の空表示から埋め込みpeerを外した。Containerの埋め込み・リンクでキャッシュと先行一致のCOP、日英の復旧と別起動を確認した。共用はF11とCmd＋W、WaveはUndo直後の空表示、Redo、別起動、48 kHzの再演奏と先行一致の範囲WAVを照合した。[Container参照](../development/macos-juce-retirement-native-container-reference-pane-2026-12-05.md) · [空表示](../development/macos-juce-retirement-native-empty-properties-2026-12-05.md)

候補 `b518f615…` でTreeのファイルPropertiesから埋め込みpeerを外した。日英のDesignとRuntime、読取り専用パスのコピー、欠落先の表示、静的メタデータのAX、初回復旧と入力ファイルの一致を確認した。共用するContainer参照の埋め込みとリンクは先行一致のCOPと別起動まで再試験した。[ファイルProperties](../development/macos-juce-retirement-native-file-properties-2026-12-05.md)

候補 `6707418a…` でProject Propertiesから埋め込みpeerを外した。NameとProject Fileの読取り専用、日英のAXと復旧、Shift＋Tab、F11、先行と同じ位置への再表示、入力ファイルの一致を照合した。[Project Properties](../development/macos-juce-retirement-native-project-properties-2026-12-05.md)

候補 `cafdb4bd…` で浮動Script Routineから埋め込みpeerを外し、時刻の数値欄を共用部品へ分けた。日英の時刻入力・復旧、配送時刻と18件のRoutine候補、Undo／Redo、先行一致のSGPと範囲WAV、別起動の48 kHz再演奏を照合した。同じ候補でWave Trackの候補一覧を入力欄に合わせ、先行一致の保存と別起動を再試験した。[浮動Script Routineの受入](../development/macos-juce-retirement-native-modeless-script-2026-12-05.md)

候補 `dbf18f7c…` で浮動Segment TriggerのSegmentとBoundaryから埋め込みpeerを外した。日英の時刻・復旧、境界とAudioPath、Primary QueueからSecondaryへの切替、AlignとMotif、独立フォームの回帰、履歴・別起動を照合した。2つの保存SGPと範囲WAVは先行と一致し、48 kHzのCore Audioで自然停止を確認した。[浮動Segment Triggerの受入](../development/macos-juce-retirement-native-modeless-trigger-2026-12-05.md)

候補 `14bd7a79…` でLyricとMarkerの編集、Script TrackとSegment Trigger Trackのグループ・フラグから埋め込みpeerを外した。日英の歌詞とIME、Markerの上下段・時刻、Trackの無効項目とFlagsの下端、履歴・別起動、先行一致のSGPを照合した。48 kHzの歌詞通知と範囲WAV、候補 `03ad7723…` でTrackの再生フラグと発音・Script実行の変化も確認した。[時刻イベントの浮動Properties](../development/macos-juce-retirement-native-cue-properties-2026-12-05.md)


候補 `99ca6e6f…` でWave項目の4タブとWave専用窓から埋め込みpeerを外した。日英の時刻、空表示からのUndo／Redo、参照先、減衰、LoopとVariation、項目・Trackの切替と窓の移動・再表示を照合した。保存SGPと範囲WAVは先行と全バイト一致し、別起動の48 kHz再演奏を確認した。[Wave項目と窓の受入](../development/macos-juce-retirement-native-wave-item-2026-12-05.md)


同じ候補 `99ca6e6f…` でSignpost Groupから埋め込みpeerを外した。日英の候補とCadence、診断と初回復旧、Track画面との切替、先行一致の保存・別起動と範囲WAV、自然終了までの48 kHz Core Audioを照合した。共用窓はJUCE本文が必要になったときにpeerを用意する。[Signpost Groupの受入](../development/macos-juce-retirement-native-signpost-group-2026-12-05.md)


候補 `be41d4d2…` でSignpostとMarkerのTrack本文から埋め込みpeerを外した。日英のグループ・フラグ、SignpostのAudition Settingsと未知Activity、Group 32、先行と一致するSGPと履歴・別起動を照合した。Markerでは先行一致のWAV・48 kHzの停止と再演奏、共用するScriptとSegment Triggerでは先行一致の保存を確認した。[Signpost・Marker Trackの受入](../development/macos-juce-retirement-native-event-tracks-2026-12-05.md)


候補 `bec2ad31…` で主窓用のJUCEコンポーネントを外し、`Main` をAppKit窓に直接載せた。日英の移動・全画面・最小化・F1と別起動、Workspaceの2文書と48 kHz再生を照合した。横・縦の計8試行で全操作が反映し、音声の欠落は0件だった。ズームの画面反映p95は統合候補で追跡する。[主窓と横縦Timelineの受入](../development/macos-juce-retirement-main-content-host-2026-12-05.md)

候補 `55ebc9c8…` でGroove Levelの本文から埋め込みpeerを外した。日英の数値とスピン、Positionの変更・取消し、RepeatのReturnと矢印、EmbellishmentのCustomと未知値、履歴と別起動を照合した。3種類の編集SGPと範囲WAVは先行と一致し、別起動で48 kHzの自然停止と欠落0件を確認した。[Groove Levelの本文と受入](../development/macos-juce-retirement-native-groove-pane-2026-12-05.md)

候補 `3f382aea…` でChordMap接続の本文から埋め込みpeerを外した。日英の固定・可変、無効値、スピンを離した時の確定、Tab・Esc、履歴と別起動、診断と復旧を照合した。先行一致のCDPと生成SGP、48 kHzの再演奏と範囲WAVを確認した。[ChordMap接続の受入](../development/macos-juce-retirement-native-chord-connection-2026-12-05.md)

候補 `3a4ce3aa…` でChordmap Propertiesの名前と固定・可変モードから埋め込みpeerを外した。日英、IMEの取消しと確定、ラジオの矢印、Tab、診断・初回と倍率変更時の復旧、先行一致のCDPと別起動を照合した。同じ候補で先行一致の生成SGPと48 kHzの再演奏を確認した。[Chordmap Propertiesの受入](../development/macos-juce-retirement-native-chord-map-pane-2026-12-05.md)

候補 `a819de09…` で独立子文書の外枠をAppKitに置き、編集コンポーネントを直接載せた。共有・独立の2文書、移動・リサイズ、最小化・復元・閉鎖、ピッチとMute、日英の描画復旧、48 kHz再生を照合した。独立方式の計8試行で操作は全て反映し音声の欠落は0件だった。とくに縦ズームの提示後から画面反映までの時間差を統合候補で追う。[独立子文書と横縦Timeline](../development/macos-juce-retirement-workspace-document-peer-2026-12-05.md)

候補 `1ede4c56…` で埋め込みAudioPathのAudiopathとInfoから埋め込みpeerを外した。日英の名前とGUID、左右キー、Designerとの往復、診断・復旧、親Segmentへの保存と別起動を照合した。保存SGPと右バスの範囲WAVは先行と全バイト一致し、48 kHz再生は欠落0件で自然終了した。[埋め込みAudioPathの受入](../development/macos-juce-retirement-native-embedded-audiopath-2026-12-05.md)

候補 `f4342edd…` で独立子文書の親に以前の描画同期設定を戻した。2文書とピッチ・Mute、48 kHzの停止を再試験した。独立方式の計8試行で全操作が反映し、音声の欠落は0件だった。縦ズームのp95は54.748〜57.550 ms。横方向と縦ズームの差は統合試験に引き継ぐ。[描画同期と再計時](../development/macos-juce-retirement-workspace-synchronous-display-2026-12-05.md)

候補 `9f432b30…` で共有子文書の外枠コンポーネントを外し、編集本体をWorkspaceへ直接載せた。日英、2文書の移動・リサイズ・最小化・最大化・閉鎖、復旧、48 kHz再生を照合した。共有方式の計8試行で全操作が反映し音声の欠落は0件だった。横スクロールは先行の2試行を下回り、ズーム時間の差は統合試験に引き継ぐ。[共有子文書の受入](../development/macos-juce-retirement-workspace-frame-model-2026-12-05.md)

候補 `800d496b…` で浮動Script PropertiesのScriptとInfoから埋め込みpeerを外した。日英、Languageの即時反映とEsc、ファイル行からの復帰、名前と読み込みフラグ、診断・初回と倍率変更からの復旧、履歴と別起動を照合した。英語2×のAX矩形とLanguageの4画像、保存SPPと範囲WAVは先行と一致し、48 kHzのCore AudioでTrackTraceを再確認した。[Script Propertiesの受入](../development/macos-juce-retirement-native-script-properties-2026-12-05.md)

候補 `3809d73f…` で外部Style参照の本文から埋め込みpeerを外した。日英、Styleの取消しと別候補の確定、Measureの入力とスピン、診断・復旧、Undo／Redoと別起動を照合した。Measure 2の保存SGPと範囲WAVは先行と一致し、48 kHzで再演奏と停止を確認した。[外部Style参照の受入](../development/macos-juce-retirement-native-style-reference-2026-12-05.md)

候補 `99a06f93…` でVelocityのParameter Curve本文から埋め込みpeerを外した。日英、数値・Type・Start Mode・反転、画面外のAXからの一覧、4タブ、未知値と初回復旧、Undo／Redoと別起動を照合した。英語2×の欄・一覧と保存SGP・範囲WAVは先行と一致し、48 kHzで再演奏と自然終了を確認した。[VelocityのParameter Curveの受入](../development/macos-juce-retirement-native-parameter-curve-2026-12-05.md)

候補 `825801b1…` でEcho専用Parameter Curve本文から埋め込みpeerを外した。日英、時計・音楽時刻、混在の開始条件、Type、スピン、両方向の反転、初回復旧、履歴と別起動を照合した。先行一致の保存SGP・範囲WAVと48 kHzの再演奏を確認した。[Echo専用フォームの受入](../development/macos-juce-retirement-native-echo-curve-2026-12-05.md)

候補 `b7858e0d…` で共用Properties窓の外枠のJUCE継承を外し、埋め込み本文を表示時に接続した。Velocityのタブ往復とpeer切替、Script Routineの初回復旧と窓の位置・寸法、Echo警告の位置・フォーカス、Other DLSの先行一致BNP、Segment LinksのContainer Filesを照合した。範囲WAVは先行と全バイト一致し、48 kHzのCore Audioは欠落0件で自然終了した。[共用窓の本文接続と受入](../development/macos-juce-retirement-properties-window-content-2026-12-05.md)

候補 `316e1bf8…` でSegment Loopの本文から埋め込みpeerを外した。日英、有限とInfinite、両時間方式、スピン、負数警告、狭幅のスクロール、Info往復と初回・倍率変更からの復旧を確認した。保存SGPと範囲WAVは先行と一致し、48 kHzの再演奏は欠落0件で自然終了した。[Segment Loopの受入](../development/macos-juce-retirement-native-segment-loop-2026-12-05.md)

候補 `8c2c0006…` でSegment・Container・ToolGraphのInfo本文から埋め込みpeerを外した。日英、Version、複数行Information、GUIDの確定・取消しとProject参照、読取り専用のファイルパスと破損Version、初回と倍率変更からの復旧を照合した。保存SGP・COP・TGPと48 kHzの範囲WAVは先行と一致し、別起動で復元、Core Audioで自然終了した。[Infoの受入](../development/macos-juce-retirement-native-document-info-2026-12-05.md)

候補 `b40f1e4f…` でSegment Boundaryのラジオ配置の本文から埋め込みpeerを外した。日英、一覧とキー入力、Align・Cut Off・Timing、競合値の保持、タブ、初回と倍率変更からの復旧、履歴と別起動を照合した。保存SGP・範囲WAVは先行と一致し、48 kHzでAlignの再演奏を確認した。候補 `7464505e…` で押下中と解放後のフォーカスを先行に揃えた。[Segment Boundaryの受入](../development/macos-juce-retirement-native-segment-boundary-2026-12-05.md)

候補 `7b39e221…` でSegmentの先頭タブから埋め込みpeerを外した。日英、NameとIME、Lengthの両方式、Startと拍子グループ、埋め込みAudioPath、Initial Tempo、別文書、初回と倍率変更からの復旧、履歴と別起動を照合した。保存SGPと48 kHzの範囲WAVは先行と一致し、Core Audioで再演奏とStopを確認した。[Segmentの先頭タブの受入](../development/macos-juce-retirement-native-segment-overview-body-2026-12-05.md)

候補 `7cc5dc60…` で一般配置のSegment Boundaryと共用Track欄から埋め込みpeerを外した。日英、AlignとValid Start、Track Groups、競合値、一覧からのタブ往復、診断と初回・倍率変更からの復旧、履歴と別起動を照合した。SGPと範囲WAVは先行と一致し、48 kHzでAlignの再演奏と自然終了を確認した。[一般配置のBoundaryとTrackの受入](../development/macos-juce-retirement-native-segment-property-rows-2026-12-05.md)

候補 `65156e5d…` でParameter Control・Sequence・Styleの単一Track Group本文から埋め込みpeerを外した。Parameter Controlの日英1×／2×、32行、Esc、タブ往復、初回・倍率変更後の復旧、履歴と別起動を照合した。候補 `7b80920f…` でSequenceとStyleの見出しフォーカスを合わせ、それぞれ押下とReturnで確定する動作、親窓と独立一覧の診断を再試験した。3つの保存SGPと48 kHzの範囲WAVは先行と一致し、Core Audioの発音と停止を確認した。[単一Track Groupの受入](../development/macos-juce-retirement-native-single-track-group-2026-12-05.md)

候補 `7b80920f…` でParameter ControlのObjectから埋め込みpeerを外した。Echoの日英1×／2×、Waves Reverbの読取り値、Echo参照欠落、診断と初回・倍率変更からの復旧、Velocity Targetの確定・取消し・履歴と別起動を確認した。保存SGPと48 kHzのEchoの範囲WAVは先行と一致し、Core Audioで欠落0件の自然終了を確認した。[Objectの受入](../development/macos-juce-retirement-native-parameter-object-2026-12-05.md)

候補 `afad6bba…` で共用FlagsとStyle・Parameter CurveのEnable Play欄から埋め込みpeerを外した。日英のチェック・無効・Tab、押下とSpace、選択欄のEscとReturn、診断と初回・倍率変更後の復旧、履歴と別起動を照合した。SGPと48 kHz範囲WAVは先行と一致し、Core Audioでの再演奏とStopを確認した。候補 `7ecfeea4…` でSequenceの初回フォーカスを揃え、本文の全画素一致と保存・別起動を再試験した。[共用Flagsの受入](../development/macos-juce-retirement-native-track-flags-2026-12-05.md)

候補 `156cc5ae…` でChord・Chordmapの32グループとSequence Partから埋め込みpeerを外した。Chord系では最後の解除拒否、Group 32、履歴、診断と復旧、日英と別起動を確認し、共用Signpost・Scriptを再試験した。Sequence Partの日英、追加小節2→3の取消し・確定、フォーカス、診断と復旧、保存と別起動を照合した。3つの保存SGPは先行と一致し、同候補のSignpostでは範囲WAVの一致、48 kHzの発音と停止を確認した。[32グループ](../development/macos-juce-retirement-native-chord-track-groups-2026-12-05.md) · [Sequence Part](../development/macos-juce-retirement-native-sequence-part-pane-2026-12-05.md)

候補 `9e93290f…` でStyleのSeed Variations本文から埋め込みpeerを外した。日英、Enableと生成済み文書の無効状態、乱数生成とUndo、上限値と別起動、シート後のフォーカス、診断と初回・倍率変更からの復旧を照合した。保存SGP・48 kHz範囲WAVは先行と一致し、Core Audioで再演奏とStopを確認した。[Seed Variationsの受入](../development/macos-juce-retirement-native-style-seed-pane-2026-12-05.md)

候補 `9c8a6ce8…` でChord TrackのKey本文と12音の鍵盤を浮動窓に直接載せた。日英、狭幅のスクロールとAX、初回・倍率変更後の復旧、入力・履歴・別起動を確認した。先行と同じSGP・範囲WAV、48 kHzのDLS再演奏・Stop、Chordイベントの共用鍵盤とInversionを照合した。[Chord TrackのKey本文](../development/macos-juce-retirement-native-chord-track-key-2026-12-05.md)

候補 `5ce51408…` でTempo、Time SignatureとVar Switch Pointの本文から埋め込みpeerを外した。日英、拍子シート、混合チェック、TabとSpace、診断と復旧、履歴・保存と別起動を照合した。3フォームの英語2×の通常画面、保存SGPと範囲WAVが先行と一致し、48 kHzのCore Audioで各素材の再演奏と停止を確認した。[Tempo・Time Signature・Var Switch Pointの受入](../development/macos-juce-retirement-native-timing-and-switch-2026-12-05.md)

候補 `2badafef…` でPatternの音符とカーブのVariationsを浮動窓に直接載せた。日英、32欄、タブ、診断と復旧、履歴と別起動を確認した。英語2×の通常画面とAX、保存SGPと範囲WAVが先行と一致し、48 kHzのDLS再演奏・Stopを照合した。[Patternの音符・カーブのVariations](../development/macos-juce-retirement-native-pattern-variations-2026-12-05.md)

候補 `ac5b2a1b…` でSequence・PatternのNote(s)とCurve Resetを浮動AppKit窓に直接載せた。日英、Undo／Redo、別起動、診断・復旧とSequenceのAXスクロール、Resetの無効状態を確認した。英語2×の画面差を記録し、先行一致の保存SGP・範囲WAVと48 kHzの再演奏・停止を照合した。[Note(s)とCurve ResetのAppKit本文](../development/macos-juce-retirement-native-note-and-curve-reset-2026-12-05.md)

候補 `675b25ac…` でPatternのCurve(s)を浮動AppKit窓に直接載せた。日英と倍率変更、Typeの確定・Esc、上下・左右反転の履歴、別起動、先行一致のType一覧と診断PNG、保存SGP・範囲WAV、48 kHzの再演奏・停止を照合した。[PatternのCurve(s)とType一覧](../development/macos-juce-retirement-native-pattern-curve-2026-12-05.md)

候補 `9dba3464…` でSequenceのCurve(s)を浮動AppKit窓に直接載せた。日英のライブ端点編集、開始値の取得元、PChannel、CC番号とRPN、日英・倍率変更後の復旧、履歴・別起動、先行一致の保存RIFF・範囲WAVと48 kHzの再演奏を確認した。同じ候補でPatternのType一覧・両反転を再試験した。[SequenceのCurve(s)とController欄](../development/macos-juce-retirement-native-sequence-curve-2026-12-05.md)

候補 `fae8b738…` でTimelineとChordMapのChord Inversionを浮動AppKit窓に直接載せた。日英、倍率変更からの復旧、転回候補、Legal?、狭い窓のスクロール、別起動、先行一致のSGP・CDP・範囲WAVと48 kHzの試聴を確認した。[Chord Inversionと試聴](../development/macos-juce-retirement-native-chord-inversion-2026-12-05.md)

候補 `b18b78ff…` でTimelineとChordMapのChord/Scaleを浮動AppKit窓に直接載せた。日英、IMEの入力中と取消し、倍率変更からの復旧、和音名、異名同音、移調、鍵盤と追加欄、履歴と別起動、先行一致のSGP・CDP・範囲WAVと48 kHzのSignpost試聴を確認した。[Chord/Scaleの鍵盤と入力欄](../development/macos-juce-retirement-native-chord-scale-2026-12-05.md)

候補 `e58d0e54…` でBandイベントを浮動AppKit窓に直接載せた。日英の名称とIME確定、負のTick、拍所属、履歴と別起動、診断と復旧、独立RIFF、先行一致の範囲WAVと48 kHzの再演奏・停止を確認した。[Bandイベント本文](../development/macos-juce-retirement-native-band-event-pane-2026-12-05.md)

候補 `645040fa…` でBandのPChannelとDetails、独立Waveとプール内WaveのInfoを浮動AppKit窓に直接載せた。日英と復旧、楽器一覧・Other DLS、無効状態、IME、履歴・別起動、先行一致のSGP・BNP・DLP・WVPと範囲WAV、48 kHzの再演奏と試聴を確認した。Wave Infoの2枚の診断PNGとBand Instrument一覧は全画素一致した。[BandのPChannel・DetailsとWave Info](../development/macos-juce-retirement-native-band-wave-panes-2026-12-05.md)

候補 `b1f15834…` で独立WaveとDLSプール内WaveのCompression/Streamingを浮動AppKit窓に直接載せた。先読みとプリロール、無効状態、日英・倍率往復からの復旧、履歴と別起動、先行一致のWVP・範囲WAVと48 kHzの試聴、共用タブを使うInfoを照合した。[WaveのCompression/Streaming](../development/macos-juce-retirement-native-wave-streaming-pane-2026-12-05.md)

候補 `42aa600b…` で独立WaveとDLSプール内WaveのSampleを浮動AppKit窓に直接載せた。ループと選択長の固定、波形ドラッグと浮動窓のプレビュー、スライダー、履歴、別起動、先行一致のDLP・WVP・範囲WAVと48 kHz試聴を確認した。日本語Compression/Streamingの診断の最大チャンネル差は1だった。[Wave Sample](../development/macos-juce-retirement-native-wave-sample-pane-2026-12-05.md)

候補 `4f711242…` でDLS RegionのSample/Playbackを浮動AppKit窓に直接載せた。日英の継承・上書き、フォーカスと履歴、初回・倍率変更の障害復旧、別起動、先行一致のDLP・範囲WAV、48 kHzの再演奏と停止を確認した。先行版と幅が異なる数値欄をRegionとの統合候補で再照合する。[DLS Sample/Playback](../development/macos-juce-retirement-native-dls-playback-pane-2026-12-05.md)

候補 `e2e10da3…` でDLSのRegionとSample/Playbackを浮動AppKit窓へ直接載せた。英語と日本語でWave Link・上書き・履歴・別起動、先行一致のDLPと2本の範囲WAV、48 kHzの再演奏と停止を確認した。Sample/Playbackの数値欄を揃え、診断の最大チャンネル差は7だった。チャンネル一覧の画面、操作、専用診断PNGを確認した。[DLS Region](../development/macos-juce-retirement-native-dls-region-pane-2026-12-05.md)

候補 `4a46c237…` でMotifとLoopを浮動AppKit窓に直接載せた。日英で名前・長さ・数値行・有限ループ・履歴・別起動を照合し、先行一致のStyleとWAV、48 kHzのDLS演奏と停止を確認した。タブ・本文の寸法とスクロールをBoundary統合時に再照合する。[MotifとLoop](../development/macos-juce-retirement-native-motif-pane-2026-12-05.md)

候補 `6b125dbd…` で内蔵Pattern TrackのPattern本文を浮動AppKit窓に直接載せた。日英とIME、拍子シートの取消し、履歴・別起動、先行一致の保存SGPと範囲WAV、48 kHzの発音・停止を照合した。[内蔵Pattern](../development/macos-juce-retirement-native-pattern-track-pattern-2026-12-05.md)

候補 `6674075f…` で内蔵Pattern TrackのGroupとFlagsを浮動AppKit窓に直接載せた。日英でGroup 2とEnable Playオフの確定・取消し、履歴、別起動を確認した。保存SGPと設定前後の範囲WAVは先行版と全バイト一致した。[GroupとFlags](../development/macos-juce-retirement-native-pattern-track-group-flags-2026-12-05.md)

候補 `6b125dbd…` でMotifのBoundaryを浮動AppKit窓へ移し、旧Motifフォームを標準から外した。日英の候補・継承・Esc・履歴、先行一致のSTPとPlay Markerの範囲WAV、初回と倍率変更後の復旧を確認した。MotifとLoopの配置・スクロールを調整し、通常起動でPlay Marker前後の48 kHz再演奏と停止も確認した。[Motif Boundary](../development/macos-juce-retirement-native-motif-boundary-2026-12-05.md)

候補 `7eaa19fb…` で内蔵Pattern TrackのPartを浮動AppKit窓へ移し、旧全4タブのフォームを標準から外した。日英の数値、履歴と別起動、英語の候補・シート取消し後のフォーカス復帰、先行一致のSGPと範囲WAVを確認した。[Pattern Part](../development/macos-juce-retirement-native-pattern-track-part-2026-12-05.md)

候補 `6fdbd4ac…` でContainer・ToolGraphの名前、埋め込みContainerのInfoとFilesへの入口、Muteを浮動AppKit窓へ移した。日英の取消し・履歴・別起動、両方の埋め込み入口からのフォーカス復帰、先行一致のCOP・TGP・SGPと範囲WAV、Muteの48 kHz再演奏・停止を確認した。[名前欄とMute](../development/macos-juce-retirement-native-object-mute-panes-2026-12-05.md)

候補 `b8b8c1ff…` でTimelineのChordmap参照とDLS・Styleの文書案内を浮動AppKit窓に載せた。日英で2候補の取消し・割当・履歴と別起動、先行一致のSGPと範囲WAV、DLSとStyleの案内と診断を確認した。[Chordmapと補助Properties](../development/macos-juce-retirement-native-chordmap-reference-fallback-2026-12-05.md)

候補 `340baa3d…` で標準の浮動Properties共用窓から埋め込みpeerの生成経路を外した。英語・日本語の空表示と復旧、Wave・Parameterの編集、DLSとStyleの案内、Muteの保存と別起動、48 kHzの発音・停止を照合した。[共用窓からの撤去](../development/macos-juce-retirement-properties-window-peer-free-2026-12-05.md)

候補 `ef9056c3…` で独立子文書の横TimelineをAppKitの文書外枠へ直接載せた。日英の2文書と重ね順、共有・独立の編集、先行一致の診断PNGを確認した。計8試行で全操作が反映し、48 kHzの欠落は0件。横スクロールのp95は59.978〜69.651 msだった。JUCEのボタン描画から同じ面を再更新する呼び出しを外し、同じ入力列で再計測する。[直接配置と計時](../development/macos-juce-retirement-native-independent-timeline-surface-2026-12-05.md)

候補 `cc5b1ac2…` で主窓内メニューと最大化した子文書の3ボタンをAppKit窓へ直接配置し、見出しと一覧を使うJUCEの配置コンポーネントを外した。日英の開閉・フォーカスとmacOSメニューへの切替、初回失敗からの復旧、共有・独立での子文書操作とボタンの画素一致を確認した。浮動Propertiesから未使用の背景・スクロール表示を外し、7ケースを再試験した。[配置と受入](../development/macos-juce-retirement-native-main-menu-placement-2026-12-05.md)

候補 `10f90873…` で横Timelineのボタン描画からReskiaを再更新する呼び出しを外した。ルーラー、トラック選択、Wave、Mute、Compose Chordsと日英の子文書操作を再試験した。独立方式の計8試行で、横スクロール時の追加領域の描画は各24回から0回、入力から可視更新までのp95は60.078〜64.518 msから47.452〜48.616 msになった。候補の全操作が反映し、48 kHz再生の欠落は全試行で0件だった。[状態からの更新と再計時](../development/macos-juce-retirement-timeline-state-redraw-2026-12-05.md)

候補 `ce662ca5…` で音声の範囲書き出し中の進捗、取消しと行枠をAppKit主窓へ直接載せた。英語1×／2×でAX値の増加、初回失敗からの復旧、長時間の取消しと出力先の片付け、先行一致の48 kHz範囲WAVを確認した。[書き出し進捗の直接配置](../development/macos-juce-retirement-native-range-export-toolbar-2026-12-05.md)

候補 `4b30ea1e…` でステータス欄とドックガイドをAppKitの主窓へ直接載せた。日英の表示と初回復旧、英語の48 kHzの再生と停止、共有・独立のドック各12状態、英語のツールバーのドラッグ、範囲書き出しを再試験した。[主窓の提示と操作](../development/macos-juce-retirement-native-dock-and-status-placement-2026-12-05.md)

候補 `85f6cc05…` で横Timelineのイベント名のクリック範囲とドラッグ表示をReskiaの文字計測に揃え、比較版のLabelとTextButtonのフォント上書きを標準から外した。GrooveでEsc、時刻3,072→6,144と履歴、先行と同一の保存SGPを確認した。[イベント名の計測と保存](../development/macos-juce-retirement-native-timed-caption-hit-2026-12-05.md)

候補 `fd37e0fb…` でアプリのラベルに文字サイズを直接渡し、リンクマップにあるアプリ側73オブジェクトでJUCEの描画・文字・画像への直接参照が0件になったことを確認した。Band、ChordMap、Style、Pattern、DLS、Wave、ToolGraphのGUIを英語2×で、日本語のSignpostを1×で再試験した。JUCEのGUIモジュールは標準の静的リンクに残る。[ラベルと直接参照の監査](../development/macos-juce-retirement-native-caption-font-metadata-2026-12-05.md)

候補 `bf656441…` で11本のツールバーと最小化帯をAppKit主窓へ直接配置し、独立子文書のクリップと両方式の外枠入力を同じ窓に結び付けた。英語2×の全11本の座標、日英の再ドックと復旧、共有・独立の子文書2つ、7文書の最小化とAXスクロール、標準160件・比較159件のCTestを確認した。[配置と受入](../development/macos-juce-retirement-native-window-layout-anchor-2026-12-05.md)

候補 `36ff9613…` でドックしたProject Treeの行と枠・スクロール・メニュー・改名・幅調整をAppKit主窓に配置した。日英の行操作、フォルダーの移動・複製、文書名の保存と別起動、共有・独立のドック各12状態、標準160件・比較159件のCTestを照合した。[配置と受入](../development/macos-juce-retirement-native-docked-project-tree-placement-2026-12-05.md)

候補 `571585d0…` で共有子文書のタイトルと枠をAppKit主窓へ直接置いた。2文書の移動・リサイズ・重ね順・復元と閉鎖、先行と同じボタン座標と計155,344画素、日英の描画復旧と48 kHzの再生中のズームを確認した。編集本体には引き続きJUCEのホストを使う。[外枠移行と受入](../development/macos-juce-retirement-native-shared-document-chrome-2026-12-05.md)

候補 `6cffc0db…` で作業領域と子文書の背景色・影をAppKit主窓に置き、主窓状態、全画面、診断PNGとシートの親をそこから取得する。共有・独立の診断PNG各3,064,416画素、日英の移動・復旧・再生、全画面の別起動、Help、警告、2文書の保存と別起動を照合した。[背面の提示と主窓の受入](../development/macos-juce-retirement-native-workspace-underlay-2026-12-05.md)

候補 `9c172b70…` で独立方式の縦TimelineをAppKitの子文書外枠へ直接置いた。日英の重ね順、縦ルーラーメニュー、AXと初回復旧、後続候補でのTempo編集・Undo／Redo・保存と48 kHz再生を照合した。[縦Timelineの直接配置](../development/macos-juce-retirement-native-independent-vertical-surface-2026-12-05.md)

候補 `b978ed16…` で横TimelineのSequence用ピッチスクロールバーを操作部のAppKit層に置き、Timelineに覆われる回帰を修正した。英語2×・日本語900 ptの1×を共有・独立で開き、上下ボタンとつまみの画面、スクロールと復元、英語のつまみドラッグを確認した。[描画順と再試験](../development/macos-juce-retirement-native-sequence-scrollbar-overlay-2026-12-05.md)

同じ候補で、独立子文書へのドロップ先を作業領域の矩形から直接求めるようにした。浮動TreeからWaveを配置し、Esc、Undo／Redo、先行と同じ保存SGPと別起動を照合した。[ドロップ位置と受入](../development/macos-juce-retirement-native-workspace-drop-geometry-2026-12-05.md)

候補 `b978ed16…` の共有方式で横・縦の全8試行を再計時した。各試行でスクロール24回・ズーム14回が反映し、48 kHzの欠落と期限超過は0件。縦ズームp95は先行の51.283〜51.617 msから36.287〜37.695 msになった。横の試行差と独立方式は統合判定で再び照合する。[可視更新と音声](../development/macos-juce-retirement-shared-timeline-scrollbar-timing-2026-12-05.md)

候補 `54013fcd…` で座標取得と作業領域の提示判定をAppKitへ移し、浮動PropertiesとWave項目を主窓のコンテンツビューに関連付けた。日英の再ドック、Help、Propertiesの移動・リサイズ・Esc・別起動、Wave項目の別起動を照合した。[主窓座標と補助窓](../development/macos-juce-retirement-native-main-window-geometry-2026-12-05.md)

候補 `eddd16d2…` で全11ツールバーとProject Treeの浮動窓を主窓のコンテンツビューへ関連付け、JUCEコンポーネント継承と埋め込みpeerの予備経路を標準から外した。日英の浮動・再ドックと全11本の先行一致のドック座標を確認した。[浮動窓の親と受入](../development/macos-juce-retirement-native-floating-palette-owner-2026-12-05.md)

候補 `8bd13512…` で主窓のpeerを外し、共有方式のpeerを文書の編集入力に限定した。日英の主窓、両方式の2文書とキー操作、浮動ドック、Sequenceのピッチ用スクロールと48 kHz再生を照合した。独立方式では各子文書の編集peerが残る。[主窓と編集入力の分離](../development/macos-juce-retirement-native-window-editor-host-2026-12-05.md)

候補 `f8589a3d…` で設定とイベント窓の親・画面範囲をAppKitへ移し、ドックしたProject TreeをMainのJUCE子コンポーネントから外した。日英の窓と浮動・再ドック、Script RoutineとSegment Triggerの時刻操作と履歴、TransitionのHost → Bridge → Secondと48 kHzの自然終了、Sequenceのスクロールを照合した。[補助窓と画面範囲](../development/macos-juce-retirement-native-window-owners-and-screens-2026-12-05.md)

候補 `0f3553f8…` で標準のMainからJUCE `Component` 継承を外し、AppKitのコンテンツ寸法と非同期の弱参照へ接続した。両方式の2文書とキー・スクロール操作、日英の主窓と再ドック、新規Segment、StylePlayer、終了時の保存確認、48 kHz再生を照合した。[Mainと編集入力の境界](../development/macos-juce-retirement-native-main-controller-2026-12-05.md)

同じ候補の横・縦Timelineを共有・独立で計16試行し、各試行のスクロール24回とズーム14回が反映した。48 kHzの外部callback欠落、期限超過、ルーティング欠落は各0件。独立方式の横ズームp95は先行の62.380〜67.880 msから55.702〜60.602 ms、共有方式の縦スクロールp95は42.450〜45.689 msから39.123〜40.110 msになった。[両方式の可視更新](../development/macos-juce-retirement-native-main-controller-2026-12-05.md#timelineの可視更新)

候補 `d2f74a00…` で子文書の寸法制約から `ComponentBoundsConstrainer` を外し、独立子文書と音符配色の画面範囲をAppKitから取得する。負座標と境界値を含む65,536件が旧制約と一致した。日英の窓、共有・独立の子文書と48 kHz再生、音符配色の取消し・履歴・先行一致の保存と別起動を照合した。[寸法制約と画面範囲](../development/macos-juce-retirement-native-editor-screen-geometry-2026-12-05.md)

候補 `0932fe5f…` で製品固有の旧メニュースタイルを比較構成へ移し、標準の製品オブジェクトの旧メニュー型への直接参照は0件となった。日英の主窓メニュー、Wave項目、共有・独立のSequenceとMuteのスクロールバーを再確認した。JUCE GUIのリンクは編集中のコンポーネントと入力の退役工程に引き継ぐ。[配色の共用と旧メニュー型参照の監査](../development/macos-juce-retirement-native-editor-palette-2026-12-05.md)

候補 `6d95a0f6…` で主窓と浮動PropertiesがAppKit窓を直接所有し、JUCEコンポーネントを埋め込む窓所有クラスを比較構成へ移した。共有入力の接続を分け、日英の主窓、両方式の文書切替・Sequenceのスクロール・48 kHz再生、Propertiesの描画復旧と位置の別起動復元を照合した。[AppKit窓の所有と復元](../development/macos-juce-retirement-native-window-lifecycle-2026-12-05.md)

候補 `cd38ad20…` で作業領域の配置・選択・重ね順の管理からJUCEコンポーネント継承を外した。両方式の文書切替・リサイズ、ピッチ用スクロール、48 kHz再生と停止、日本語の主窓、浮動Propertiesの復旧を照合した。共有文書の入力と独立子文書の編集用peerを引き継ぐ。[作業領域と編集入力](../development/macos-juce-retirement-native-workspace-controller-2026-12-05.md)

候補 `384d09ae…` でProject Treeの行ドラッグの対象窓と手前の文書をAppKitの配置から決める。両方式のWave配置・範囲外の拒否・Esc・履歴・別起動、Tree内の移動と複製、日英の復旧とSequenceの上下ボタン・つまみを照合した。[行ドラッグと作業領域の重ね順](../development/macos-juce-retirement-native-tree-drop-routing-2026-12-05.md)

候補 `e7f61b42…` で標準版のアプリケーションコマンドを分離した。旧コマンド管理・ターゲット・キーマップへの直接参照は製品のコンパイル出力81オブジェクトで0件。日英のメニュー、Settingsのショートカット、WaveとDLSのPCMボタン、DLSの48 kHz試聴と別起動を照合した。編集部品のキー入力とGUIのリンクを引き継ぐ。[コマンドとショートカット](../development/macos-juce-retirement-native-application-commands-2026-12-05.md)

候補 `a06a731c…` で独立子文書の前面切替にAppKit主窓のレスポンダーを使い、各独立文書のJUCEグローバルフォーカス通知を外した。共有と独立の文書切替、F1とHelpからの復帰、Propertiesの描画復旧と位置復元、Sequenceのスクロール、48 kHz再生、独立方式でWaveの配置・履歴・別起動を確認した。[独立子文書のフォーカス](../development/macos-juce-retirement-native-editor-responder-2026-12-05.md)

同じ候補と先行 `cd38ad20…` で横・縦Timelineを18試行計時した。候補の共有・縦で最初の1試行にAppKitの受信記録がない入力が2件あり、追加試行では24回すべて反映した。ほかの試行のスクロール24回、全試行のズーム14回と48 kHz再生の欠落0件を確認した。共有の横スクロールは候補が44.652–46.762 ms、独立の縦スクロールは39.420–43.986 msだった。描画・提示工程の内訳を保管し、統合候補の比較に引き継ぐ。[Timelineの可視更新](../development/macos-juce-retirement-native-editor-responder-2026-12-05.md#timelineの可視更新)

候補 `604903e3…` で読み取り専用の参照Segmentから独立方式のpeerを外し、既存のTimelineをAppKitの子文書へ直接載せた。日英で編集用文書との切替と参照Projectの閉鎖を確認し、英語2×の参照本文は先行と全画素一致した。共有方式の参照文書でもキーで切り替えられる。標準版のコマンド記述を製品側の型に移し、製品オブジェクトのJUCEコマンド記述・管理への外部参照は0件。続いて編集を持つ子文書と共用入力のpeerを追う。[参照Segmentとコマンド記述](../development/macos-juce-retirement-native-reference-preview-2026-12-05.md)

候補 `4911d958…` で独立方式のContainer一覧をAppKitの子文書ホストに載せ、選択、スクロール、AXを移した。日英の42行、共有方式の回帰、参照プロパティと一覧への復帰、改名・別起動、初回描画からの復旧を照合した。英語2×の行と背景は先行の2,477,140画素と一致した。[Container一覧の受入](../development/macos-juce-retirement-container-designer-2026-12-02.md#2026-12-05の独立container一覧)

候補 `5561c684…` で単独COPの独立方式から埋め込みpeerを外し、名前、チェック、操作ボタンと状態のAXをAppKitへ接続した。日英のキーと別起動、共有と埋め込みの回帰、先行一致のCOP・SGP、Primary割当と48 kHzの試聴を照合した。次は他の編集用子文書で共用表・操作部品のAppKit入力と文書ホストを接続する。[独立Container文書の受入](../development/macos-juce-retirement-container-designer-2026-12-02.md#2026-12-05の独立container文書)

候補 `b7c5e1ac…` で独立Scriptのルーチン一覧をAppKitへ直接載せた。日英の選択・スクロール・実行、Message WindowとF1 Helpを閉じた後のフォーカス復帰、英語2×の本文7状態の先行一致、日本語の描画復旧、共有方式と48 kHz試聴を照合した。続いて変数表の行・セルと入力を移す。[独立Scriptのルーチン一覧](../development/macos-juce-retirement-script-routine-list-2026-12-04.md#2026-12-05の独立子文書)

候補 `fcf77e9c…` で独立Scriptの変数表をAppKitへ直接載せた。日英で名前選択と値編集、両補助窓からのフォーカス復帰、描画失敗からの復旧を確認した。英語2×の見出し・本文3状態が先行と全画素一致し、共有方式と48 kHzの試聴を再確認した。次はSourceと操作ボタンを同じAppKit子文書へ載せ、独立Scriptの埋め込みpeerを外す。[独立Scriptの変数表](../development/macos-juce-retirement-script-routine-list-2026-12-04.md#2026-12-05の独立変数表)

候補 `2d6e375e…` で独立Script文書の埋め込みpeerを外した。日英のSourceとF1、IME取消し、先行一致の表示、独立・共有で同じSPPの保存と別起動、外部Source、48 kHzの試聴、両方式のSequenceとMuteスクロールを照合した。次は単独のWave Track文書を既存のAppKit本文に接続する。[独立Script文書の受入](../development/macos-juce-retirement-script-designer-2026-12-02.md#2026-12-05の独立script文書)

候補 `752a123b…` で独立Wave Track文書の埋め込みpeerを外した。日英・共有の空Partと4タブ、入力とF1、先行一致のSGP・Undo／Redo・別起動、浮動Properties、同一の範囲WAVと48 kHzの再生・停止を照合した。続いてToolGraphの独立PChannel Group一覧と割当表の連動をAppKitへ接続する。[独立Wave Track文書の受入](../development/macos-juce-retirement-wave-track-surfaces-2026-12-02.md#2026-12-05の独立wave-track文書)

候補 `edbca810…` で独立ToolGraphのPChannel Group一覧をAppKitへ直接載せ、割当表との縦スクロール連動を接続した。日英と共有の選択・グループ編集、空一覧のメニュー、先行一致の一覧本文、TGP・Undo／Redo・別起動と範囲WAV、48 kHzの試聴を照合した。次はTool Paletteのドラッグを同じAppKit子文書へ接続する。[独立ToolGraphのPChannel Group](../development/macos-juce-retirement-toolgraph-pchannel-groups-2026-12-01.md#2026-12-05の独立pchannel-group一覧)

候補 `2920f5d8…` で独立ToolGraphのTool Paletteの選択・キー・ドラッグをAppKitの子文書へ接続した。日英と共有で枠外・Esc・ドロップと保存・別起動、Returnとダブルクリック、英語2×の行とドラッグ像の画素一致、48グループの縦移動、先行と同じ範囲WAVと48 kHz再生・Stopを確認した。続いてAudioPathのEffect Paletteを移す。[独立Tool Palette](../development/macos-juce-retirement-toolgraph-palette-2026-12-01.md#2026-12-05の独立tool-palette)

候補 `f77a4c13…` で独立AudioPathのEffect Paletteの選択・キー・ドラッグをAppKitの子文書へ接続した。日英と共有で挿入位置・取消し・履歴・別起動を照合し、挿入窓からルーティング表へのフォーカス復帰、英語2×の先行一致の表示、同じ範囲WAV、48 kHzの再生と停止を確認した。続いてToolGraphの割当セル入力を移す。[独立Effect Palette](../development/macos-juce-retirement-audiopath-effect-palette-2026-12-01.md#2026-12-05の独立effect-palette)

候補 `c6e89c75…` で独立ToolGraphの割当セルへAppKitのマウス・キー・AXを接続した。日英と共有の保存・履歴・別起動、PartialからOn、10列目、48グループの縦同期、メニューとPropertiesからのフォーカス復帰を照合した。英語2×の2セル・4状態は全画素一致し、同じ範囲WAVと48 kHzの再演奏を確認した。次は独立方式のセル配置と描画からJUCEのボタンを外す。[独立割当セルの入力](../development/macos-juce-retirement-toolgraph-matrix-table-2026-12-04.md#2026-12-05の独立割当セル入力)

候補 `e3350b77…` で独立方式の割当セルをレイアウトと割当値から直接描き、同じ座標をAppKitの入力とAXに使うようにした。日英と共有のセル編集、Partial、10列と48グループ、Tool Paletteのドロップ、先行と全画素一致のセルと同じTGP・範囲WAV、48 kHzの再演奏を確認した。続いて割当表の横・縦スクロールバーをAppKitへ接続する。[独立割当セルの配置と描画](../development/macos-juce-retirement-toolgraph-matrix-table-2026-12-04.md#2026-12-05の独立割当セルの配置と描画)

候補 `8694f3c2…` で独立ToolGraphの割当表の横・縦スクロールバーをAppKitへ接続した。日英の矢印操作・つまみ・左右連動と復旧、英語2×の先行と全画素一致の横・縦バー、同じTGPと範囲WAV、48 kHzの再生を確認した。同候補で共有・独立のSequenceとMuteのバーを再試験した。次は割当表の列見出しの入力を移す。[割当表のスクロールバー](../development/macos-juce-retirement-toolgraph-matrix-table-2026-12-04.md#2026-12-05の独立割当表スクロールバー)

候補 `356c8760…` で独立ToolGraphの列見出しと二つの区切り線をAppKit入力へ移した。日英・共有方式で列の取消し、並べ替えと履歴、空表からの復元とTGP保存を照合した。日英の独立方式で区切り操作のEsc、確定と別起動後の両幅を確認した。範囲WAVは先行と一致し、48 kHzのCore AudioでDLS出力と2回の停止を照合した。独立ToolGraphをAppKit文書枠へ直接載せる作業へ進む。[独立列見出しと区切り線](../development/macos-juce-retirement-toolgraph-matrix-table-2026-12-04.md#2026-12-05の独立列見出しと区切り線)

候補 `3fb00f56…` で独立ToolGraphのTGPから埋め込みpeerを外した。日英の列・グループ・Palette、Tab、名前、モーダルとHelpのフォーカスを照合した。スクロールバーと列の画素、保存TGPと範囲WAVは先行と一致した。別起動と48 kHzのCore Audioを確認し、同候補で共有・独立のSequenceとMuteのバーを再試験した。埋め込みToolGraphの3入口へ展開する。[独立ToolGraphの文書枠](../development/macos-juce-retirement-toolgraph-designer-2026-12-02.md#2026-12-05の独立toolgraphのappkit文書枠)

候補 `51d94b2c…` でSegment直下、独立AudioPath内、Segment内AudioPathのToolGraphから埋め込みpeerを外した。独立TGPを含む4入口の保存先と別起動、日英IME、割当、前後移動ボタンのUndo／Redoを照合した。同候補で独立AudioPathのルーティング表の列見出しをAppKit入力へ接続した。日英の変更・Esc・フォーカス、先行と一致した英語の画素、Paletteの保存と範囲WAV、48 kHzのCore Audioを確認した。AudioPathの表のスクロール入力へ進む。[埋め込みToolGraphと文書履歴](../development/macos-juce-retirement-toolgraph-designer-2026-12-02.md#2026-12-05の埋め込みtoolgraphと文書履歴) · [AudioPathの列入力](../development/macos-juce-retirement-audiopath-routing-table-2026-12-04.md#2026-12-05の独立ルーティング表の列入力)

候補 `078e0e8a…` で独立AudioPathのルーティング表の縦・横スクロールバーをAppKitへ接続した。48行で日英の矢印とつまみ、狭い子窓の横移動、日英の先頭復帰、描画障害からの復旧とProjectファイルの保持を確認した。列とPaletteの操作、保存AUPと範囲WAV、48 kHzのCore Audioを再試験した。Paletteの区切り線とルーティング表の入力へ進む。[独立ルーティング表のバー](../development/macos-juce-retirement-audiopath-routing-table-2026-12-04.md#2026-12-05の独立ルーティング表のスクロールバー)

候補 `f5606024…` で独立AudioPathのEffect Palette区切り線をAppKit入力へ接続した。日英の幅・座標、Escと復元、共用したToolGraphの左右と別起動、AudioPathの列とPaletteを再試験した。次はEffects Listの配置と入力を移す。[Effect Paletteの区切り線](../development/macos-juce-retirement-audiopath-routing-table-2026-12-04.md#2026-12-05のeffect-paletteの区切り線)

候補 `adbb4e83…` でEffects Listの文字と幅を描画・入力・AX・ドラッグ表示で共用した。独立AudioPathでは効果をクリックしたときに表のフォーカスを復元し、日英の並べ替え・Undo／Redo・別起動を確認した。共有ウィンドウ、行の接続解除、Paletteからの挿入も再試験した。英語2×で比較した6状態の画素、保存AUPと範囲WAVが先行候補と一致した。次は独立AudioPathのルーティング表の行入力を移す。[Effects Listの配置と文書履歴](../development/macos-juce-retirement-audiopath-routing-table-2026-12-04.md#2026-12-05のeffects-listの配置と文書履歴)

候補 `0311f168…` で独立AudioPathのルーティング行をAppKitの入力とAXに接続した。日英の効果編集・ドラッグ・履歴、48行の縦と狭い窓の横スクロール、効果名の別起動、先行と一致する画素・AUP・範囲WAVを確認した。ReturnでBusesを開きEscで閉じると名前欄へ移ることを確認した。文書peerを外す候補にシートを開いた行への復帰を入れ、StandaloneとSegment内の両入口で追試する。[ルーティング行入力と引継ぎ](../development/macos-juce-retirement-audiopath-routing-table-2026-12-04.md#2026-12-05の独立ルーティング表の行入力)

候補 `112a8f62…` で独立方式の単独AUPとSegment内AudioPathをAppKit文書枠へ置き、埋め込みpeerを外した。日英の名前欄・IME・正しい所有ファイルへの保存と別起動、表とPaletteのTab往復、Buses取消し後の行フォーカス、効果の移動とUndo／Redo、先行と一致する画素・AUP・範囲WAV、48 kHzの再演奏を確認した。共有・独立のSequenceとMuteのスクロールを同じ候補で再試験した。次はBandのPChannel表の入力と親ビューポートへ進む。[AudioPathの文書枠](../development/macos-juce-retirement-audiopath-routing-table-2026-12-04.md#2026-12-06の独立audiopathの文書枠) · [SequenceとMuteの再試験](../development/macos-juce-retirement-native-sequence-scrollbar-overlay-2026-12-05.md#2026-12-06の再試験)

候補 `28535f4b…` で独立BandのPChannel表の列見出しと表示範囲内のスクロールバーをAppKit入力へ接続した。英語2×で列幅変更・Esc・行フォーカスと縦の矢印を照合し、日本語1×では狭い埋め込みBandの外側スクロールと初回描画障害からの復旧、保存・別起動・48 kHz再演奏を確認した。画像の差は比較した行の右端18 ptに収まり、保存BNPとSGPは先行と全バイト一致した。行と親ビューポートへの移行を継続する。[Bandの列見出しとバー](../development/macos-juce-retirement-band-column-table-2026-12-04.md#2026-12-06の独立bandの列見出しとバー)

候補 `11bf5be8…` で独立BandのPChannel行をAppKitへ置いた。行とセルを表および親ビューポートでクリップし、キー選択、Delete／Undo、スクロールと狭い表示でのAXを確認した。日英の可視行の画素、保存BNP／SGPは先行と一致し、別起動の編集値と48 kHz再演奏を確認した。AudioPathの列入力も再試験した。BandのミキサーとDLS鍵盤のポインター入力へ進む。[Bandの行入力](../development/macos-juce-retirement-band-column-table-2026-12-04.md#2026-12-06の独立bandの行入力)

候補 `d5b36bd3…` で独立BandのミキサーとDLS鍵盤をAppKitのポインター入力へ接続した。日英で右クリック、ドラッグのEsc取消しと確定、先行と一致する画素と保存BNP／SGP、別起動と48 kHz再演奏を確認した。狭い窓で一部だけ表示されるスクロールバーと、親ビューポート・ボタンの移行を継続する。[BandミキサーとDLS鍵盤](../development/macos-juce-retirement-band-column-table-2026-12-04.md#2026-12-06の独立bandのミキサーとdls鍵盤)

候補 `ebabfb6e…` で独立Bandのスクロールバーが親ビューポートで一部隠れてもAppKit入力を使うようにした。低い作業領域で233→185 ptに切り詰められた縦レールのホイール0→21→0と、Projectの保持を確認した。共有・独立のSequenceとMute、独立AudioPathの横と日本語の縦バーを同じ候補で再試験した。Bandの親ビューポートとボタンへ進む。[Bandの部分表示されたバー](../development/macos-juce-retirement-band-column-table-2026-12-04.md#2026-12-06のbandの部分表示されたバー)

候補 `557a579c…` で独立Bandの親スクロールバー、操作ボタンとラベルのAXをAppKitへ接続した。矢印の0→16→0、表とボタンのTab往復、Returnで開いたPChannelダイアログからEscで元のボタンへの復帰を確認した。日本語のDLS鍵盤の座標、日英の保存BNP／SGP、別起動と48 kHz再演奏を照合した。Band文書の埋め込みpeerを外す作業へ進む。[Bandの親スクロールとボタン](../development/macos-juce-retirement-band-column-table-2026-12-04.md#2026-12-06のbandの親スクロールとボタン)

候補 `0f20ec40…` で独立方式の単独Band、SegmentのBandイベント、Style所有BandとMotif所有BandをAppKit文書枠へ載せた。全入口で埋め込みpeerの撤去、正しい所有ファイルへの保存と別起動を確認した。単独BandのDLS割当取消し、親ビューポートの背景ホイール、日英の編集と48 kHz再演奏を照合した。次はDLS Instrumentの入力と親ビューポートへ進む。[Band文書の4入口](../development/macos-juce-retirement-band-column-table-2026-12-04.md#2026-12-06の独立bandの文書枠)

候補 `9a7a343e…` で独立DLS Instrumentの鍵盤とエンベロープをAppKit入力へ接続した。数値欄を編集した後、エンベロープをクリックして文書のUndoへ戻る操作を日英で確認した。Regionメニュー、白鍵・黒鍵の48 kHz試聴とStop、日英の保存DLPと範囲WAVの先行一致を照合した。Instrumentの親ビューポートを移す。[DLS鍵盤とエンベロープ](../development/macos-juce-retirement-dls-instrument-panel-2026-12-02.md#2026-12-06の独立dlsの鍵盤とエンベロープ)

候補 `d3df13be…` で独立DLS Instrumentの親ビューポートの縦・横バーをAppKitへ移した。日英の720 ptで両軸の矢印、位置の復元と保存バイトを照合し、Instrumentの別起動と48 kHz試聴、共通部品を使う狭い独立Bandも再試験した。[DLS Instrumentの親スクロール](../development/macos-juce-retirement-dls-instrument-panel-2026-12-02.md#2026-12-06の独立dls-instrumentの親スクロール)

候補 `b6e9e6c7…` で独立DLS Wave PoolとCollectionの波形入力、Collectionの鍵盤をAppKitへ移した。日英と共有方式でPCMの範囲・削除・切り取り・貼り付け、ループ、履歴と別起動を照合した。先行と一致する保存DLP、日英の48 kHz試聴と停止を確認した。[Wave PoolのPCM入力](../development/macos-juce-retirement-wave-surfaces-2026-12-02.md#2026-12-06の独立dls-wave-poolのpcm入力) · [Collectionの波形と鍵盤](../development/macos-juce-retirement-dls-collection-2026-12-02.md#2026-12-06の独立collectionの波形と鍵盤)

候補 `4e556fcb…` で独立DLS Wave Poolの横バーと倍率ボタンをAppKitへ移した。日英で倍率に応じたキー・矢印とフォーカス、同じPCM保存と別起動を確認した。共用する狭いDLS・Bandと、Sequence・Muteの上下矢印も再試験した。[Wave Poolのズームと横バー](../development/macos-juce-retirement-wave-surfaces-2026-12-02.md#2026-12-06の独立dls-wave-poolのズームと横スクロール)

候補 `be3a1d08…` でDLSの独立文書をAppKit文書枠へ直接載せ、Instrument・Collection・Wave Poolの埋め込みpeerを外した。日英と単独DLP、入力とタブ順、メニュー取消し、親スクロール、PCM・履歴と別起動を照合した。先行一致の保存DLPと範囲WAV、48 kHzの試聴と停止を確認した。[DLS Instrument](../development/macos-juce-retirement-dls-instrument-panel-2026-12-02.md#2026-12-06のdls文書枠とinstrumentの操作部) · [単独DLPとCollection](../development/macos-juce-retirement-dls-collection-2026-12-02.md#2026-12-06の直接appkit文書枠と単独dlp)

同じ候補 `be3a1d08…` で、独立ChordMap Paletteの行入力とドラッグをAppKitへ移した。日英のドラッグとEsc、先行一致のCDPと画素、48 kHzの再演奏・Stopと範囲WAVを照合した。グラフとSignpost表の入力を継続する。[ChordMap Palette](../development/macos-juce-retirement-chordmap-graph-2026-12-02.md#2026-12-06の独立chordmap-palette)

候補 `cb3c1096…` で独立ChordMapグラフの背景をAppKitのポインター・キー入力へ移した。日英の右クリック、Insert・Delete・Undo、矩形取消し、節点・接続・Paletteを再試験した。DetailsとPathの往復、先行と一致するCDP・画素・範囲WAV、48 kHz再演奏を照合した。[ChordMapグラフ背景](../development/macos-juce-retirement-chordmap-graph-2026-12-02.md#2026-12-06の独立chordmapグラフ背景)

候補 `54195b1c…` で独立Chord Pathの節点と接続口をAppKitへ移した。日英のドラッグ・AX・Esc、先行一致のCDPと同じ操作列の画素、別起動の範囲WAVと48 kHz再演奏を照合した。Signpostの表入力と外側の操作部へ進む。[節点と接続口](../development/macos-juce-retirement-chordmap-graph-2026-12-02.md#2026-12-06の独立chordmap節点と接続口)

候補 `ad1f0823…` で独立ChordMapのSignpost表のセル入力をAppKitへ移した。浮動Propertiesから戻る最初のクリックでCadence欄を操作できるようにした。日英と共有方式、Group A、新規作成、Cadence、履歴と別起動を確認し、先行と一致するCDP・画素・範囲WAV、48 kHz再演奏を照合した。Chord PathとDetailsの外側のスクロールバー、境界の取っ手とDetailsの操作部へ進む。[独立Signpost表](../development/macos-juce-retirement-signpost-table-2026-12-04.md#2026-12-06の独立signpost表の入力)

候補 `bae93725…` で独立ChordMapのPath下端、グラフ両軸、DetailsフォームのレールをAppKitへ接続した。日英と共有方式、矢印・ページ送り・ドラッグ・キー、狭いフォームと初回描画からの復旧を確認した。先行と同じスクロール位置、Projectの保持、範囲WAVと48 kHz再演奏を照合した。ペイン境界の取っ手とDetailsの操作部を続ける。[独立ChordMapのスクロールバー](../development/macos-juce-retirement-chordmap-graph-2026-12-02.md#2026-12-06の独立chordmapスクロールバー)

候補 `a1030fa7…` で独立ChordMapのペイン境界の操作をAppKitへ移した。日英のドラッグ、Esc、キーとAX、Details往復後の幅、共有方式と共通部品を使うAudioPath・ToolGraphを照合した。同じ操作列の画素とProjectの保持を確認した。Detailsの入力と独立文書の埋め込みpeerを続ける。[独立ChordMapの仕切り](../development/macos-juce-retirement-chordmap-graph-2026-12-02.md#2026-12-06の独立chordmapの仕切り)

候補 `56351061…` で独立Map Detailsの選択欄・操作ボタン・テキスト欄をAppKitへ接続した。日英、共有方式、Tab・Esc・Return、接続先とCadence、履歴・保存・別起動、狭いフォーム、候補一覧の診断と初回復旧を照合した。先行と一致する保存CDP、画素・診断PNGと範囲WAV、48 kHz再演奏を確認した。和声鍵盤、Detailsの節点入力と埋め込みpeerを続ける。[独立Map Detailsの入力](../development/macos-juce-retirement-chordmap-details-2026-12-02.md#2026-12-06の独立map-detailsの入力)

候補 `3c2ad2be…` で和声鍵盤とDetailsの節点をAppKit入力へつなぎ、独立ChordMap文書の埋め込みpeerを外した。日英・単独CDP・共有方式、節点と接続、PaletteとSignpost、和声の編集・履歴と別起動を照合した。同じ操作列の鍵盤の画素とAX、先行に一致する保存CDP・範囲WAV、48 kHz再演奏、BandとDLSの親スクロールを確認した。独立Style DesignerのPatterns・Motifsから続ける。[ChordMapの直接AppKit表示](../development/macos-juce-retirement-chordmap-graph-2026-12-02.md#2026-12-06のchordmap文書の直接appkit表示)

候補 `55498786…` で独立Style DesignerのPatterns・MotifsをAppKitの行入力へ移した。Return、ダブルクリック、右クリックとShift＋F10、日英と共有方式、先行に一致する表の画素・保存STP、別起動と48 kHzのMotif再演奏を照合した。Style Designer本体の操作部と埋め込みpeerを続ける。[独立Style一覧](../development/macos-juce-retirement-style-column-tables-2026-12-04.md#2026-12-06の独立style一覧の入力)

候補 `03db6009…` でStyle DesignerのTempo・Settings・BandsをAppKitの文書枠へつなぎ、埋め込みpeerを外した。日英、共有方式、Bandsのメニューと履歴・保存・別起動、48 kHzのMotif再演奏とS4の範囲WAVを照合した。同候補でPatternのVariation CompatibilityをAppKit入力へ移し、チェック編集、縦横スクロール、先行一致の画素・保存STP、別起動と日本語の復旧を確認した。Pattern／Motifのロールと操作部、専用Variation Choices文書を続ける。[Style Designer](../development/macos-juce-retirement-style-designer-2026-12-02.md#2026-12-06のstyle-designerの直接appkit表示) · [Variation Compatibility](../development/macos-juce-retirement-style-column-tables-2026-12-04.md#2026-12-06の独立variation-compatibilityの入力)

候補 `d057e13e…` で独立Pattern／MotifのピアノロールをAppKit入力へつないだ。音符の追加、ドラッグ、Esc、履歴と別起動、右クリックとOption＋Returnを確認した。同じ編集列で先行と一致する画素・保存値を照合し、横SequenceとMuteの縦スクロールバーを共有・独立方式で再試験した。ピアノロールの軸と拡大ボタン、フォームを続ける。[独立Pattern Roll](../development/macos-juce-retirement-pattern-roll-2026-12-02.md#2026-12-06の独立pattern-rollの入力) · [Sequence縦バーの回帰](../development/macos-juce-retirement-native-sequence-scrollbar-overlay-2026-12-05.md#2026-12-06の再試験)

候補 `70fd4478…` で独立Pattern／Motifのピッチ・時刻・縦フォームのバーとピッチ拡大をAppKitへ移した。日英と共有方式、負の時刻を含む矢印の往復、狭いフォーム、Patternで先行に一致する画素、入力STPの保持を確認した。Patternの保存値とS4範囲WAVが先行に一致した。文書の編集・試聴ボタンとフォームの入力を続ける。[スクロールバーと拡大](../development/macos-juce-retirement-pattern-roll-2026-12-02.md#2026-12-06のpatternとmotifのスクロールバー)

候補 `0522bc7f…` で独立Pattern／Motifの編集・試聴ボタン、チェック欄とPartの折畳みをAppKitへ移した。Variationの無効化とNote Membership、履歴、先行一致の保存STP、48 kHz試聴とStop、S4範囲WAVを照合した。フォーム・選択欄とロール上部のVariationボタン、文書の埋め込みpeerを続ける。[PatternとMotifの操作ボタン](../development/macos-juce-retirement-pattern-motif-designer-2026-12-02.md#2026-12-06の独立patternとmotifの操作ボタン)

候補 `11998a5f…` で独立Pattern／Motifのフォーム・選択欄・VariationボタンをAppKitへつなぎ、埋め込みpeerを外した。日英・共有方式、Tab、単独選択、表と音符編集、先行一致の画素とSTP、別起動、48 kHzの試聴とS4範囲WAVを照合した。Segment内蔵Patternの専用Variation Choicesの入力と文書peerへ進む。[PatternとMotifの直接AppKit表示](../development/macos-juce-retirement-pattern-motif-designer-2026-12-02.md#2026-12-06のpatternとmotifの直接appkit表示)

候補 `6da1206a…` で内蔵Patternの専用Variation Choicesの行・セルをAppKit入力へ移した。日英・共有方式、ドラッグ取消し、行コピー・貼り付け、IMA、Shift＋F10、先行一致のSGP・独立RIFF検査、別起動と48 kHz再演奏、S4範囲WAVを照合した。両軸の操作と埋め込みpeerを続ける。[専用Variation Choicesの入力](../development/macos-juce-retirement-embedded-variation-choices-2026-12-03.md#2026-12-06の専用variation-choicesのappkit入力)

候補 `f3c9e741…` で専用Variation Choicesの両軸をAppKitへ移し、埋め込みpeerを外した。日英と共有方式、狭幅、Shift＋F10、IMAの別起動、先行一致の画素とSGP、診断、48 kHz再演奏・Stopと範囲WAVを照合した。グリッドのキーによるスクロールとフォーカスを続ける。[専用Variation Choicesの直接AppKit表示](../development/macos-juce-retirement-embedded-variation-choices-2026-12-03.md#2026-12-06の専用variation-choicesの直接appkit表示)

候補 `4de2ede5…` で専用Variation Choicesのキースクロールとフォーカスを接続した。日英でEnd→Homeと左右の往復、メニューの取消し、同じSGPの保持と編集・別起動、48 kHz再演奏・Stop、範囲WAVを照合した。独立Wave文書の波形入力へ進む。[専用Variation Choicesのキースクロール](../development/macos-juce-retirement-embedded-variation-choices-2026-12-03.md#2026-12-06の専用variation-choicesのキースクロール)

候補 `abae5d96…` で独立Wave文書の範囲選択、ループ境界、Escと右クリック・Shift＋F10をAppKitにつないだ。独立・共有方式と先行候補で同じWVPを照合し、狭い日本語画面での復旧、別起動でPCMの復元と48 kHzの試聴・Stopを確認した。操作部の横バー・ズーム・フォームと文書の埋め込みpeerを続ける。[独立Wave文書の波形入力](../development/macos-juce-retirement-wave-surfaces-2026-12-02.md#2026-12-06の独立wave文書の波形入力)

候補 `008f36e5…` で独立Wave文書の横バー、ズーム、操作ボタンとWave Toolsの欄をAppKitにつないだ。日英のTab・左右キー・Home／Endと矢印、共有方式、先行一致のWVP、別起動の48 kHz試聴、初回・倍率変更時の復旧を照合した。AppKit文書枠に直接載せた次の候補では、起動時の最大化に横バーを同期させてからループ編集を再試験する。[独立Wave文書の操作部](../development/macos-juce-retirement-wave-surfaces-2026-12-02.md#2026-12-06の独立wave文書の操作部)

候補 `83e34314…` で独立Waveの波形、操作部、フォームとメニューをAppKit文書枠に直接載せ、埋め込みpeerを外した。起動時の最大化に横バーを同期させ、日英のループ操作と先行一致のWVPを確認した。共有方式、Wave ToolsとStreamingの取消し・保存・別起動、同じPCMの書き出し、48 kHz試聴とStopを照合した。編集可能なTimelineの親バーと操作部へ進む。[独立Wave文書の直接AppKit表示](../development/macos-juce-retirement-wave-surfaces-2026-12-02.md#2026-12-06の独立wave文書の直接appkit表示)

候補 `d9b4003e…` で横Timelineの親の横バーと上下バーをAppKitへ移した。日英の単独Segmentと英語の2文書で矢印・ページ送り・Home／Endとフォーカスを照合し、SequenceとMuteの縦バーを共有・独立の両方式で再試験した。候補の横・縦の全操作が画面に反映し、48 kHzの欠落は0件だった。横の可視更新p95と、ルーラー・トラック見出しの入力を次の候補で照合する。[Timelineの親バーと再計時](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#文書の横バーと上下バー)

候補 `80fa7fd9…` で横TimelineのClock／Measureと見出し幅をAppKitへ移し、同じ範囲のバーの再描画を省いた。日英で切替と見出しのEsc・確定、英語のボタン画素一致、SequenceとMute、WaveとDLSの共用バーを照合した。横の可視更新では操作がすべて反映し、スクロールp95が短くなった。縦の反映数と、ルーラーの時間選択・メニューの入力を続ける。[ルーラーと見出し](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#clockmeasureとトラック見出し幅)

候補 `1b4b38f9…` で横Timelineのルーラーの時間選択・ドラッグ・Shift延長とメニュー・ホイールをAppKitへ移した。日英と共有方式、先行一致の画素、49個のMarkerの保存・履歴・別起動、横縦の可視更新と48 kHz再生を照合した。[ルーラーの受入](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#ルーラーの時間範囲)

候補 `94e898c4…` で独立方式の横Timelineの左端をAppKit入力へ移した。日英と共有方式でトラック選択・解除のドラッグ、ルーラー全選択とピッチのホイールを確認した。英語2×の左端の画素と、Sequence・Muteバーの矢印・つまみ・位置を先行と照合した。[トラック選択の受入](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#左端のトラック選択)

候補 `f8a2e9af…` で独立方式のSequence・CC・Pattern・Mute・Waveの開閉ボタンをAppKitへ移した。日英と共有方式の開閉・画素、Space・Return・AXPress、Patternの保存・Undo／Redo・別起動、下段Pattern CCからのフォーカス復帰を照合した。横縦の各24回のスクロールと14回のズームが反映し、48 kHzの欠落は0件だった。[開閉ボタンの受入](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#トラックとccの開閉)

候補 `be6ac0eb…` で独立方式の横SequenceのピッチバーをAppKitへ移した。日英のキーとホイール、2文書の矢印・つまみ、先行一致の位置・画素・共有方式と、親バーを再試験した。[ピッチバーの受入](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#sequenceのピッチバー)

候補 `45fa51e5…` で独立方式のMuteとWaveレイヤーのバーをAppKitへ移した。矢印・つまみ・Waveのホイール、先行一致の位置・画素と保存SGP、64 ptに切り抜いたピッチバー、日本語1×の初回失敗と英語2×の倍率変更後の復旧を照合した。[トラック内バーの受入](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#muteとwaveのトラック内バー)

候補 `a6e416bd…` で独立方式のSequenceと内蔵Patternのピアノロール・CCの高さ境界をAppKitへ移した。4種類の境界で12 pt・24 ptのドラッグと復元、英語2×の画素、日本語1×・共有方式を照合した。横縦の各24回のスクロールと14回のズームが反映し、48 kHzの欠落は0件だった。[高さ境界の受入](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#ピアノロールとccの高さ境界) · [再開地点](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#作業の再開地点)

候補 `1c563e79…` で独立方式のSequenceと内蔵Patternの楽器欄・Band actionsをAppKitへ移した。日英と共有方式、押下・Space・右クリックとEsc後のフォーカス、先行一致のメニュー画素を照合した。Organ 2の履歴・保存・別起動、先行一致の範囲WAVと48 kHzの自然終了を確認した。[楽器欄とBand actionsの受入](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#楽器欄とband-actions)

候補 `4d16454c…` で独立方式のSequenceと内蔵Patternの鍵盤ズーム、Waveレイヤーの高さズームをAppKitへ移した。押下・範囲外解放・確定・復元、日英と共有方式を照合した。英語2×では同じ状態のボタン、鍵盤とレイヤーが先行と全画素一致した。[鍵盤とWaveレイヤーのズーム](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#鍵盤とwaveレイヤーのズーム)

候補 `873c297f…` で独立方式のSequence見出しをAppKitへ移した。Part 1→2→1の選択、押下とダブルクリックの開閉、英語2×で先行一致の画素、日本語1×の狭幅と共有方式を照合した。[Sequenceのパート見出し](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#sequenceのパート見出し)

候補 `31434283…` で独立方式のWaveレイヤー見出しをAppKitへ移した。日英・共有方式の選択とメニュー、取消し後のフォーカス、先行一致の画素と空レイヤー2行の保存を確認した。矢印、つまみ、ホイールも再試験した。[Waveレイヤー見出し](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#waveレイヤー見出し)

候補 `83246e56…` で独立方式の内蔵PatternとWaveのVariationをAppKitへ移した。日英のAX値、単独表示と全表示、履歴、Patternの右クリックとShift＋F10、先行一致の保存SGPと画素を照合した。同じ操作を含む候補 `1f525f86…` で、先行一致の範囲WAVと48 kHzの自然終了も確認した。[内蔵PatternとWaveのVariation](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#内蔵patternとwaveのvariation)

候補 `1f525f86…` で独立方式のVariation ChoicesとCompose ChordsのボタンをAppKitへ移した。表への遷移と閉鎖、Seedシートの取消し、先行一致の画素とフォーカス、日本語1×と共有方式を確認した。横Timeline本体では入力データを整理し、縦TimelineではScriptとTriggerの移動、同拍の別イベントの保持、保存・Undo／Redo・別起動を確認した。[Variation ChoicesとCompose Chords](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#variation-choicesとcompose-chords)

候補 `d49feb94…` で独立方式の横TimelineにあるMarkerとLyricのスコア入力をAppKitへ移した。日英と共有方式、右クリック、選択からドラッグと取消し、先行一致の画素・保存SGP、別起動の歌詞通知と48 kHzの自然終了、範囲WAVを照合した。残る時刻トラックとスコア入力を続ける。[MarkerとLyricのスコア入力](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#markerとlyricのスコア入力)

候補 `df209170…` で横TimelineのTempo、TimeSig、Band、Groove、和声・参照とScriptのスコア入力をAppKitへ移した。英語2×の選択・メニュー・Propertiesの画素と位置、同拍のTriggerとScriptのドラッグ・取消し・保存、共有方式と日本語1×を照合した。MuteとWaveのスコア本体を続ける。[残る時刻トラックのスコア入力](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#残る時刻トラックのスコア入力)

候補 `7257fcda…` で横TimelineのMuteとWaveのスコア入力をAppKitへ移した。日英、共有方式、拍の消音、Waveの移動とリサイズ、先行と一致した画素・保存SGP・範囲WAV、別起動の48 kHz再演奏を照合した。[MuteとWaveのスコア入力](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#muteとwaveのスコア入力)

候補 `6da15caf…` で独立方式のSequence音符をAppKitへ移した。移動、左右端のリサイズ、ベロシティ、Esc、保存と履歴、先行と一致したカーソルとプレビューを照合した。Sequence CCとParameter、内蔵Patternのスコアを続ける。[Sequence音符のスコア入力](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#sequence音符のスコア入力)

候補 `a66c8be5…` で独立方式のSequence CCとParameter曲線をAppKitへ移した。PBend端点とEchoの値方向ドラッグ、Esc、履歴、保存、先行と一致した画素を照合した。Sequence CCは日本語1×と共有方式でも試験した。内蔵Patternのスコアを続ける。[Sequence CCとParameter曲線のスコア入力](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#sequence-ccとparameter曲線のスコア入力)

候補 `4b9d8b37…` で内蔵PatternロールをAppKitへ移した。先行と一致した音符移動・左右端のプレビューと保存、日英・共有方式、右クリックとPropertiesを照合した。内蔵PatternのCCとSwitchを続ける。[内蔵Patternロールのスコア入力](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#内蔵patternロールのスコア入力)

候補 `cb6d9608…` で内蔵PatternのCCとSwitchのスコア入力をAppKitへ移した。日英1×／2×と共有方式、曲線描画・取消し、Switch Point挿入、先行と一致した画素と保存、Undo／Redoを照合した。[内蔵PatternのCCとSwitch Point](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#内蔵patternのccとswitch-point)

候補 `c1a16f47…` で独立方式のSequence鍵盤をAppKitへ移した。日英と共有方式で押下・解放、Esc、編集カーソルの保持、48 kHzのPChannel別試聴とProjectの全バイト一致を確認した。実際のコンパイル条件で描画143単位のJUCEヘッダー参照は0件。静的リンクの `juce_graphics` 18入力と `juce_gui_basics` 5入力を確認した。[Sequence鍵盤の受入](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#sequence鍵盤の押下と解放)

候補 `275f3430…` で独立方式のTempo・TimeSig・Bandのトラック名欄をAppKitへ移した。日英と共有方式、選択とTrack Properties、先行と一致するメニュー・画素・無変更保存を確認した。横・縦の4試行で全スクロールとズームが反映し、48 kHz再生の欠落はなかった。ChordMapやMarkerなどの時刻トラック名欄、キーボード入力、埋め込みpeerの移行を続ける。[トラック名欄の受入](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#tempotimesigbandのトラック名欄)

候補 `e7fe4653…` で独立方式の時刻トラック9種の名欄をAppKitへ移した。日英と共有方式、Track Properties、ChordMapの右クリックによる直接表示、ほか8欄のメニュー、編集カーソル保持と先行一致の画素・保存を確認した。Mute、Wave、Parameter、内蔵Patternなどの残る見出しとキーボード入力、埋め込みpeerを続ける。[9種の名欄の受入](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#時刻トラック9種のトラック名欄)

候補 `211254c0…` で独立方式のMute・Wave・Parameter・内蔵PatternとSequence CCの見出しをAppKitへ接続した。日英と共有方式で選択、Properties、右クリック、カーソル保持と先行一致の画素・保存を確認した。埋め込みpeerに依存するキーボードのフォーカス、横縦のバーの親ビュー、TreeからのWaveドラッグを続ける。[見出しとCC欄の受入](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#mutewaveparameter内蔵patternとsequence-ccの見出し)

Pattern Part Displayの親と2つの候補ダイアログを移行した。日英1×／2×、19件の候補、確定・取消しとフォーカス、診断・復旧、リンクと表示の履歴・保存と別起動を照合した。候補 `f974c91c…` でPChannel 10の入力とReturnからの新規Part作成、Create New Partへのフォーカス復帰と別起動も確認した。リンク・表示の保存SGPと範囲WAVは先行と全バイト一致し、48 kHzのCore Audioで自然停止まで確認した。[候補と受入](../development/macos-juce-retirement-pattern-part-display-parent-2026-12-02.md)

横TimelineのRemap PChannelを候補 `f974c91c…` で受け入れた。日英1×／2×、入力とスピン、Tab、無効値警告、履歴・保存と別起動、診断と初回・倍率変更失敗の復旧を照合した。PChannel 2の第2小節第2拍からPChannel 6に割り当てたSGPと範囲WAVは先行と全バイト一致し、48 kHzの実機再演奏とStopを確認した。標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-mute-remap-parent-2026-12-02.md)

Add Parameterの親フォームを候補 `6071c62f…` で受け入れた。日英1×／2×、DMOs／Tools、PChannelsと無効・確定・取消し、診断・復旧を照合した。Velocity GainとEcho Feedbackの確定、Undo／Redo、保存・別起動と独立RIFF検査、先行と全バイト一致した範囲WAV、48 kHzのCore Audio再演奏・Stopを確認した。標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-add-parameter-parent-2026-12-02.md)

並行する段階5では同じ候補のPChannel割当からVST3の汎用面を採取した。Parameter Probeの0.65とBypass Off、Routing ProbeのBypass On、開閉後に割当のOpen Editorへ戻るフォーカスを比較基準とした。署名済みの試験VST3を一時配置し、実行後に回収した。[製品汎用エディターの比較基準](../development/macos-juce-retirement-plugin-probe-2026-11-30.md#2026-12-02の製品汎用エディター比較基準)

Change Time SignatureとSet Part Time Signature and Gridの親フォームを候補 `9b9cfe04…` で受け入れた。日英1×／2×、数値と既存候補、無効・確定・取消し、診断と復旧、履歴・保存・別起動を両入口で照合した。Segmentの分割11と内蔵Patternの6/8・3分割を独立に読み取り、保存SGPと範囲WAVの全バイト一致、48 kHzのCore Audio再演奏・Stopを確認した。標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-time-signature-parent-2026-12-02.md)

内蔵Pattern TrackのSet Pattern Lengthを候補 `120ee520…` で受け入れた。日英1×／2×、入力とスピン、確定・取消しとLengthへのフォーカス復帰、履歴・保存・別起動、診断と復旧を確認した。17小節の保存SGPと範囲WAVは先行と全バイト一致し、独立したRIFF検査と48 kHzのCore Audio再演奏・Stopを確認した。標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-pattern-length-parent-2026-12-02.md)

Sequence ControllerのAdd New CC Trackの親フォームを候補 `9733764e…` で受け入れた。日英1×／2×、説明・無効・フォーカス、既存のController一覧と数値欄、診断と復旧を照合した。PBend、RPN 130、NRPN 999の保存・別起動と独立RIFF検査、先行と全バイト一致した範囲WAV、48 kHzのCore Audio再演奏・Stopを確認した。標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-sequence-controller-parent-2026-12-02.md)

Add New Tracksの親フォームを候補 `c92c15f9…` で受け入れた。日英1×／2×で一覧領域が全画素一致した。4トラックの範囲選択と確定・取消し・履歴・保存と別起動、新規Segmentとルーラーの入口、診断・初回と倍率変更の復旧を照合した。保存SGPと範囲WAVは先行と全バイト一致し、48 kHzのCore Audio再演奏とStopを確認した。標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-track-parent-2026-12-02.md)

PChannel一覧の親フォームを候補 `244394a0…` で受け入れた。ToolGraph・Band・Muteで入力とスピン、追加・削除、Tab、確定・取消し・履歴・保存と別起動を確認した。日英1×／2×、診断・初回失敗・倍率往復からの復旧を照合した。保存TGP・BNP・SGPと各範囲WAVが先行と全バイト一致し、48 kHzのCore Audioで再演奏とStopを確認した。標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-pchannel-parent-2026-12-02.md)

Add/Remove Container Filesの親フォームを候補 `8acf27db…` で受け入れた。日英1×／2×、Sort By、追加・削除・Reset、確定・取消し、履歴・保存・別起動、診断と復旧を確認した。Script ContentとSegment Linksも照合した。22件の素材では3一覧の33領域と保存COPが先行と一致した。標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-container-files-parent-2026-12-02.md)

モーダル版のContainer Reference Propertiesを候補 `ff9a9a9c…` で受け入れた。日英1×／2×、3タブ、AliasとKeep、重複警告・診断・復旧、履歴・保存・別起動を確認した。保存COPは先行と全バイト一致した。Script Contentの読取り専用値、Segment Linksの取消しと浮動PropertiesのKeep即時更新を再試験した。標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-container-reference-properties-2026-12-02.md)

Script ContentのChange Content Identifierを候補 `7afbe1a1…` で受け入れた。日英1×／2×、重複警告、取消し・確定・履歴・保存と別起動、診断と初回・倍率変更の復旧を照合した。保存SPPは先行と全バイト一致し、Script Sourceと参照・埋め込みデータを保持した。標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-content-identifier-2026-12-02.md)

ToolGraph DesignerのTool Propertiesを候補 `f45aa17d…` で受け入れた。日英1×／2×、PChannelと名前・Gain、読み取り専用GUID、警告・診断・復旧、履歴・保存・別起動を確認した。未知Toolのクラスとペイロードを保持した。編集済みToolGraphをPrimaryに組み込んだSGPと範囲WAVは先行と全バイト一致し、48 kHzの実機再生・Stop、標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-toolgraph-tool-properties-2026-12-02.md)

AudioPath DesignerのPort・Route・Bufferの5フォームを候補 `b8575e4d…` で受け入れた。日英1×／2×、PChannel範囲とBuffer順・切断、Volume／Pan、警告・診断・復旧、履歴・保存・別起動を確認した。標準Bufferの変換後AUPは生成GUIDを揃えると先行と一致し、Environmental Reverbの欄は読み取り専用で無変更保存できた。他の編集段階のAUPと固定範囲WAVは先行と全バイト一致し、48 kHzの実機再生、標準160件と比較構成159件のCTestを確認した。標準ReleaseからAudioPath Designerの旧フォームを外した。[候補と受入](../development/macos-juce-retirement-audiopath-numeric-forms-2026-12-02.md)

AudioPath DesignerのEffect Propertiesを候補 `8af42a7c…` で受け入れた。日英1×／2×、読み取り専用のEffect Typeと名前の255文字制限、診断、初回失敗と倍率往復からの復旧を確認した。FileOutputとWaves Reverbの改名後のAUPと固定範囲WAVは先行と全バイト一致した。未対応効果を持つAUPの無変更保存、48 kHzの実機再生と別起動、標準160件と比較構成159件のCTestを照合した。[候補と受入](../development/macos-juce-retirement-audiopath-effect-properties-2026-12-02.md)

AudioPath DesignerのAdd/Remove Busesの親フォームと両一覧を候補 `c3148b1a…` で受け入れた。日英1×／2×、Tabと矢印、未知バスの長い一覧、初回失敗と倍率往復からの復旧、独立・埋め込みAudioPathのRightのみの保存と別起動を照合した。範囲WAVは先行と全バイト一致し、実機48 kHzの再生、標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-audiopath-bus-form-2026-12-02.md)

AudioPath DesignerのInsert New Effectの親フォームを候補 `a85c01ce…` で受け入れた。日英1×／2×で7行の候補一覧、無効行、名前・キー操作、診断と復旧を確認した。Effect PaletteのReturnからFileOutputを開き、日本語と絵文字の名前を保存して別起動で復元した。ドラッグからWavesReverbを追加したAUPは先行と全バイト一致した。0〜3,072 tickの範囲WAVは先行と全バイト一致し、実機48 kHzの再生、標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-audiopath-insert-effect-2026-12-02.md)

AudioPath DesignerのAdd Buffer、Insert Send、Send Propertiesの親フォームを候補 `15adb78f…` で移行した。日英1×／2×で候補、キーと入力を比較し、Mono Mix-in追加、Sendの宛先と減衰、警告、Undo／Redo、保存と別起動を確認した。先行との保存差は生成したMono Mix-inのGUIDに限られた。0〜3,072 tickのWAVは先行と全バイト一致し、実機48 kHzの再生、標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-audiopath-editor-forms-2026-12-02.md)

Assign AudioPathとAssign ToolGraph to AudioPathの親フォームを候補 `de987f97…` で受け入れた。日英1×／2×で表示・入力、初回と倍率変更時の故障・復旧を照合した。組み込みと独立両方の割当、Undo／Redoと別起動を確認し、保存SGP・AUPと0〜3,072 tickの範囲WAVは先行と全バイト一致した。48 kHzの実機再生、標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-audiopath-assignment-forms-2026-12-02.md)

StylePlayerのCompose／Recomposeの親フォームを候補 `7f84374e…` で移行した。本文とラベル、入力、選択とチェック、進捗、プレビュー・生成のボタンとメニューをReskiaとAppKitへ接続した。日英の入力、Styleに連動するBandとMotif、実機48 kHzの試聴と停止、保存と別起動、Recompose & PlayとUndo／Redoを確認した。0〜12,288 tickの範囲WAVは先行と全バイト一致し、標準160件と比較構成159件のCTestが通過した。[候補と検証](../development/macos-juce-retirement-styleplayer-form-2026-12-02.md)

再生中のTransitionの親フォームを候補 `c77ee914…` で受け入れた。日英1×／2×で4欄の操作、取消しと演奏元が終了したときの警告、フォーム・一覧の診断と復旧を確認した。実機48 kHzのHost → Bridge → Secondは自然終了し、先行候補と新候補の収録末尾8秒は全バイト一致した。共用するMotif Bandを再試験し、標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-transition-form-2026-12-02.md)

Motif BandとAdd Project Waveの親フォームを候補 `b68c044e…` で受け入れた。日英1×／2×、選択と取消し、Undo／Redo、保存と別起動を確認した。先行との保存差は生成識別子に限られ、追加したBandとWaveの48 kHz実機試聴で発音フレームとピークが一致した。共用フォームの診断・復旧とWave Streamingの回帰を確認し、標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-project-choice-forms-2026-12-02.md)

Wave Streamingの親フォームを候補 `c31c28ed…` で受け入れた。日英1×／2×でTab、両一覧とフォームの取消し、先読み値の検証、保存と別起動、診断とフォーム・一覧の倍率変更失敗からの復旧を照合した。長尺Waveは実機の48 kHz再生で読み込み欠落0件、先行と同じ範囲WAVを得た。標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-wave-streaming-form-2026-12-02.md)

Set Script Variableの親フォームを候補 `32f04e80…` で受け入れた。日英1×／2×でTab、3つの型と前後の空白、日本語IMEと取消し、Message Windowの入力エラーを確認した。値と別起動のInitializeを先行と照合し、素材の一致、長い変数名の折返し、フォームと一覧の診断・復旧を確認した。共用のDLS Audition TargetとExport Audioの操作・WAVを再試験し、標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-script-variable-form-2026-12-02.md)

Add／Edit DLS Audition Targetの親フォームを候補 `83b58813…` で受け入れた。日英1×／2×、Tab、日本語IMEと取消し、重複名と範囲外レートの警告、設定の保存と別起動、フォームと一覧の診断、初回・倍率変更失敗からの復旧を確認した。保存した設定を使ったDLSの実機Core Audio試聴と、48／44.1 kHzの範囲WAVの先行との全バイト一致を確認した。共用のExport Audioの操作とWAVを再試験し、標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-dls-target-form-2026-12-02.md)

Edit Variation Seedを候補 `087eaf21…` で受け入れた。日英1×／2×で事前選択、手入力と貼り付け、範囲外警告、フォーカス復帰を照合した。上限値と符号付き貼り付けの保存SGPは先行と全バイト一致し、別起動で復元した。診断とサーフェスの復旧を確認し、保存したseedをDLS発音素材に移した範囲WAVとCore Audio callbackを照合した。標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-style-seed-2026-12-01.md)

Motif Lengthの数値欄を候補 `362a1bb8…` で受け入れた。日英1×／2×で初期選択、3桁の数字制限、Tabと取消し、0の警告、2小節の保存と別起動を照合した。保存Styleは日英とも先行と全バイト一致し、対象Motifの小節数とリズム行だけが変わった。診断、初回と倍率変更の故障からの復旧、共用するTree RenameとExport Audioの回帰を確認した。標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-motif-length-2026-12-01.md)

Delete Project、Delete File、Delete FolderとRevert to Savedの警告を候補 `1ad100bc…` で受け入れた。Delete Projectの2／3ボタンと取消し、2種類の削除対象と外部参照の保持を作業コピーで確認した。Treeの確定は対象の参照だけを削除し、Revertでは入力と全バイト一致した。共用警告の段落をボタン帯より上に収め、英語2×でボタン座標を保持した。診断と初回・倍率変更失敗からの復旧を照合し、標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-tree-warnings-2026-12-01.md)

Remove All Bookmarksの確認を候補 `a81387af…` で受け入れた。日英1×／2×で中止の既定、押下、削除と保存・別起動、診断、初回・倍率変更失敗からの復旧を確認した。窓とボタン座標は先行と一致し、本文と記号は共用警告の外観に移した。保存Projectは先行と全バイト一致し、標準160件、比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-remove-all-bookmarks-2026-12-01.md)

Export Audioの範囲フォームを候補 `afc89296…` で受け入れた。日英1×／2×で2つの時刻欄、Sample rate、Tabと取消し、入力警告、macOSの保存パネル、診断、初回・倍率変更失敗からの復旧を確認した。日英で出力した768〜5376 ticks、44.1 kHzのステレオWAVは先行と全バイト一致し、Project一式を保持した。標準160件、比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-export-range-2026-12-01.md)

Compose Chordsのseed入力を候補 `1f088336…` で受け入れた。日英1×／2×で既定値、範囲外、上限のseed、履歴、保存・別起動、診断、初回・倍率変更失敗からの復旧と共用の名前入力の回帰を確認した。保存SGPと48 kHzの範囲WAVは先行と全バイト一致し、Core Audio callbackでDLSの発音、Stopと再演奏を確認した。標準160件、比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-compose-seed-2026-12-01.md)

TreeのRenameダイアログを候補 `9cf932d6…` で受け入れた。Styleの内蔵Bandを日英1×／2×で事前選択し、最初の入力による置換、空欄警告、履歴、保存と別起動を確認した。Styleは日英とも先行と全バイト一致した。診断、初回・倍率変更失敗からの復旧とNew Project回帰を確認し、標準160件と比較構成159件のCTestが通過した。埋め込みContainerとToolGraphからの同じRenameは統合試験に引き継ぐ。[候補と受入](../development/macos-juce-retirement-tree-name-dialog-2026-12-01.md)

Add BookmarkとRename Motifの名前入力を候補 `cdb8d9b3…` で受け入れた。Add Bookmarkは既定名の枝番、空欄・重複名、日本語IME、保存と別起動のRecallを確認した。Rename MotifはTreeからの確定、Undo／Redo、日英の保存と別起動を確認した。保存したBookmarkのProjectと改名後のStyleはそれぞれ先行候補と全バイト一致した。両画面の日英1×／2×、診断、初回・倍率変更失敗からの復旧、New Projectの回帰を照合し、標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-bookmark-motif-names-2026-12-01.md)

Create New File(s)の名前欄、ラベル・背景、チェックとボタンを候補 `4e1fca66…` で受け入れた。日英1×／2×、空欄と日本語IME、Tab、Command＋NとTreeのNew、Project名の引継ぎを照合した。任意名のScriptと、まとめて作成したBand・Chordmapを保存・別起動した。生成GUIDとFILETIMEを揃えると保存データが先行と全バイト一致した。診断・初回と倍率変更失敗からの復旧、標準160件と比較構成159件のCTestを確認した。[候補と受入](../development/macos-juce-retirement-new-file-form-2026-12-01.md)

New Projectの名前入力を候補 `aef4f45d…` で受け入れた。本文、名前欄、CreateとCancelを専用コンテンツへ移し、日英1×／2×でTab、既定名・空欄、IME変換の取消し、日英の保存と別起動を照合した。診断、初回と倍率変更の失敗からの復旧、共用するEdit GUIDを確認し、標準160件と比較構成159件のCTestが通過した。未編集の名前欄の字形上端は英語2×で先行より8画素上だった。[候補と受入](../development/macos-juce-retirement-project-name-2026-12-01.md)

Loopの時計時刻の負数警告を候補 `1ab709a1…` で受け入れた。Clock Time Endに負数を入力し、日英1×／2×の押下とReturn、数値欄へのフォーカス復帰とEsc後の5000 msを照合した。5000.5 msの保存SGPは先行候補と全バイト一致し、別起動で同じ値を復元した。診断と初回・倍率変更失敗からの復旧、共用描画のDLSとSignpostを再試験した。標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-clock-time-warning-2026-12-01.md)

情報アイコンとアイコンなしの共通通知を候補 `5932b263…` で受け入れた。Aboutと埋め込みToolGraphのPropertiesを日英1×／2×で確認した。中央揃えの日英混在文では2行の折返し位置が変わり、末尾まで表示できた。診断PNG、初回と倍率変更失敗からの復旧、共通の1／3ボタン警告を照合し、標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-message-boxes-2026-12-01.md)

DLSとSignpostの専用警告を候補 `51c2b2a7…` で受け入れた。空のDLS Collection、Compose Chordsの前提不足、Signpostに一致する和音がない3画面の本文・警告記号とOKを専用面へ移した。日英1×／2×の押下、Return／Esc、フォーカス復帰、ProjectとSGPの同一性、診断と初回・倍率変更失敗からの復旧を照合した。先行候補とAX矩形・折返しが一致し、文字画素の上端は2×で最大2画素上に移った。標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-application-warnings-2026-12-01.md)

FileOutputの衝突警告を候補 `188e8132…` で受け入れた。本文、警告記号、ボタン帯と縦スクロールバーを専用面へ移し、日英1×／2×で警告を閉じて失敗状態を解除できることを確認した。長い出力パスは末尾までスクロールできた。既存WAVは全バイト一致し、再試行では実機Core Audioの発音と2本のWAVを確認した。診断PNGと初回・倍率変更失敗からの復旧を照合し、標準160件と比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-file-output-warning-2026-12-01.md)

3ボタンの共通警告を候補 `d1c016e1…` で専用Reskia面へ移し、単一ボタンも標準経路に揃えた。日英1×／2×でCancel、Tab、Return／Esc、子文書の保存・破棄と別起動を照合した。混在文の折返し、既定生成と親付きの単一ボタン、診断PNG、初回と倍率変更失敗からの復旧を確認した。標準160件・比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-generated-warning-buttons-2026-12-01.md)

保存確認の本文、警告記号、3／5ボタンと枠を候補 `acfb49ae…` で専用Reskia面へ移した。`Batch Study.pro` では日英1×／2×の取消しとキー操作、個別・一括保存、別起動、診断とサーフェス復旧を照合した。一括保存のSGPは先行と全バイト一致した。新規Projectの3ボタン版では長文の3行折返し、Escと破棄を確認した。標準160件、比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-save-confirmation-2026-12-01.md)

浮動Propertiesのタブ見出しと本文上端を候補 `474803e0…` で専用Reskia面へ移した。日英1×／2×でSegmentの5タブを照合した。英語2×ではTreeから開くSegmentとMotifの矢印移動・本文へのTab、Wave項目／TrackとDLS Regionの切替も確認した。英語320 ptの座標は先行と一致し、日本語では最初のタブが1 pt縮まった。診断、初回と倍率変更失敗からの復旧を確認した。InfoのSubjectの保存SGPは先行と全バイト一致し、別起動で復元した。標準160件と比較構成159件のCTestが通過した。見切れ、オーバーフローの候補選択、本文の残る枠と入力ホストは引き継ぐ。[候補と受入](../development/macos-juce-retirement-properties-tabs-2026-12-01.md)

Segment Lengthの数値欄と窓を候補 `777f9fff…` でAppKitへ移した。日英1×／2×、時計時刻の正規化、入力中のプレビュー、上下キーとスピンの繰返し、Tab／Shift＋Tab、空欄・混在値、確定と取消し、診断PNG、初回と同じ画面での倍率変更失敗からの復旧を照合した。Sequenceの追加小節と内蔵Pattern Partの入口も同候補で保存・別起動を確認し、保存SGPと時計時刻の範囲WAVは比較候補と一致した。実機Core Audioで発音・Stop・再演奏を確認し、標準160件・比較構成159件のCTestが通過した。IMEの変換取消し直後の空欄とプレビューの同期は共通入力の追試に残す。[候補と受入](../development/macos-juce-retirement-segment-length-input-2026-12-01.md)

Segment Lengthのラジオ、ラベル、プレビュー、検証メッセージ、スピン、チェック、OK／Cancelを候補 `742b0b8f…` で専用AppKit面に載せた。日英1×／2×でClocktime、無効と入力エラー、取消し・21→22小節の保存・Undo／Redo・別起動と初回失敗からの復旧を照合した。増えた最終小節の範囲WAVは先行候補と一致した。標準160件・比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-segment-length-controls-2026-12-01.md)

AudioPathのルーティング表は候補 `a0dd1b58…` で4列の背景・行選択・文字と効果セルを一枚の専用面へ移した。接続解除で表を更新すると比較候補が終了する問題を修正し、解除の保存・Undo／Redo・別起動と独立RIFF照合を行った。日英1×／2×、縦横スクロール、各列の編集入口、親窓とドラッグの診断、初回失敗、並べ替え前後の範囲WAVと実機Core Audioを照合した。親パネル、接続解除後の音声、表のリサイズ失敗と物理ディスプレイの移動を追試に引き継ぐ。[候補と受入](../development/macos-juce-retirement-audiopath-routing-2026-12-01.md)

AudioPathのEffects Listセルと子文書内の並べ替え像を候補 `950b3c9a…` で受け入れた。日英1×／2×でSend Properties、Esc・枠外リリースと確定、保存・Undo／Redo・別起動、親窓とドラッグ面の診断、初回・倍率変更失敗からの復旧を照合した。4本の固定範囲WAVが一致し、実機Core Audioで発音・Stop・再演奏を確認した。標準160件・比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-audiopath-effects-list-2026-12-01.md)

AudioPathのEffect Paletteの行・背景・見出しとドラッグ像の提示・終了を候補 `ba9a135f…` で受け入れた。日英1×／2×、AEC無効とFileOutputのキー操作、WavesReverbのEsc・枠外リリース・2か所への挿入、保存と別起動、診断と強制失敗を照合した。範囲WAVは先行候補と編集前後で一致し、実機Core Audioで発音とStopを確認した。標準160件・比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-audiopath-effect-palette-2026-12-01.md)

ToolGraphのTool Palette、2つの一覧見出し、ドラッグ像の表示と終了を候補 `430b95f8…` で受け入れた。日英1×／2×、Escと枠外リリース、ドロップ、Returnとダブルクリック、保存と別起動、診断・初回失敗と倍率往復の復旧を照合した。共用するPChannel Groupの同期と入力を再試験し、範囲WAV一致とCore Audioでの発音・Stopを確認した。標準160件・比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-toolgraph-palette-2026-12-01.md)

ToolGraphのPChannel Groupの行・背景・枠・スクロールバーを候補 `3750e32c…` で受け入れた。日英1×／2×、空と48件、複数選択、割当表との双方向スクロール、編集・保存と別起動、診断・初回失敗と倍率往復の復旧を照合した。固定範囲の4本のWAVは一致し、実機Core Audioの発音とStopを確認した。標準160件・比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-toolgraph-pchannel-groups-2026-12-01.md)

Choose DLS InstrumentのDLS Collections／Instrumentsの枠とOK／Cancelを候補 `e214fadb…` で受け入れた。日英1×／2×、押下・枠外リリース、Tab・Esc、OK無効、通常・診断、初回と倍率往復の復旧、保存・別起動を照合した。ダイアログで旧枠・旧ボタンの描画経路は0件。範囲WAVは一致し、Core Audioで発音とStopを確認した。標準160件・比較構成159件のCTestが通過した。[候補と受入](../development/macos-juce-retirement-dls-chooser-frames-buttons-2026-12-01.md)

Choose DLS InstrumentのDLS Collections欄・候補とBank Hi／Bank Lo／Patchを候補 `1a2b60c8…` で受け入れた。日英1×／2×、候補のAXと選択、空・未登録での無効状態、保存・別起動、診断と強制失敗後の復旧を照合した。範囲WAVは先行候補と一致し、実機Core Audioで発音とStopを確認した。標準160件・比較構成159件のCTestが通過した。[受入と証拠](../development/macos-juce-retirement-dls-chooser-collections-readouts-2026-12-01.md)

Choose DLS InstrumentのInstruments一覧を候補 `87e6e710…` で受け入れた。日英1×／2×で行・フォーカス・スクロール、空と単一一覧、Band／PChannel Propertiesからの確定と保存・別起動を比較した。診断PNGと失敗復旧、固定範囲WAVとCore Audio、共用するCreate New File(s)とPattern Part Displayを照合した。標準160件・比較構成159件のCTestが通過した。[受入と証拠](../development/macos-juce-retirement-dls-chooser-instruments-2026-12-01.md)

Settingsの分類一覧を候補 `e019686d…` で受け入れた。日英1×／2×で行、選択、文字幅、マウス・キーによる分類切替を照合した。表示言語とページ送りの保存・別起動、Keyboard Shortcuts、MIDI/Performance Optionsの取消しとフォーカス復帰、診断と失敗復旧を確認した。標準160件・比較構成159件のCTestが通過した。[受入と旧経路の証拠](../development/macos-juce-retirement-settings-categories-2026-12-01.md)

PChannel一覧のコンパクトスクロールバーを候補 `0c4e55e3…` で受け入れた。ToolGraphの日英1×／2×とMuteの英語2×で、操作時の表示行とバーの画素、Undo／Redo、保存・別起動を照合した。初回と同じ画面での倍率往復の失敗復旧、診断PNG、範囲WAVとCore Audioを確認した。標準Releaseの旧描画関数は無処理になり、標準160件・比較構成159件のCTestが通過した。[受入と旧経路の証拠](../development/macos-juce-retirement-pchannel-compact-scrollbar-2026-12-01.md)

共用コンボの旧一覧を候補 `5a79af18…` の標準Releaseから削除し、未stripの旧 `ProducerListComboBox::ChoiceList` と `NativeChoiceRows` のシンボルが0件になった。標準160件・比較構成159件のCTestが通過した。Transport、Bookmarks、縦再生方式、Metronome、Sequence Toolbar、拍子、Add Parameter、Signpost、DLS Conditionsを通常の入口から再試験した。SequenceとPatternのCurve Typeで編集・Undo／Redo・保存・別起動を再確認した。[削除と回帰記録](../development/macos-juce-retirement-shared-list-combos-2026-12-01.md)

SequenceとPatternのCurve PropertiesのTypeを候補 `2a9b6c8e…` で受け入れた。日英1×／2×、混在選択の無効状態、PatternのVariationとReset、Undo／Redo・別起動、診断と失敗からの復旧を確認した。固定範囲WAVはLinear・Sineとも候補間で一致し、Core Audioの欠落は0件だった。[Typeの受入記録](../development/macos-juce-retirement-sequence-curve-type-2026-12-01.md)

内蔵Pattern Track PropertiesのPartタブの4欄を候補 `8294946f…` で受け入れた。日英1×／2×の省略、Fixed reference／Chord Level、14候補を持つLock IDのスクロール、Undo／Redoと保存・別起動、診断と初回／倍率変更時の復旧、範囲WAVとCore Audioを照合した。共用パネルを使用するSignpost Group、Track Group、Activity Levelを再試験した。[Partタブの受入記録](../development/macos-juce-retirement-pattern-track-part-combos-2026-12-01.md)

Create New File(s)の種類一覧を候補 `2ea01f19…` で受け入れた。日英900／1280 pt・1×／2×、Treeのフォルダから開く10種類とCommand＋Nの11種類、名前入力と複数作成・保存・別起動、診断PNG、初回と倍率変更の失敗復旧を照合した。Pattern Part Displayの短い一覧と19件の一覧を共用化し、通常表示、キー、履歴と別起動を再試験した。浮動Propertiesを表示した状態でのEsc後の前後関係は外枠の統合試験に引き継ぐ。[種類一覧の受入記録](../development/macos-juce-retirement-new-file-choice-rows-2026-12-01.md)

AudioPathのAdd/Remove Busesの利用可能・使用中の2一覧を署名済み候補 `ab5d46f6…` で受け入れた。日英1×／2×、Sendの追加無効、空からのMono／Stereo、未知バスのスクロール、Rightのみの保存と別起動、埋め込み編集、診断PNG、強制失敗と倍率往復からの復旧を照合した。生成GUIDを揃えると保存AUPが一致し、固定範囲WAVの左は無音、右はStereo出力と一致した。Core Audioと共用のAdd Buffer、Insert Effect、Insert Sendも再試験した。[2一覧の受入記録](../development/macos-juce-retirement-audiopath-bus-lists-2026-12-01.md)

Pattern Part DisplayのLink To Existing PartとChoose Existing PartRefの行・背景・枠・スクロールバーを署名済み候補 `587ffebb…` で受け入れた。日英1×／2×、19候補の長い一覧、キーと親へのフォーカス復帰、保存・履歴・別起動、両一覧の診断PNG、初回と倍率往復の強制失敗、範囲WAVとCore Audioを照合した。長い日英混在名に省略位置の差が残る。共用部品の回帰としてContainer Filesも再試験した。[Pattern Part Displayの受入記録](../development/macos-juce-retirement-pattern-part-display-choices-2026-12-01.md)

Container FilesのAvailable Files in Project、Embed Runtime、Reference Runtimeの行・枠・スクロールバーを署名済み候補 `b579ad51…` で受け入れた。日英1×／2×の矩形と22候補、キーと複数選択、所属・履歴・保存・別起動、診断PNG、初回失敗と倍率往復からの復旧を照合した。Script ContentとSegment Linksの共用入口、GrooveのEmbellishmentを再試験した。見出し・親窓は残存する。[3一覧の受入記録](../development/macos-juce-retirement-container-file-lists-2026-12-01.md)

Echo専用フォームの数値欄14個・スピン・Flipを署名済み候補 `50ccef52…` で受け入れた。日英1×／2×のクリックとTab順、時刻と反転、保存と別起動、音楽時刻・混在選択、初回／倍率変更の失敗からの復旧を照合した。固定範囲WAVとCore Audioを比較し、LoopとSegment Startを再試験した。英語2×で数値の幅に1画素、上下位置に6画素の差が残る。物理画面間の移動と音響録音・聴取は統合試験に引き継ぐ。[数値入力・スピン・Flipの受入記録](../development/macos-juce-retirement-echo-parameter-curve-numbers-2026-12-01.md)

Echo専用フォームの時刻表・ラベルと開始条件を受け入れた。 `6f92cc92…` で日英1×／2×、単独・混在選択の編集、保存と別起動、診断・失敗復旧、範囲WAVとCore Audioを照合した。日本語の文字幅を調整した `e8fa773f…` で同言語の1×／2×と英語2×、音楽時刻、BoundaryとLoopを再試験した。物理画面間の移動と音響録音・聴取は統合試験に引き継ぐ。[時刻表と開始条件の受入記録](../development/macos-juce-retirement-echo-parameter-curve-frame-2026-12-01.md)

時計時刻で単独選択したEcho専用フォームのTypeを `23e93cfb…` で受け入れた。日英900／1280 pt・1×／2×、キー操作、時刻・端点・開始条件を維持した形状変更、履歴・保存と別起動を確認した。診断PNG、初回失敗と倍率往復後の復旧、範囲WAVとCore Audioを照合し、診断入口を共用するVelocityのTypeとStart Modeを再試験した。[EchoのTypeの受入記録](../development/macos-juce-retirement-echo-parameter-curve-type-2026-12-01.md)

VelocityのStart Modeを `562e83d1…` で受け入れた。日英900／1280 pt・1×／2×の3候補、英語2×のキー確定と未知値、時刻・端点と形状を保つ保存・別起動を照合した。診断PNG、初回失敗と倍率往復、範囲WAVとCore Audioを確認し、共用するTypeの通常画像と診断を再試験した。[Start Modeの受入記録](../development/macos-juce-retirement-parameter-curve-start-mode-2026-12-01.md)

Parameter Curve PropertiesのVelocityのTypeを `f93b3cfa…` で受け入れた。日英900／1280 pt・1×／2×の配置、マウスと英語2×でのキー確定、未知値、範囲と端点を保持した履歴・保存・別起動を照合した。診断PNG、初回失敗と倍率往復後の復旧、範囲WAVとCore Audioを確認し、診断の入口を共用するScript PropertiesのLanguageを再試験した。物理画面間の移動と音響録音・聴取は統合試験に引き継ぐ。[Typeの受入記録](../development/macos-juce-retirement-parameter-curve-type-2026-12-01.md)

Script PropertiesのLanguageを `54b03e8e…` で受け入れた。日英900／1280 pt・1×／2×で2候補、下矢印による即時反映、Esc後の保持、マウス確定、ファイル行からの復帰、単体SPPの履歴・保存・別起動を照合した。診断PNG、初回失敗・倍率往復からの復旧後の編集、0〜7,680 tickのWAVとCore Audio上のTrackTraceを確認した。Script Routineの候補一覧とSignpostの共用診断を同候補で再試験した。物理ディスプレイ間の移動は統合試験に引き継ぐ。[Languageの受入記録](../development/macos-juce-retirement-script-language-2026-12-01.md)

Groove Level PropertiesのEmbellishmentを `e704b548…` で受け入れた。日英900／1280 pt・1×／2×の7行、Customの選択拒否、末尾のスクロール、未知値、履歴・保存・別起動を照合した。日本語2×の文字幅の差を最大1画素に合わせた。診断PNG、初回失敗と倍率往復後の保存、0〜6,144 tickの範囲WAVとCore Audioを確認した。同じフォームのRepeat Patternを再試験し、物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継いだ。[Embellishmentの受入記録](../development/macos-juce-retirement-groove-embellishment-2026-12-01.md)

Groove Level PropertiesのRepeat Patternを `114e0577…` で受け入れた。日英900／1280 pt・1×／2×で6候補、選択とEsc、未知のrepeat値、履歴・保存・別起動を照合した。英語2×でキーによる確定、診断PNG、初回失敗と倍率往復からの復旧後の保存、0〜6,144 tickの範囲WAVとCore Audioを確認した。診断を共用するSignpostも同候補で再試験した。物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[Repeat Patternの受入記録](../development/macos-juce-retirement-groove-repeat-2026-12-01.md)

Signpost GroupとSignpost TrackのTrack Group・Activity Levelを `cfcb8d92…` で受け入れた。日英900／1280 pt・1×／2×の矩形、Esc、Cadence、単一・複数グループと未知のActivity、履歴・保存・別起動を照合した。3欄の診断PNGと初回失敗、倍率往復から復旧した後の保存、0〜6,144 tickの範囲WAVとCore Audioを確認した。共用経路を使うScript Routineの18候補と末尾選択後の再表示を同候補で再試験した。倍率の異なる物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[Signpostの受入記録](../development/macos-juce-retirement-signpost-choices-2026-12-01.md)

Script Routineの浮動PropertiesとモーダルのScript・Routineを `2e03caa9…` で受け入れた。日英900／1280 pt・1×／2×、空一覧・18候補と17 ptのスクロールバー、欠落と復帰、Otherへの切替と配送・位置を保った保存、履歴・別起動を照合した。診断PNGと初回失敗、倍率往復からの復旧後の保存、0〜6,144 tickの範囲WAVと途中のOther呼び出しのCore Audioを確認した。共通経路を使うSegment TriggerとContainerのSort Byも再試験した。[Script Routineの受入記録](../development/macos-juce-retirement-script-routine-choices-2026-12-01.md)

Container FilesのSort Byを `249b5558…` で受け入れた。日英900／1280 pt・1×／2×でName・Type・Sizeの矩形と22候補の順序を比較した。Resetと所属編集、Undo／Redo・保存・別起動、診断PNG、初回失敗と倍率往復から復旧した後の保存を照合した。Script ContentとSegment内Containerの共用入口は英語2×で試験した。親窓、見出し、3一覧の行とスクロールバーは後続の台帳行で追う。[Sort Byの受入記録](../development/macos-juce-retirement-container-sort-2026-12-01.md)

Segment Triggerの浮動PropertiesとモーダルのSegment・Style・Motifを `b078b2cf…` で受け入れた。日英900／1280 pt・1×／2×の矩形と候補、Style切替と空一覧、Accentの履歴・保存・別起動、欠落時の警告と保存済み参照の復帰を照合した。英語2×の両入口で初回失敗と倍率往復、復旧後の編集、診断PNG、固定範囲WAVとCore Audioを比較した。浮動Motifの文字と選択枠を合わせた後、同候補でBoundary・AudioPathも再試験した。既定メッセージ窓の警告、親フォームと物理ディスプレイ間の移動は後続の台帳行で扱う。[Segment Triggerの参照欄の受入記録](../development/macos-juce-retirement-trigger-reference-choices-2026-12-01.md)

Segment Triggerの浮動PropertiesのPerformance BoundaryとAudioPath、モーダルのStart Boundary、Valid Start、Invalidation、AudioPathを `dd98d81d…` で受け入れた。日英900／1280 pt・1×／2×の配置と候補、AlignとPrimaryによる有効・無効、履歴・保存・別起動を照合した。両入口の診断PNG、初回失敗と倍率往復の復旧後の保存、0〜6,144 tickのWAVの全バイト一致、Core Audioの自然終了と欠落0件を確認した。共用経路を使うQuantizeも同候補で再試験した。[Segment Triggerの受入記録](../development/macos-juce-retirement-trigger-boundary-choices-2026-12-01.md)

QuantizeのDivide Beat intoを `e019f2b5…` で受け入れた。日英900／1280 pt・1×／2×で24候補の配置、音価記号、確定・取消し、6音のUndo／Redo・保存・別起動を照合した。診断PNG、初回失敗・倍率往復から復旧後の編集、0〜9,216 tickの範囲WAVとCore Audioを確認した。[Quantizeの受入記録](../development/macos-juce-retirement-quantize-divisions-2026-12-01.md)

ChordMapのMap Detailsの7欄を `e0e6d7c3…` で受け入れた。日英900／1280 pt・1×／2×の矩形、選択と取消し、接続先のApply・Undo／Redo・保存・別起動、診断PNG、初回失敗と倍率往復からの復旧を照合した。Connection Destinationの日本語文字を調整し、1×／2×で文字幅、矩形、編集・保存・別起動を再試験した。空のCadenceの無効行と取消しも確認した。親メニュー、グラフ本体、生成と実機再演奏は後続項目で扱う。[ChordMapの受入記録](../development/macos-juce-retirement-chordmap-choices-2026-12-01.md)

StylePlayerのStyle、ChordMap、Band、Harmony、Shape、Activity、Variation、Motifを `3a26813c…` で受け入れた。日英900／1280 pt・1×／2×で8一覧の矩形、固定Seedの試聴、生成・保存・別起動を比較し、英語2×でHomeと候補連動、Variation 32、診断PNG、初回失敗と倍率往復から復旧した後の生成・保存・別起動、0〜12,288 tickの範囲WAVを照合した。物理ディスプレイ間の移動と音響録音・聴取は統合試験へ引き継ぐ。[StylePlayerの受入記録](../development/macos-juce-retirement-styleplayer-choices-2026-12-01.md)

Motif Band、Project WaveのDLSへの追加、再生中のTransition、WAV書き出しの7欄を `3a26813c…` で受け入れた。日英900／1280 pt・1×／2×で、BandとWaveの取消し・履歴・保存・別起動、Bridgeと切替先の実機出力、OS保存パネルと44.1／96 kHzの書き出しを比較した。Transitionの日本語文字幅を調整し、1×／2×で再試験した。4一覧の診断PNG、初回失敗と倍率往復後の操作、試聴とTransitionの収録WAVを照合した。DLS試聴プロファイルは閉じた欄の日本語も再試験した。物理ディスプレイ間の移動と音響録音・聴取は統合試験へ引き継ぐ。[7欄の作業・受入記録](../development/macos-juce-retirement-entry-modal-choices-2026-11-30.md) · [DLSの再試験](../development/macos-juce-retirement-document-modal-choices-2026-11-30.md#初回と倍率変更時の復旧)

Wave StreamingのPlayback／PrerollとScript変数のTypeを `52fd1ba4…`、DLS試聴プロファイルのDLS supportを `0d3f3dba…` で受け入れた。日英900／1280 pt・1×／2×、別起動でのWave先読み値、Script初期化時の変数、DLSの新規・編集した設定を照合した。診断PNG、初回失敗、同じ画面での倍率往復、Wave／DLSの固定範囲WAVとCore Audioを確認した。DLSの日本語幅の調整後に日本語1×／2×、診断PNG、復旧後の設定と別起動を再試験した。物理ディスプレイの移動と音響録音・聴取は統合試験で行う。[実装と証拠](../development/macos-juce-retirement-document-modal-choices-2026-11-30.md)

SegmentのAssign AudioPathとToolGraphのAssign to AudioPathの候補欄を `722aaaab…` で受け入れた。日英900／1280 pt・1×／2×で、既定切替、取消し、Undo／Redo、Primaryに組み込んだAudioPathと独立した `Path Study` への割当、保存と別起動のTreeからの再表示を照合した。診断PNG、両入口での初回失敗、同じ画面での倍率往復、固定範囲WAVの全バイト一致とCore Audioの欠落0件を確認した。共用欄を使うAudioPath Designerは対応する欄と保存を再試験した。物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[AudioPath割当の検証記録](../development/macos-juce-retirement-audiopath-assignment-choices-2026-11-30.md)

AudioPathのBuffer Type・Base on existing effect・Destinationは候補 `67a125f7…` で受け入れた。日英900／1280 pt・1×／2×で配置とクリック、無効候補、スクロール、履歴、保存と別起動を確認した。診断PNG、初回失敗と同じ画面での倍率往復、保存した組み込みAudioPathの固定範囲WAVとCore Audioを照合した。物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[AudioPathの検証記録](../development/macos-juce-retirement-audiopath-choices-2026-11-30.md)

Pattern／MotifのPartフォームのLock ID・Play・Inversion Boundariesを候補 `e2929bd1…` でReskia／AppKitへ移した。日英900／1280 pt・1×／2×で配置、選択・取消し、Apply前後、Undo／Redo、保存と別起動を照合した。12候補のLock ID一覧のスクロール、診断PNG、初回失敗と同じ画面での倍率往復、保存したMotifのCore AudioとS4の範囲WAVを確認した。倍率の異なる物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[Partフォームの実装と証拠](../development/macos-juce-retirement-pattern-part-form-2026-11-30.md)

Pattern／Motif文書と内蔵Pattern Trackのページ、Part、Note、表示・試聴Variation、試聴Band、Motif開始方式は候補 `87915892…` でReskia／AppKitへ移した。日英900／1280 pt・1×／2×で選択・空一覧、Pattern名、Enable Play、履歴、保存と別起動を照合した。長い試聴一覧の選択行とスクロール、診断PNG、初回失敗と同じ画面での倍率往復、MotifのCore AudioとS4の範囲WAVを確認した。共用一覧はWave Track文書とStyle Bandsで回帰試験した。物理ディスプレイと音響録音・聴取は統合試験へ引き継ぐ。[Pattern／Motif文書の実装と証拠](../development/macos-juce-retirement-pattern-editor-choices-2026-11-30.md)

Style Bandsの欄・一覧とBandsのコンテキストメニューは候補 `1d122e8a…` でReskia／AppKitへ移した。日英900／1280 pt・1×／2×で選択・取消し、既定Band、別起動、Bandless、開く・削除・新規を照合した。旧候補で表見出しに覆われたメニューは新候補で全項目が表示され、日本語の幅は旧候補と揃えた。診断PNG、初回失敗と同じ画面での倍率往復、MotifのCore AudioとS4の範囲WAVを確認した。物理ディスプレイ間の移動と音響録音・聴取は統合試験へ引き継ぐ。[Style Bandsの実装と証拠](../development/macos-juce-retirement-style-bands-2026-11-30.md)

Wave Track文書のWave Part、Wave event、Project Wave source、Variation Modeは候補 `98df8378…` でReskia／AppKitへ移した。空のWave event一覧と選択行の位置、No RepeatとPChannel 2へのPulse挿入、Undo／Redo、保存と別起動を日英900／1280 pt・1×／2×で照合した。通常・空一覧の診断PNG、初回失敗と同じ画面での倍率往復、固定範囲WAVとCore Audioを確認した。共有描画の変更はなく、Wave配置元の既存経路も同じ挿入・復元の操作列で再試験した。物理ディスプレイ間の移動と音響録音・聴取は統合試験へ引き継ぐ。[Wave Track文書の実装と証拠](../development/macos-juce-retirement-wave-track-document-2026-11-30.md)

Wave PropertiesとWave Track文書のPlacement Wave sourceは候補 `fabf1529…` でReskia／AppKitへ移した。日英900／1280 pt・1×／2×でChimeからPulseへの確定・取消し、Undo／Redo、参照GUIDの保存と別起動を照合した。診断PNG、初回失敗、同じ画面での倍率往復、固定範囲WAVとCore Audioを確認した。物理ディスプレイ間の移動と音響録音・聴取は統合試験へ引き継ぐ。[配置元の実装と証拠](../development/macos-juce-retirement-wave-placement-source-2026-11-30.md)

Wave Track PropertiesのTrack Group・Play order・Lock IDは候補 `44c8ca9f…` でReskia／AppKitへ移した。日英900／1280 pt・1×／2×で取消し、Group 2、Play orderとLock IDの確定、保存と別起動を照合した。短いLock IDは親AppKit窓に表示し、Track GroupとPlay orderは独立パネルに表示した。診断PNG、初回・倍率変更時の復旧、固定Variationの範囲WAVとCore Audioを検証した。物理ディスプレイ間の移動、音響録音・聴取は統合試験に引き継ぐ。[Wave Track Propertiesの実装と証拠](../development/macos-juce-retirement-wave-track-options-2026-11-30.md)

Wave ToolsのWave property pageは候補 `ea64fdcb…` でReskia／AppKitへ移した。日英900／1280 pt・1×／2×でSample / LoopとPCM Editの切替、取消し、PCM範囲・75%の音量・切り詰め、Undo／Redo、保存と別起動を照合した。WVPと固定範囲WAVは旧候補と全バイト一致し、実機Core Audio、診断PNG、初回失敗と同じ画面での倍率往復も確認した。物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[Wave Toolsの実装と証拠](../development/macos-juce-retirement-wave-property-page-2026-11-30.md)

DLS CollectionのDLS Instrument／Region／Wave／property pageは候補 `2bf38c84…` でReskia／AppKitへ移した。選択行の位置、日英900／1280 pt・1×／2×、空一覧、診断PNG、初回・倍率変更時の復旧を確認した。Loop length 360 framesの保存DLPと固定範囲WAVは旧候補と全バイト一致し、Core Audioでも比較した。Region Wave、Sequence ControllerとAdd Parameterを再試験した。物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[DLS Collectionの実装と証拠](../development/macos-juce-retirement-dls-collection-combos-2026-11-30.md)

DLS InstrumentのRegion Waveは候補 `d1e88135…` でReskia／AppKitへ移した。ToneとAlternate 660の割当・Esc・フォーカス・無効欄、日英900／1280 pt・1×／2×の保存と別起動を照合した。診断PNG、初回失敗、同一画面の倍率往復、固定範囲WAVと内蔵スピーカーのCore Audio callbackを記録した。物理ディスプレイ間の移動、音響録音と聴取は統合試験に引き継ぐ。[Region Waveの実装と証拠](../development/macos-juce-retirement-dls-region-wave-2026-11-30.md)

Sequence ControllerのController欄・133件の一覧・RPN／NRPN数値入力は候補 `84af6cd8…` でReskia／AppKitへ移した。日英900／1280 pt・1×／2×で通常操作と保存を照合し、RPNとNRPNの保存値は先行候補と全バイト一致した。独立AppKitパネルの診断PNG、初回失敗、同じ画面での倍率往復と復旧後の保存を記録した。日本語IMEの変換キー操作、物理ディスプレイ間の移動、ダイアログの共通ラベル・ボタンは統合試験と後続の台帳行に引き継ぐ。[Sequence Controllerの実装と証拠](../development/macos-juce-retirement-sequence-controller-2026-11-30.md)

1bのAdd ParameterのStage・Object・Parameterは候補 `84f6ef2c…` でReskia／AppKitへ移した。DMOs／ToolsとPChannelsの連動、Velocity GainとEcho Feedbackの選択、取消し、Undo／Redo、保存と別起動を照合した。AppKitの親窓内の一覧をAXと診断PNGで確認し、初回作成失敗と同一画面内の倍率往復からの復旧を確認した。物理ディスプレイ間の移動は統合試験に引き継ぐ。[Add Parameterの候補と証拠](../development/macos-juce-retirement-add-parameter-2026-11-30.md)

1bのPropertiesのChordmap／Style参照欄は候補 `c05308b1…` でReskia／AppKitへ移した。候補0件の一覧、候補を下キーで選んだ後のChordmapのEsc確定、StyleのEsc取消しとReturn確定、保存・別起動を照合した。Chordmapの通常表示、閉じた欄の診断PNGと初回・倍率変更からの復旧、Sequence Track Groupの回帰を確認した。独立一覧を含むアプリ内診断と物理ディスプレイの移動は統合試験に引き継ぐ。[参照欄の候補と証拠](../development/macos-juce-retirement-property-references-2026-11-30.md)

1bのPropertiesのTrack Group欄は候補 `0388cc95…` でReskia／AppKitへ移した。Parameter Controlの埋め込み、SequenceとStyleの独立一覧、確定・取消し、Undo／Redo、保存と別起動を照合した。Parameter Controlの日英・1×／2×、診断PNG、初回失敗と同一画面内の倍率往復後の復旧も確認した。Sequenceのマウス押下時の確定を揃えた候補 `9692509a…` でマウス・キーと保存を再試験した。独立一覧の診断と物理ディスプレイ間の移動は統合試験へ残す。[Track Groupの候補・画像と保存](../development/macos-juce-retirement-track-group-2026-11-30.md)

1bの拍子設定のBeatとDivide Beat intoを候補 `be8eb1de…` でReskia／AppKitへ移した。Segmentの欄・一覧、手入力、分割11の保存と別起動を日英・1×／2×で照合し、日本語2×ではIMEも確認した。内蔵Pattern Trackの選択専用入口では4/8・3分割を保存・復元した。初回の状態表示と倍率変更からの復旧、共用PChannelとSequence Part／Snapの回帰、固定範囲WAVを確認した。独立窓のアプリ内診断PNG、物理ディスプレイ移動と通常のCore Audio起動は統合試験に引き継ぐ。[候補、画像と保存の証拠](../development/macos-juce-retirement-time-signature-combos-2026-11-30.md)

1bの編集可能なPChannel欄は候補 `3909b5dc…` で固定Reskiaの欄・一覧とAppKitの文字入力に移した。`EditPosition.sgp` の日英・1×／2×で候補の確定、候補外の入力と取消し、Tabによるフォーカス移動、PChannel 23への挿入・保存・別起動を照合した。日本語IMEの候補と取消し、編集中の診断PNG、欄・一覧の初回失敗・倍率変更からの復旧を引き継いだ。物理ディスプレイ移動と通常のCore Audio起動は統合試験へ残す。[候補、画像と編集の証拠](../development/macos-juce-retirement-sequence-pchannel-2026-11-30.md)

1bのSequence PartとSnapは候補 `ad865e7d…` で欄と一覧を固定Reskia／AppKitへ移した。`DenseStrips.sgp` でPart 2／PChannel 3とSnap Grid／None、`EditPosition.sgp` でSnap確定後のピアノロール編集を日英・1×／2×で比較した。更新はノート1件の削除に一致し、Undo／Redoと保存・別起動、診断PNG、初回・倍率変更失敗後の編集と復元を照合した。物理ディスプレイ間の倍率移動は再試験する。[候補・画像、保存と復旧](../development/macos-juce-retirement-sequence-toolbar-combos-2026-11-30.md)

1bのSettingsの表示言語と縦表示の初期再生方式を候補 `94d362b7…` の専用Reskia／AppKitビューへ移した。日英・1×／2×の無効と選択・取消し、日本語とページ送りの設定・別起動、初回失敗と倍率変更の復旧を照合した。Settingsのカテゴリーと他の部品、独立窓の診断PNG、物理ディスプレイ間の移動を引き継ぐ。[候補・画像・復旧](../development/macos-juce-retirement-settings-combos-2026-11-30.md)

1bのMIDI/Performance OptionsとAdvanced Echoの機器・方式の欄と一覧を候補 `d476cf41…` の専用Reskia／AppKitビューへ移した。日英・1×／2×で不在機器、同じ入力、System Default、Synthの無効項目、親とAdvancedの取消し、MIDI Thru設定の別起動、初回と倍率変更の復旧を照合した。固定範囲WAVとMetronomeの回帰も確認した。Core Audio／MIDI機器の切替、再生・Echo配送、独立窓の診断PNG、物理ディスプレイ間の移動は引き継ぐ。[候補・設定・復旧](../development/macos-juce-retirement-midi-performance-combos-2026-11-30.md)

1bのMetronomeは候補 `3391eb81…` でBeat OneとOther Beatsの欄・一覧・スクロールバーを専用Reskia／AppKitビューへ移した。日英・1×／2×で選択行を先頭に開き、スクロール・取消し・確定、音符35／36の保存と別起動、初回失敗と倍率変更からの復旧、48 kHzの固定範囲WAVを照合した。共用一覧のBookmarks・Secondary・Transition・DLSを同候補で再試験した。実機の再生とカウントイン、独立窓の診断PNG、物理ディスプレイ間の移動を引き継ぐ。[候補・画像・復旧](../development/macos-juce-retirement-metronome-note-combos-2026-11-30.md)

1bのTransition Optionsは候補 `70989b68…` で境界・Segment・Patternの欄と一覧を専用Reskia／AppKitビューへ移した。日英・1×／2×で親のモーダル状態、Align時の無効、確定・取消し、フォーカス、設定の再表示、初回・倍率変更からの復旧を確認した。独立窓の画面PNGを採取した。アプリの独立窓の診断経路、実機のTransition再生、物理ディスプレイ間の移動を引き継ぐ。[候補・画像・復旧](../development/macos-juce-retirement-transition-options-combos-2026-11-30.md)

1bのDLS Conditionsの試聴先の欄と一覧は候補 `ede696e5…` の専用Reskia／AppKitビューへ移した。日英・1×／2×で選択・取消し、編集と削除の無効／有効、設定の保存・別起動、診断PNG、初回失敗・倍率変更からの復旧を照合した。条件の表示と48 kHz／44.1 kHzの範囲WAVを両候補で確認した。実機の無音・発音と物理ディスプレイ間の移動は再試験する。追加・編集ダイアログのDLS support、文字入力と警告を引き継ぐ。[候補・画像・保存と復旧](../development/macos-juce-retirement-dls-target-combo-2026-11-30.md)

1bでStandardの `Vertical Segment Playback Display` の欄と一覧を候補 `1f7489a6…` の専用Reskia／AppKitビューへ移した。日英・1×／2×で横表示の無効、縦表示の確定・取消し、画面復帰、Projectを変更しない表示設定の保存と別起動、全窓PNG、初回失敗と倍率往復からの復旧を照合した。Transportの両一覧とTree浮動時の全窓PNGを同候補で再試験した。実機再生での鍵盤追従／ページ送り、物理ディスプレイ間の移動、性能の統合試験を引き継ぐ。[候補・画像・保存と復旧](../development/macos-juce-retirement-vertical-playback-combo-2026-11-30.md)

1aのTransportは展開候補 `9eecc7b4…` でPrimary SegmentとDefault AudioPathの欄・一覧を移し、日英の1×／2×、取消し・選択・フォーカス、欠落、BookmarkとProject別の設定、別起動と固定範囲WAVを照合した。候補 `74bdca5f…` では、浮動Treeかつ子文書なしの診断PNGから抜ける状態を修正し、両一覧と閉じた欄で倍率変更時のバッファ作成失敗・復旧を再試験した。通常起動のCore Audio機器照会が応答しないため演奏中・停止後の操作、物理ディスプレイ間の移動を引き継ぐ。[候補・画像・保存と復旧](../development/macos-juce-retirement-transport-combos-2026-11-30.md)

Segmentの `Performance Boundary` は候補 `cc1873fd…` で、閉じた欄と一覧を固定Reskia／AppKitへ移した。`Start Length Proof.pro` の `Segment1.sgp` で日英1×／2×の確定・取消しとAX、2×のキー操作、無効、親窓診断PNG、一覧の初回失敗と復旧、保存・別起動を照合した。同じ候補でSecondaryとMetronomeを再試験した。閉じた欄の強制リサイズ、物理ディスプレイ間の移動、通常起動の実機再生を引き継ぐ。[Segmentの候補と証拠](../development/macos-juce-retirement-boundary-2026-11-30.md#segment-boundaryの候補一覧を退役)

候補 `a18abf71…` で、Motifの `Performance Boundary` へ同じ欄と一覧を接続した。`Motif Workflows.pro` の `accordion` で日英2×のUse Segment's Default、BeatからAlign to Beatへの変更、Esc、フォーカス復帰、Undo／Redo、保存・別起動を照合した。英語で右端のクリック、親窓診断PNG、一覧の初回失敗からの復旧と保存を確認し、Segmentの英語2×の開閉とAXも再試験した。Motif側の1×、閉じた欄の強制リサイズ、ドックと物理ディスプレイ間の移動、通常起動の実機再生を引き継ぐ。[Motifの候補と証拠](../development/macos-juce-retirement-boundary-2026-11-30.md#motif-boundaryのコンボと候補一覧)

候補 `394df530…` でSecondaryの割当欄・候補一覧・解除メニューを専用のNSView／NSPanelへ移し、実験切替 `PRODUCER_NATIVE_COMBO_POPUP` を削除した。日英ドックと英語浮動の2×、英語ドックの1×でCue A欠落、Cue Bの右端・キー確定、Esc、右クリックとDeleteでの解除、フォーカス復帰を照合した。保存・別起動、固定範囲WAV、診断PNGと初回サーフェス失敗後の再描画・保存、Segment／Motifの英語2×の回帰を確認した。Core Audio機器の直接照会が応答しないため、演奏中の無効と停止後の復帰は通常起動できる実機条件で再試験する。[Secondaryの候補と証拠](../development/macos-juce-retirement-secondary-assignments-2026-11-30.md)

候補 `780ad71b…` でBookmarksの欄・Recall一覧・更新メニューを固定Reskia／AppKitへ移した。日英2×と英語1×で `Prepared Cues` の取消し・確定、右クリックとShift＋F10の更新、保存・Undo／Redoを照合し、別起動で復元した。空・無効と12件のRecall一覧のスクロール・キー操作、診断PNGと一覧の初回失敗後の保存を確認した。共用経路を使うSecondaryとBoundaryを再試験した。再生中・録音中の呼び出し制限は通常起動できる実機で引き継ぐ。[Bookmarksの候補と証拠](../development/macos-juce-retirement-bookmarks-2026-11-30.md)

#### 直前までの受入と引継ぎ

段階2のBand・AudioPath・Scriptの表見出しを候補 `240a0405…` の専用Reskiaビューで受け入れた。日英900／1280 pt・2×の通常・ホバー・押下、狭いBandでの列幅・クリップ・行選択、AudioPathの列幅とScriptの初期化前後を照合した。全窓PNGは非活性子文書の見出しも同じ位置に採取するよう修正した。復旧後のBNP・AUP・SPPを先行候補と全バイト照合し、別起動で確認した。展開arm64の署名と全160 CTestを照合した。引き続き表セル、スクロールバー、移行用のJUCEホストと従来構成の描画を外す。[候補・画像・保存と復旧](../development/macos-juce-retirement-document-table-headings-2026-11-30.md)

候補 `7b4cb805…` でStyleのPatternsとChordMapのSignpost表の見出しを専用Reskiaビューへ移した。Styleの900／1280 pt・2×、狭い子窓のクリップ、Signpostのベベル、初回失敗からの復帰と診断PNGを照合した。Tempoを変更したSTPと、Cadenceを追加して貼り付けたCDPの保存・別起動を確認した。共用ビューを使うBand・AudioPath・Scriptを同候補で再試験した。展開arm64の署名と全160 CTestを確認した。Styleの水平バーでの移動はスクロールバーの移行に引き継ぐ。[Style・Signpostと共用経路の証拠](../development/macos-juce-retirement-style-signpost-headings-2026-11-30.md)

候補 `83861ab5…` でPatternのVariation Compatibility表の見出しを専用Reskiaビューへ移した。PatternsのAから表を開き、横スクロール往復、32行目の表示、初回作成失敗からの復旧と全窓PNGを照合した。Variation 2のM Iを編集してUndo／Redoし、保存STPと別起動での値を先行候補と照合した。[Variation見出しの証拠](../development/macos-juce-retirement-pattern-variation-heading-2026-11-30.md)

候補 `624e7ec0…` でSettingsのKeyboard ShortcutsとToolGraphの割当表セルを各1枚の専用Reskiaビューへ移した。日英Settingsの行選択と縦横のクリップ、ToolGraphのOn／Off／Partial・押下・10列目までの横移動、割当編集・Undo／Redo・保存と別起動、両面の診断PNGと初回作成失敗からの復旧を照合した。同候補で標準Releaseの全160 CTest、別場所へのarm64展開と署名、ToolGraphの範囲WAVを確認した。[両表の改修と候補の証拠](../development/macos-juce-retirement-shortcut-toolgraph-cells-2026-11-30.md)

候補 `ab8747ef…` でSettingsのショートカット表、ToolGraphの割当表、Project Treeのスクロールバーを共用Reskiaビューに移した。日英Settingsの矢印と縦横ドラッグ、ToolGraphの10列目とセル操作、Treeの縦横位置と復帰を比較した。照合した通常・押下・ドラッグのバー領域は先行候補と全画素一致した。初回作成失敗時に細いバーには枠内の状態表示を出し、再作成後の入力と診断PNGを3画面で確認した。共有する状態表示の変更後に横Sequenceの初回失敗と復旧を再試験し、標準Releaseの全160 CTestと展開arm64の署名を確認した。[スクロールバーの候補と証拠](../development/macos-juce-retirement-viewport-scrollbars-2026-11-30.md)

候補 `880484d3…` で横Timelineの時刻・鍵盤脇・文書上下と、縦Timelineの列・時刻のクラシックバーを共用Reskiaビューへ移した。日英900／1280 pt・1×／2×の横ページ送りとつまみ、英語1280 pt・2×の縦の列と時刻、両表示のTabとキーを先行候補と照合した。診断PNG、初回失敗とリサイズ時の復旧、標準Releaseの全160 CTest、展開arm64の署名を確認した。縦表示に切り替えると背後の横バーのAppKit面を隠す。Wave／Mute／埋め込みPatternレーンの個別状態は台帳の再試験対象に含める。[Timelineの候補・入力と画素の照合](../development/macos-juce-retirement-timeline-scrollbars-2026-11-30.md)

候補 `6ea2130a…` でHelpの本文・目次・索引・検索のバーを共用Reskiaビューへ移した。日英のF1、文字拡大、ページ、つまみ、履歴、OS印刷の取消し、文書へのフォーカス復帰と初回失敗後の復旧を照合した。文字拡大で可視位置を保持する場合にも、変わった範囲がつまみに反映されるようにした。本文矢印の入力反映とHelp窓を開いたままの倍率往復は台帳に引き継ぐ。[Helpの候補と証拠](../development/macos-juce-retirement-help-scrollbars-2026-11-30.md)

候補 `6d503eb8…` でWave文書の横バーを共用Reskiaビューへ移した。`Stereo.wvp` を開き、全体表示での無効状態、拡大後の矢印・ページ・つまみ、初回失敗後のループ編集と保存、別起動の全窓・専用波形PNGを照合した。専用波形を有効にした組み合わせも比較した。[Wave文書の候補と証拠](../development/macos-juce-retirement-wave-scrollbar-2026-11-30.md)

候補 `5a29d135…` でDLS Collection内のWave横バーを共用Reskiaビューへ移した。`S3 Collection.dlp` のWavesから `Tone` を開き、英語2×の1280／900 ptで範囲・矢印・つまみと初回失敗後の復旧を照合した。Instrumentへ戻りSustainのUndo／Redo・保存・別起動を確認した。[DLS Waveの候補と証拠](../development/macos-juce-retirement-dls-wave-scrollbar-2026-11-30.md)

候補 `8d3d7252…` でChordMapのChord Pathと詳細グラフのバーを共用Reskiaビューへ移した。`EditMap.cdp` の横・縦位置と画素、狭幅900 ptのMap DetailsとPathへの復帰、初回失敗後の操作と全窓PNGを照合した。素材は操作前後で全バイト一致した。[Chord Pathの候補と証拠](../development/macos-juce-retirement-chord-path-scrollbars-2026-11-30.md)

候補 `e706d784…` と `9725f33f…` でStyleのPatterns／MotifsとMotifの時刻・鍵盤脇のバーを共用Reskiaビューへ移した。`Heartland Study.stp` の英語698 pt・2×で、列幅変更後のつまみ、一覧の縦横、`accordion` の時刻・ピッチ移動を比較した。Tempoの保存と別起動、バーの初回作成失敗からの復旧を合わせて照合した。[Styleの候補と証拠](../development/macos-juce-retirement-style-scrollbars-2026-11-30.md)

2026-11-30。DLS Instrumentの鍵盤・Regionの表示とエンベロープを標準Reskia Releaseの専用NSViewへ移した。展開候補 `040592bc…` で狭い窓のスクロール、SustainのUndo／Redo、DLPの保存と別起動、全窓PNGを照合し、対象の2面を選ぶ切替を削除した。先行候補と試作の範囲WAVは入力・編集後それぞれで一致した。Core Audioが機器列挙で応答しない間は、機器照会を省いた同条件でGUI・オフラインWAVを比較した。実機の白鍵・黒鍵の試聴は、通常起動できる環境で再試験する。[候補・画像・保存の照合](../development/macos-juce-retirement-dls-instrument-2026-11-30.md)

同じ `040592bc…` で `Stereo.wvp` の波形を試作設定で開き、選択とズーム、ループ端のEscとUndo／Redo、保存・別起動、専用PNGと全窓PNGを再試験した。共用クリップ変更の回帰として、縦TimelineのWave配置のドラッグ・保存・別起動と、日本語900 pt・2×の横Sequenceの鍵盤・ドラッグ・保存も照合した。Velocity／Echoの保存・別起動は先行候補の証拠を引き継ぐ。和声・Mute・Pattern列の未確認状態と縦Timelineの可視更新p95は段階3へ進める。[共用クリップの再試験](../development/macos-juce-retirement-dls-instrument-2026-11-30.md#共用描画の再試験) · [縦Timelineの状態別記録](../development/macos-juce-retirement-vertical-timeline-2026-11-30.md)

段階2の「Segment PropertiesのLoopタブ」は展開候補 `58f2d9b7…` で、日本語900 pt・英語1280 ptの各2×を照合した。枠・チェック・スピンは専用NSView、Repeatと両時刻方式の数値欄はAppKitに接続した。編集後に旧peerが専用面を覆う問題をコンテナの分離で修正し、Tabと負数警告からの復帰、Undo／Redo、保存・別起動を確認した。保存SGPは日英の先行・試作で一致した。共用のSegment開始時刻も編集・保存・別起動を再試験した。[Loopと共用表示の証拠](../development/macos-juce-retirement-segment-loop-2026-11-30.md)

候補 `6a528d8b…` では部分表示の数値欄もAppKitでクリップし、英語1280 pt・1×の編集・別起動、2×のResetとUndo、スクロール、初回・リサイズ失敗からの再描画と保存を確認した。候補 `782636dd…` で枠・チェック・スピン・数値欄を標準Reskia Releaseへ切り替え、日英2×の通常操作、保存・別起動、診断PNGと強制失敗からの復帰を再試験した。Loopの残る見出し、Reset、スクロールバーと警告は共通部品の移行に含める。[Loopの1×・スクロール・復旧](../development/macos-juce-retirement-segment-loop-2026-11-30.md#数値欄の見切れとサーフェス障害) · [標準Releaseへの切替](../development/macos-juce-retirement-segment-loop-2026-11-30.md#標準reskia-releaseへの切替)

Segment PropertiesのInfoは候補 `c7095af9…` でSubject・Author・Copyrightを試作し、日英2×の入力・IME、確定・取消し・Tab、Undo／Redo、保存・別起動を照合した。AppKitの単行欄が受け取るショートカットを、その欄の窓がキーウィンドウである間に限定した。保存したSGPは各言語で先行候補と一致した。[単行入力の候補と証拠](../development/macos-juce-retirement-segment-info-2026-11-30.md)

Info単行欄は候補 `0f18f91d…` で英語1×の編集・保存・別起動、2×で見切れるまでスクロールしたときの編集中の値とフォーカスの保持を照合した。標準Reskia候補 `6ac1ccd4…` で3欄を既定にし、日英2×の通常操作、保存・別起動、スクロール、浮動Propertiesの診断PNGを再試験した。[単行欄の見切れと等倍表示](../development/macos-juce-retirement-segment-info-2026-11-30.md#見切れと等倍表示) · [標準Releaseへの切替](../development/macos-juce-retirement-segment-info-2026-11-30.md#標準reskia-releaseへの切替)

標準Reskia候補 `e86b70ab…` でSegmentのInformationをAppKit複数行入力に移した。日英2×と英語1×で、Returnの改行、Escでの復元、Command＋Returnでの確定、文書Undo／Redo、保存・別起動を確認した。保存SGPは先行と全バイト一致し、診断PNGとTabの順序も照合した。[複数行入力の受入](../development/macos-juce-retirement-segment-info-2026-11-30.md#informationの複数行入力)

標準Reskia候補 `56cc63e5…` でSegment InfoのVersion 4欄をAppKitへ移した。日英2×で65535までの値、GUIDボタンとのTab、Undo／Redo、保存と別起動、診断PNGを照合した。日英で保存SGPが先行と全バイト一致し、破損した `vers` の読み取り専用も確認した。[Versionの候補と証拠](../development/macos-juce-retirement-segment-info-2026-11-30.md#versionの4数値欄)

標準Reskia候補 `b6cc3695…` でEdit GUIDのAppKit欄を標準にし、試作用の切替を削除した。SegmentとDLS Waveの入口で、選択、生成・確定・取消しと元のボタンへのフォーカス復帰、Undo／Redo、保存・別起動を照合した。Segmentの参照更新・埋め込みコピーの保持とDLS WaveのGUID以外のバイト一致を確認した。[Edit GUIDの標準候補と証拠](../development/macos-juce-retirement-guid-file-details-2026-11-30.md#edit-guidの読み取り専用欄を標準化)

標準Reskia候補 `1e622509…` でEdit GUIDのタイトル、GUIDラベルと3ボタンを専用Reskiaビューへ移し、値欄とボタンの入力をAppKitで提示する。生成前後の無効・有効、ホバー・押下、EscとReturn、保存・別起動と参照更新を照合した。AppKitの同じコンテンツから値欄を含む診断PNGを採取し、初回失敗の状態表示、復旧・編集・保存を再試験した。SegmentからDLS WaveとToolGraphへ同じダイアログを照合した。移行用peerとモーダル制御は外枠の段階に残る。[候補・画素差・保存と復旧](../development/macos-juce-retirement-guid-file-details-2026-11-30.md#edit-guidの本文とボタン)

`Container ToolGraph Proof.pro` の `Velocity Order.tgp` と `Showcase.cop` のInfo入力をAppKitへ移した。日英2×でTab、確定・取消し・Undo／Redo、保存と別起動を確認し、TGPとCOPは各条件で先行と全バイト一致した。候補 `0488d7e4…` でContainerの読み取り専用Fileを再試験し、パス末尾の表示、全パスのコピー、狭い窓のTabによるスクロール、診断PNGと英語1×を照合した。[文書Infoの候補と証拠](../development/macos-juce-retirement-document-info-2026-11-30.md)

候補 `d245cae7…` でSegmentのBoundaryの枠・説明・チェック・ラジオと、Motifの共用ラジオを専用Reskiaビューへ移した。日英2×と英語1×の通常操作、無効・押下とフォーカス、保存・Undo／Redo・別起動、診断PNGと初回作成失敗の復旧を照合した。MotifのCut OffとTiming、Segmentの範囲WAVを先行候補と比較した。再生境界のコンボとポップアップ、Motifの親枠・チェック、Propertiesのpeer、Core Audioでの実機遷移は引き継ぐ。[Boundaryの候補と証拠](../development/macos-juce-retirement-boundary-2026-11-30.md)

Boundaryのメニューを開く追加比較で、専用ビューに移したCut Offがメニューに重なった。独立したポップアップ窓に出す修正を入れ、候補 `21ec673d…` の英語1280 pt・2×で重ね順、Esc、マウス選択とフォーカス復帰を再試験した。メニューの生成・描画は共通ポップアップの段階で移す。[メニューの画像と操作](../development/macos-juce-retirement-boundary-2026-11-30.md#再生境界メニューの重ね順)

段階2のAdd New Tracksは、標準候補 `fb3285ad…` で一覧・空白・枠・選択・フォーカスを専用Reskiaビューへ移した。`UIF-07-01` の `Project2.pro` で、日英2×の4行範囲選択、EscとTab、確定・Undo／Redo、保存と別起動を確認した。診断PNGと初回作成失敗からの復旧・保存を照合した。ボタン、窓と入力のpeer、新規Segmentからの入口とCommand＋クリックは継続する。[Add New Tracksの候補と証拠](../development/macos-juce-retirement-track-choices-2026-11-30.md)

段階2のPChannel一覧は標準候補 `2a92de87…` で行・空白・枠・選択・フォーカスを専用Reskiaビューへ移した。 `Velocity Order.tgp` の2〜17の範囲追加、Home／End、占有済みの1での無効、取消し、履歴・保存と別起動を照合した。同じ候補でBandとMuteから17の追加・取消し・保存と別起動を照合した。診断PNG、初回失敗後の編集・保存、3素材の範囲WAVを確認した。スクロールバー、数値欄、ボタンとモーダル入力ホストは継続する。[PChannelの候補と証拠](../development/macos-juce-retirement-pchannel-choices-2026-11-30.md)

同じ段階のSettings → Keyboard Shortcutsは候補 `a028ab7f…` で列見出しを標準の専用Reskiaビューへ移した。日英900 pt・2×で通常・ホバー・押下・解放、横スクロール時のクリップ、カテゴリー切替、診断PNG、初回失敗からの復旧を比較した。ショートカットの表セル・カテゴリー・スクロールバーは残る。[Settingsの候補と証拠](../development/macos-juce-retirement-settings-header-2026-11-30.md)

ToolGraphの列見出しと並べ替えの半透明像を候補 `36f2bab8…` の専用Reskiaビューへ移した。 `Velocity Order.tgp` の日英2×で押下、列移動と割当、Esc・範囲外ドロップ、Undo／Redo、保存と別起動、範囲WAVを照合した。ドラッグ中の診断PNG、初回失敗からの復旧と保存、空一覧を比較した。列見出し専用のJUCEスナップショット生成を標準経路から外した。共用ラスタの横SequenceとSettings見出しを再試験した。割当表のセル、Tool Paletteのドラッグ像と他の見出しは後続。[ToolGraphの候補と証拠](../development/macos-juce-retirement-toolgraph-header-2026-11-30.md)

### 段階ごとの記録

2026-11-30。段階0の先行arm64候補、署名、固定版ReskiaとProject一式のハッシュを照合した。台帳に描画命令、組版、生成元、バッファと提示、リンク元を追記し、短命なビュー、OS／プラグイン所有面、診断PNG、Help印刷と復旧経路を分けて記録した。比較候補の通常ログと静的なJUCE依存を証拠に残した。[起点の検証](../development/macos-juce-retirement-baseline-2026-11-30.md) · [台帳の依存追跡](../development/macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

段階1は、横Sequenceの展開済みピアノロール・鍵盤とルーラー右側を分離した。既存Canvasから入力・編集座標を引き継ぎ、独立ターゲットの固定ReskiaとSkParagraphで専用NSViewへ提示する。TreeからEditPositionを開き、日本語900 ptと英語1280 ptを各1×／2×で比較した。白鍵・黒鍵、ドラッグとEsc、保存・別起動、専用PNG、初回・リサイズ失敗の復旧を確認した。専用面に対する旧位置線の背景採取を除き、直後の候補 `8bd4aa79…` で影響範囲の再試験を開始した。この時点では `PRODUCER_NATIVE_SEQUENCE=1` で試作を選んだ。後続候補 `47ed90e0…` で切替を削除し、専用面が見えているときの全窓PNGもAppKitに接続した。従来構成とほかの画面の診断PNGは後続の退役対象。[候補・操作・再試験](../development/macos-juce-retirement-sequence-2026-11-30.md)

段階2は「Properties共通枠／開始グループ、時刻欄、スピン、チェック」の日本語900 ptを照合した。`Start Length Proof.pro` のSegment1を開き、浮動Propertiesの「セグメント」タブの開始時刻の枠とラベル、上下スピン、チェックを専用NSViewへ移し、5数値欄をAppKitのフィールドエディターに接続した。候補 `ae02604b…` でTab／Shift＋Tab、スピンとチェック、Esc／Return、Undo／Redo、保存・別起動を確認した。同候補に変えた後、横Sequenceを開いた同じプロセスで2×→1×→2×の再描画を確認した。Properties側は一般テキスト、狭幅と日英IMEへ展開する。[開始時刻枠と部品](../development/macos-juce-retirement-segment-start-2026-11-30.md) · [横Sequenceの倍率往復](../development/macos-juce-retirement-sequence-2026-11-30.md#旧ラスタの範囲を削った候補)

同段階で新規ファイル・トラック追加・BandのPChannel一覧の行と、設定の「キーボードショートカット」の表見出しを分離した。選択・複数選択と取消し、追加後のUndo／Redo・保存・別起動、表見出しの通常・ホバー・押下と解放を照合した。表見出し候補は `650d126b…`。続いて `Count Study.pro` のMetronome Optionsから、Beat One Note valueの独立した128行の一覧を専用NSViewで描く候補 `2363a56c…` を照合した。スクロール・Esc・クリックでの確定・フォーカス復帰と別起動でのB 1を確認した。[共通の一覧行、表見出しとMetronome](../development/macos-juce-retirement-common-controls-2026-11-30.md)

書き出しとStylePlayerの進捗を候補 `ffb7c83a…` の専用NSViewへ移した。`BandProject.pro` の確定・未確定の進捗、取消しと範囲WAV、`StylePlayer Proof.pro` の試聴・停止とCore Audioを実機で照合した。[進捗の候補と比較結果](../development/macos-juce-retirement-progress-2026-11-30.md)

「コンボ・ChoiceList、表示サブメニュー、Trigger・Marker・Scriptの親子メニュー」のうち、`Secondary Slots.pro` のSecondary Segment 1の候補一覧をアプリのAppKitパネルと固定Reskiaへ分離した。Cue A欠落時の149×41 pt、全幅のホバー、Esc、右端クリックと下矢印・ReturnによるCue Bへの変更、元の欄へのフォーカス復帰を候補 `a74c3c44…` で照合した。別のコンボと階層メニューのほか、警告と一般テキストを同段階に引き継ぐ。[Secondaryの採取記録](../development/macos-juce-retirement-common-controls-2026-11-30.md#secondaryの候補ポップアップ)

「保存・FileOutput・警告、既定生成アラート、変数入力」のうち、単一ボタンの生成警告の本文・アイコンを候補 `4c3dd13e…` の専用NSViewへ移した。`S3 Study.pro` のDLS試聴先に1 Hzを入力した親付き警告と、New Projectの空の名前を確定した既定生成の警告を開き、折返し、配置、OKと元の状態を照合した。保存確認、FileOutput専用警告、警告のボタン帯は引き継ぐ。[単一ボタンの警告](../development/macos-juce-retirement-warnings-2026-11-30.md)

「単行・複数行入力、Edit GUID、File Details、Lyric、Tree改名、Help検索」のうち、 `Windows Focus Baseline.pro` の `DenseStrips.sgp` のF2による改名をAppKit単行欄に移した。候補 `37acead1…` で日英の入力、日本語の候補表示とEsc、コピー・貼り付け、欄内のUndo／Redo、確定後のTreeへの復帰、保存と別起動を照合した。[Tree入力の候補と証拠](../development/macos-juce-retirement-tree-input-2026-11-30.md)

`Count Study.pro` のHelpをF1で開き、索引と本文検索の単行欄をAppKitに移した。候補 `c11705e6…` で日本語の変換・取消し・確定、日英の結果から本文への移動、英語の未一致とTab、閉じた後の元の文書を照合した。共用のAppKit単行入力を接続した候補でTree改名を保存・別起動まで再試験した。[Help入力の候補と証拠](../development/macos-juce-retirement-help-input-2026-11-30.md)

`Script Audition Proof.pro` の `Scene Controller.spp` ではAppKit複数行ビューを子文書のpeerに載せた。候補 `a13ebcbc…` で長い行の移動、選択・コピー・貼り付け、IMEの取消しと確定、文書のUndo／Redoと保存・別起動を照合した。横スクロール後のAX領域と、未保存の文面を残したHelpの開閉も比較した。編集後の固定範囲WAVと48 kHzの実機Core Audioを照合した。[Script Source入力の候補と証拠](../development/macos-juce-retirement-script-input-2026-11-30.md)

同じ台帳行の `Edit GUID` とFile DetailsのパスをAppKitの読み取り専用欄に接続した。`Identity Proof.pro` のSegment Infoでは生成・Esc・保存・Undo／Redo・別起動と参照更新、変更前後の範囲WAVを照合した。`S3 Study.pro` のDLS Wave Infoでは選択中のEscを修正し、奥のPropertiesへの復帰とDLPの保存・Undo／Redoを確認した。`Meter Study.pro` と `Container ToolGraph Proof.pro` ではパスの選択・コピーと読み取り専用、欠落Runtimeの表示、操作後のProjectの保持を確認した。調整した文字幅・ベベルとDLS Waveの通常別起動、両Projectの実機再生は再試験対象。[読み取り専用入力の候補と証拠](../development/macos-juce-retirement-guid-file-details-2026-11-30.md)

同じ入力行のLyric Properties本文では `Event Track Study.pro` の `Segment1.sgp` を開き、第2小節第2拍からF11で表示した。英語入力、Esc、空欄の `Empty`、Cycle、日本語変換とTabでの確定、保存・Undo／Redoと別起動、範囲WAVを照合した。警告は1 HzのDLS試聴先とNew Projectの空欄の生成警告で、ボタン帯とOKボタンも専用NSViewで描き、ホバー・押下・Returnと閉じた状態を照合した。最新試作の全160 CTestと展開時の署名を照合した。MacのCore Audioが応答しない間は、音声デバイスなしを返す診断条件を両候補に用いた。共通入力の通常起動、歌詞通知、GUIDとDLS Waveの実機再生、未移行の複数ボタン・保存の警告を台帳へ引き継ぐ。[Lyric本文](../development/macos-juce-retirement-lyric-input-2026-11-30.md) · [警告のボタン状態](../development/macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試) · [試作の静的依存](../development/macos-juce-retirement-baseline-2026-11-30.md)

独立に開始した段階3の横Sequenceの開いたCCレーンでは、`Controller Proof.pro` の `Curve Proof.sgp` で曲線と選択・位置線を専用NSViewへ移した。候補 `edeb91e6…` でPBendのハンドル操作・Esc・Undo／Redo・保存・別起動、Expressionの表示、開閉と水平ズーム、専用PNGと初回失敗からの復旧を照合した。保存SGPと変更前後の範囲WAVは先行候補と一致した。30回のクリックの可視反映と撮影時間を含む上限、描画・提示の時間と更新の範囲を記録した。見出しと開閉・要約、通常起動の実機再生を引き継ぐ。[開いたCCレーンの候補と証拠](../development/macos-juce-retirement-controller-lanes-2026-11-30.md)

横のTempo／TimeSig行のうち、TimeSigの拍線、選択、グループ別の拍子とスクロール時の継承表示を専用ビューに載せた。`Meter Study.pro` の `Meter Groups.sgp` を候補 `d02f4f7a…` で開き、Group 1の6/8とGroup 2の5/8、横スクロール、Group 2の7/8への変更と保存・Undo／Redo・別起動、範囲WAVを照合した。見出しは既存ホストが提示する。通常起動での実機再生を引き継ぐ。[TimeSigの候補と証拠](../development/macos-juce-retirement-time-signature-2026-11-30.md)

同じ台帳行のTempoを候補 `292b0cbc…` で照合した。`Tempo Boundary.sgp` の同拍内にある96.50と120.00をCycle Temposで切り替え、入力取消し、111.75への変更、TimeSigとの併用、保存・別起動と範囲WAVを確認した。文字の斜体、選択と拍線、専用PNG、および共用する横Sequence／CCの起動画面を採取した。[Tempoの候補と証拠](../development/macos-juce-retirement-time-signature-2026-11-30.md#tempoの同拍内の切替と拍子変更)

横のMarkerとLyricを候補 `493cd290…` で照合した。`Event Track Study.pro` の `Segment1.sgp` で上段のMarkerを第2小節第2拍第2 Gridへ移し、下段のEnter Switch Pointを保持した。保存・Undo／Redo・別起動と範囲WAVを照合した。Lyricの本文・同拍の切替・選択背景を直接描き、同じ候補で本文の日英入力、保存と復元、Help検索とTree改名も再試験した。実機のMarker遷移とLyric通知を引き継ぐ。[MarkerとLyricの候補と証拠](../development/macos-juce-retirement-marker-row-2026-11-30.md)

同じProjectのGrooves行を候補 `70bfbc72…` の専用ビューに載せた。第2小節の `Fill (2-4) [Seq]` からF11でGroove Levelを3→4へ変更し、選択、継承表示、保存・Undo／Redo・別起動、範囲WAVを照合した。保存差はレベル1 byte。音声デバイスを切り離した条件で操作したため、通常起動の実機再生と共用ビューの演奏中の位置線を引き継ぐ。[Groovesの候補と証拠](../development/macos-juce-retirement-command-row-2026-11-30.md)

横のBands行を候補 `1377c12b…` で照合した。Sequenceのない `S4 Integration.pro` の `Embedded.sgp` でも専用ビューを接続するよう変更し、名前の取消し・確定、空の拍、横スクロール、保存・別起動、専用PNGと範囲WAVを先行候補と照合した。SGPはBand名の `UNAM` だけが変わった。共用ビューの接続条件が変わったため、Sequenceと先行する時刻行、特にSequenceのない文書の再試験を行う。実機でのBand切替再生と、同拍に複数のBandがある場合を引き継ぐ。[Bands行の候補と証拠](../development/macos-juce-retirement-band-row-2026-11-30.md)

横のMute本体を候補 `279f5a63…` で照合した。 `Event Track Study.pro` の `Segment1.sgp` で折りたたみと再展開、ドラッグのEsc、PChannel 2の第2小節第2拍だけの解除を試し、保存・Undo／Redo・別起動を確認した。解除後の範囲WAVは先行候補と一致した。実機での消音・Remap、PChannel一覧の編集と行送り、連続ドラッグの確定を引き継ぐ。[Muteの候補と証拠](../development/macos-juce-retirement-mute-row-2026-11-30.md)

横のChordMap・Chord・Signpost本体を候補 `7e1122d7…` の専用ビューへ移した。 `S4 Integration.pro` の `Embedded.sgp` で参照一覧の取消し、CadenceとChord名の変更、Bands・Groovesの回帰、保存・別起動、範囲WAVを照合した。網掛けの比較範囲と保存SGPは一致した。欠落参照、組み込みPatternのないChord行、複数グループ、水平スクロールと実機再生を引き継ぐ。[和声3行の候補と証拠](../development/macos-juce-retirement-harmony-rows-2026-11-30.md)

横SequenceのPart開閉ボタンを専用ビューに取り込み、専用面に置いていた切り欠きを除いた。旧描画メニュー、環境変数と試験用の切替を削除し、Reskia Releaseの既定とした候補 `47ed90e0…` を日本語900 pt・英語1280 ptの各1×／2×で試験した。通常表示、専用PNG、AppKitの全窓PNGを比較し、初回・リサイズ失敗後の白鍵・黒鍵、ドラッグ・Esc、保存・Undo／Redo、別起動での復元を再試験した。機器を使う再試験を引き継ぐ。[既定経路と全窓PNG](../development/macos-juce-retirement-sequence-2026-11-30.md#reskia-releaseの既定経路と全窓png)

横のStyles行を候補 `eb732de6…` の専用ビューへ移した。 `S4 Integration.pro` のExternalでRelative Style 4/4の候補をEscで閉じ、Measureを1→2へ変更した。保存・Undo／Redo・別起動、専用PNGを照合した。Fileから範囲WAVを書き出し、先行候補の編集前・編集後とそれぞれ全バイト一致した。[Style参照の候補と証拠](../development/macos-juce-retirement-style-row-2026-11-30.md)

Segment Triggerの候補 `96d0f672…` とScript Routineの候補 `176b54b8…` を、 `Timed Event Proof.pro` の `Trigger Score.sgp` で照合した。Child PulseのBoundaryをBeatからBarlineへ、Cue ScriptのSoundをAt Time StampからBefore Time Stampへ変更した。両方で選択と取消し、位置を保った保存・Undo／Redo・別起動・範囲WAVを確認した。実機再生、同拍の複数イベント、物理時刻方式と参照欠落を引き継ぐ。[TriggerとScript Routineの候補と証拠](../development/macos-juce-retirement-trigger-script-rows-2026-11-30.md)

候補 `04f8cc38…` でParameter ControlとEchoを専用ビューに載せた。 `Velocity Arrangement.sgp` のVelocity曲線の開始値0.25→0.40、 `SfxAlarm.sgp` の時計時刻のEchoでWetDryMix 25→26、要約と再展開を比較した。保存、Undo／Redo、別起動、専用PNGと範囲WAVを確認した。Echoの音の変化を聴取できる条件、Music TimeのEchoと実機再生、輪郭差の追試を引き継ぐ。[ParameterとEchoの証拠](../development/macos-juce-retirement-parameter-rows-2026-11-30.md)

候補 `28992e6f…` で横Waveの展開中のレイヤー本体を専用ビューに載せた。Clock TimeのChimeの減衰とSfxAlarmの開始、Music TimeのClickのドラッグを別素材で比較した。配置・波形・罫線、Undo／Redo、保存・別起動と固定範囲WAVを照合した。Variation部品と折りたたみ、Treeからのドロップ、重なり、実機再生を引き継ぐ。[横Waveの証拠](../development/macos-juce-retirement-wave-rows-2026-11-30.md)

縦Timelineは候補 `125c08cd…` で鍵盤とピアノロール、 `7b58476c…` でルーラー、 `9eee054a…` でCCと時刻イベントを専用ビューに載せた。 `Vertical Integration.pro` を開き、範囲、Music／Clock、拡大と縮小、ノート・Expression・Triggerの移動とEsc、横表示からのUndo／Redo、保存・別起動、縦の専用PNGと全窓PNG、範囲WAVを照合した。入力から可視更新までの計時、日英と倍率の組み合わせ、実機再生、位置線の部分更新は継続する。[縦Timelineの証拠](../development/macos-juce-retirement-vertical-timeline-2026-11-30.md)

縦の専用列は `ad9ea2bd…` でWave・Velocity／Echo・ChordMap・Mute・Pattern本体を接続し、 `3adc924c…` で見出しを追加した。 `Vertical Integration.pro` のClickの移動と、 `Vertical Parameter.pro`・ `Case.pro` の曲線編集は、Esc、Undo／Redo、保存・別起動を先行候補と照合した。ChordMap・Mute・Patternの編集、見出しのメニューとフォーカス、最新候補の再試験を引き継ぐ。

並行する段階5では、GUIなしの独立ホストからAUの同一インスタンスのCocoaビューを取得した。合成VST3はheadless公開APIから専用controllerを得られなかった。SDKでcomponentとcontrollerを保持する独立ホストでは、専用NSViewの接続・解除、パラメーター変更を含むブロック処理、状態保存・別プロセスでのパラメーターと音声の復元を確認した。製品の汎用窓とVST3 SDK／AUの接続、専用ビューからの入力、AUv3、Core Audioと範囲WAVは後続。[先行試験とVST3の追試](../development/macos-juce-retirement-plugin-probe-2026-11-30.md#2026-12-01のvst3-sdk追試)
