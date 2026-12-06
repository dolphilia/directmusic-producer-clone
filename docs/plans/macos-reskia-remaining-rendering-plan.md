# macOS C++版に残るJUCE描画のReskia移行計画

**2026-11-30に次段階へ移行。** Reskia移行はJUCE描画の退役に着手できる段階まで進んだ。以下は比較基準と実行記録として保存し、残る確認は新計画の該当段階で扱う。macOS C++版の描画に関する今後の実施順序と受入条件は[JUCE描画退役の完了計画](macos-juce-rendering-retirement-completion-plan.md)を正本とする。

2026-11-29。前回受け入れたクラシック外観と編集操作を基準に、`apps/desktop` が描く画面の残りをReskiaへ移す。前回のarm64展開候補と現在の作業ツリー（ベース `d9ecc76d`）を比較の起点とする。Reskia対応済みの領域も、隣接する未移行描画と最後の画面合成を照合する。既存のJUCEコンポーネントから編集、フォーカス、コマンド処理を引き継ぎ、AppKitの窓管理を利用する。C移植は別計画で扱う。[前回の受入結果](macos-reskia-rendering-migration-plan.md#受入結果と配布判断) · [展開候補の統合検証](../development/macos-reskia-integrated-2026-11-29.md)

## 残る描画の台帳

「一部対応」は、切替可能な領域とJUCE描画が同じ画面にある。各行は着手時点のコード調査に基づく。JUCEの既定部品から呼ばれる描画、表示中だけ生成するポップアップ、子コンポーネント等の実行経路は、第0段階で通常GUIから確認する。

| 対象 | 残る描画と調査箇所 | 段階 |
| --- | --- | --- |
| 共通のクラシック部品 | テキスト入力枠、表の列見出し、上下スピン、開閉ボタン、チェックボックス、ラジオボタン、グループ枠、ズームボタン、コンボボックスの子ラベル。JUCE標準のラベル、トグル、スライダー、進捗バー、既定のポップアップ描画を使う呼び出し元も確認する。[共通部品](../../apps/desktop/src/appearance/ProducerLook.cpp) | 1・5 |
| Propertiesとアプリ内ダイアログ | 共通タブは一部対応。ページ背景・罫線、時刻・範囲・境界の枠、DLSスライダー、Wave専用タブとスライダー、一覧や固有ボタン。新規文書・Segment作成、トラック追加・PChannel選択、音符一括編集・配色、参照・時刻イベント、保存警告、とりわけフォーカス枠や無効状態を照合する。[Properties](../../apps/desktop/src/editors/ProducerProperties.cpp) · [Wave固有部品](../../apps/desktop/src/editors/WaveEditor.cpp) · [保存・警告](../../apps/desktop/src/Main.cpp#L775) | 1・5 |
| Project Treeと作業領域 | Treeの行・枝線・開閉・文書アイコン、インライン改名、外枠とドック境界、ドラッグ像・挿入ガイド。メインの背景、ツールバーの区切りとつかみ、ステータス行、最小化した子文書ボタン、ツールチップとポップアップの残り。[Treeと作業領域の描画](../../apps/desktop/src/Main.cpp#L466) · [子文書の管理](../../apps/desktop/src/appearance/Workspace.cpp) | 2・5 |
| ツール・補助窓 | アプリ設定の表とリスト、浮動ツールの枠と独自部品、Output／Synth Status、Secondary、DLS Conditions、Transport Options、Bookmarks、StylePlayer、プラグイン一覧、書き出し進捗と警告。実行時に生成するウィンドウと内側の描画を両方台帳に入れる。[設定](../../apps/desktop/src/appearance/ApplicationSettings.cpp) · [浮動ツール](../../apps/desktop/src/appearance/FloatingStatusWindow.cpp) · [Output Status](../../apps/desktop/src/appearance/OutputStatusToolbar.cpp) · [Secondary](../../apps/desktop/src/appearance/SecondaryToolbar.cpp) | 2・5 |
| オフラインHelp | 目次ツリー、索引・検索結果、記事のテキストと図、リンク、フォーカス表示、ナビゲーション。一部を共通部品として引き継ぐ。検索欄の入力描画は段階5で照合する。[Help画面](../../apps/desktop/src/appearance/HelpWindow.cpp) · [日本語表示の受入](../development/macos-help-06-2026-11-28.md) | 2・5 |
| AudioPath、Container、ToolGraph、Script | 画面固有の描画が残る。AudioPathの4列・バッファと効果一覧、Containerの各一覧、ToolGraphのツール・PChannelと順序、Scriptのルーチン・変数・SourceとMessage Window。[AudioPath](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [Container](../../apps/desktop/src/editors/ObjectGraphEditor.cpp) · [ToolGraph](../../apps/desktop/src/editors/ToolGraphEditor.cpp) · [Script](../../apps/desktop/src/editors/ScriptEditor.cpp) · [Message Window](../../apps/desktop/src/editors/ScriptMessageWindow.h) | 3・5 |
| 一部対応の文書エディター | Style Designerの一覧・見出しとPattern／Motifの残る子部品、Wave Track専用画面・Properties、Band／DLSの背景・一覧と子部品、ChordMapの残る表と枠、Chord・ChordMap等のPropertiesで使う和声鍵盤。共通部品の移行後も、各画面固有の背景・クリップ・選択表示を確認する。[Style](../../apps/desktop/src/editors/StyleEditor.cpp) · [Band](../../apps/desktop/src/editors/BandEditor.cpp) · [DLS](../../apps/desktop/src/editors/DlsEditor.cpp) · [ChordMap](../../apps/desktop/src/editors/ChordMapEditor.cpp) · [和声鍵盤](../../apps/desktop/src/editors/HarmonyKeyboard.cpp) | 3 |
| 横表示Segmentの共通描画 | 共通ルーラー、Music／Clock目盛り、ループ境界、全トラックをまたぐ位置線、トラック名・区切り・範囲選択、ドラッグのキャプションやガイド、Pattern子ビューの上に重ねる境界。Sequence・Pattern・Waveの移行済み領域とクリップ、描画順、オーバーレイの合成を確認する。[位置線と重ね描き](../../apps/desktop/src/editors/Timeline.cpp#L4072) · [横表示の本体描画](../../apps/desktop/src/editors/Timeline.cpp#L7102) | 4 |
| 横表示Segmentの各トラック | Tempo・TimeSig・Band、Chord・ChordMap・Signpost・Command、Marker・Lyric、Mute、Parameter Control／Echo、Style参照・Segment Trigger・Script Trackなどの残る行、イベント、選択・操作中の表示。トラック種別は実装の行の分岐と突き合わせ、共有する描画をまとめて移す。[横表示の本体描画](../../apps/desktop/src/editors/Timeline.cpp#L7102) | 4 |
| 縦表示Segment | 鍵盤、ルーラー・境界、音符、描画対象の各トラック列、WaveのVariation、操作中の表示。横表示の座標変換を共有できる箇所と縦表示固有の処理をそれぞれ照合する。[縦表示の実装](../../apps/desktop/src/editors/VerticalSegment.inc#L502) · [縦型Segmentの検証](../development/macos-vertical-segment-08-2026-11-24.md) | 4 |
| 文字入力と画面への出力 | JUCEの `TextEditor`・子ラベルが描く文字、選択、キャレット、変換中の下線、パスワードなどの表示を使用箇所から調べる。現行のReskiaもJUCEが整形したグリフの輪郭を利用し、描いた画像は最後にJUCEで合成する。高水準の描画と画面への合成をそれぞれ完了判定に含める。[入力枠の実装](../../apps/desktop/src/appearance/ProducerLook.cpp#L205) · [ラスタ出力](../../apps/desktop/src/appearance/ReskiaRaster.cpp#L371) · [AppKitホスト](../../apps/desktop/src/appearance/AppKitWindow_mac.mm#L133) | 5・6 |

対象はアプリが描画を所有する領域。macOSが描くタイトルバー・システムメニュー・ファイル選択・印刷パネル・日本語IME候補一覧と、他社プラグインが描く埋め込み画面は、ネイティブ表示と操作の回帰を確認する。アプリ固有の警告・ダイアログ・プラグイン一覧は移行対象とする。[AppKitの窓](../../apps/desktop/src/appearance/AppKitWindow_mac.mm) · [Helpの印刷](../../apps/desktop/src/appearance/HelpPrint_mac.mm) · [プラグイン一覧](../../apps/desktop/src/appearance/PluginInstruments.cpp)

## 実施順と受入条件

| 段階 | 実施内容と受入条件 |
| --- | --- |
| 0. 基準と検証台帳 | 上の台帳を画面・描画関数・状態・描画方式・比較素材・受入結果の単位に分解する。`paint`、`paintOverChildren`、`LookAndFeel` の `draw*`、各リスト・表・ツリーの描画コールバックとJUCE標準部品の生成・テーマ指定を棚卸しする。日本語／英語、通常／押下／無効／フォーカス、一時的なポップアップとエラーを含め、画面単位の切替と実際の描画経路をログで識別できるようにする。前回の署名済み候補と既存の比較素材を固定し、差がある場合は素材・設定・候補の違いを記録する。 |
| 1. 共通部品とProperties | **最初の実装はSegment Propertiesの「セグメント」タブ**。共通タブの既移行部分に続き、ページのグループ枠・時刻欄のベベルと上下スピン・チェックボックスをReskiaへ切り替える。入力値・上下ボタンのリピート・Tab順・フォーカス枠・取消し・保存と別起動を比較する。続いて表見出し、ラジオ、進捗、各ダイアログへ広げる。標準JUCE部品が残るアプリ内の面は既存のクラシック配色・サイズ・状態表示を適用する。 |
| 2. Tree、作業領域、補助窓とHelp | Project Treeの枠・行・枝・選択から始め、ドラッグ像、ツールバーと補助窓、Helpへ進む。Treeではキー操作、改名確定・取消し、ドック・浮動、2文書へのフォーカス復帰、Waveの有効／無効なドロップを比較する。Helpでは日英の目次・索引・検索、本文の改行とリンク、戻る／進む、F1から開く記事、印刷ダイアログへの引き渡しを照合する。[Treeの既存受入](../development/wgui-08-03-2026-11-20.md) · [ドックの既存受入](../development/wgui-04-02-2026-11-20.md) · [Help](macos-help-reconstruction-plan.md) |
| 3. 文書エディター | ContainerとToolGraphのリスト・表から始め、Script、AudioPath、移行済み6種の残りへ進む。表の列順・選択・有効範囲、Drag／Undo、保存・別起動を同じ素材の別コピーで比較する。AudioPathの効果順とSend、Containerの外部／埋め込み参照、ToolGraphのPChannel割当、Scriptの診断とSourceを照合し、音声・実行に関係するものは既存の範囲WAVとイベントログを再試験する。[Container](../development/reconstruction-gui-container-2026-11-12.md) · [ToolGraph](../development/reconstruction-gui-toolgraph-2026-11-12.md) · [Script](../development/reconstruction-gui-script-designer-2026-11-12.md) · [AudioPath](../development/reconstruction-gui-audiopath-designer-2026-11-12.md) |
| 4. Timelineの横表示と縦表示 | 横表示はルーラー・固定罫線、各トラック、再生位置などの頻繁に変わる重ね描きの順に移す。位置線は現行の背景色に応じた表示を維持し、旧方式のJUCEによる列のスナップショットをReskiaの合成済み領域の情報で置き換える試作を行う。描画順、クリップ、部分リペイントを確認した後、縦表示の列へ進む。異なる拍子・グループ、Grid／None、Clock時間、ズーム・スクロール端・拡大率切替、再生中の表示と停止後の位置を照合する。白鍵・黒鍵のクリックで半透明の矩形が音高だけを追従し、横位置とtickが保持される回帰を含める。[Timelineの既存受入](../development/macos-reskia-sequence-2026-11-29.md) · [縦表示の計画](macos-vertical-segment-plan.md) |
| 5. 文字入力 | 受入済みの寸法・改行とテキスト入力の状態を使い、単行欄から文字・選択・枠・キャレット・変換中の下線をReskiaへ移す。既存の入力・文字整形とアクセシビリティの経路を利用してから、複数行のScript Source・Help検索・Tree改名へ展開する。Tab、矢印、Shift選択、コピー・貼り付け、Undo、Esc・Return、スクロールを照合し、日本語IMEは変換・確定・取消しと候補一覧の座標を通常GUIで確認する。パスワード等を使う項目があればマスク表示とアクセシビリティも照合する。[IMEの実機基準](../development/macos-reskia-controls-2026-11-29.md#macosの独立した日本語ime候補一覧) |
| 6. AppKitへの画面出力と統合受入 | 代表窓でReskiaのCPUサーフェスからAppKitへ画像を提示する経路を試作し、JUCEによる最終画像合成を置き換える。Retina、色空間・アルファ、子ビューの重なり、部分無効化、リサイズとバッキング切替を照合してから、浮動窓・メニュー・一時的な重ね描き等へ適用する。アプリ所有面の通常表示でJUCEの描画・合成への暗黙のフォールバックが0件であることを台帳と実行ログで確認する。旧描画は比較と復旧で選べるようにし、描画面失敗を強制して再描画と編集継続を確認する。クリーンに展開した配布候補で統合受入を行い、既定切替を判定する。[AppKitの既存受入](../development/macos-reskia-integrated-2026-11-29.md) |

## 比較方法と完了判定

- 同じ候補、窓の種類、文書、倍率、言語、フォーカスで描画だけを切り替える。既存Reskia試作と必要に応じてJUCEのクラシック版を対照にし、原版で既に記録した操作を補助資料に使う。外観は900／1280 pt、Retina 2倍と等倍／倍率往復を代表ケースで比較する。罫線の位置・幅、ラベルのベースラインと折返し、クリック範囲、隣接セル、色と重ね順を確認する。文字の端などの画素差は箇所・理由・操作への影響を記録する。
- 入力は描画と同じ座標・選択状態を参照する。押下中のドラッグ、Esc、フォーカス移動、ショートカット、Undo／RedoをmacOSの通常操作で確認する。編集を伴う比較は同一素材の別コピーで実施し、保存値と別プロセスでの復元を照合する。台帳ごとに候補・素材のハッシュ、スクリーンショット、ログ、未確認サイズや機器条件を開発記録に残す。
- 既存のReskia CPUラスタを流用し、領域ごとにクリップと合成順を確認する。画像アルファのクリップ、通常の `sourceOver` 以外の画像合成、背景を参照する位置線、文字やSVGの描画など、既存のフォールバックに当たる操作は個別に再現し、必要な処理をReskia側に実装する。画面全体の毎回の読み戻しや大量の細分化を避け、描画・合成のp95と更新領域を計測する。[Reskia描画の実装](../../apps/desktop/src/appearance/ReskiaRaster.cpp#L137)
- 通常構成とReskia構成のarm64 Releaseをビルドし、該当CTestと最終の全CTestを通す。再生中のスクロール・ズームで操作を妨げる描画遅延、レンダー期限超過、コールバック欠落を確認する。オフラインWAVの一致とCore Audioの実機結果を別々に記録する。[開発と検証手順](../development/building.md) · [前回の音声比較](../development/macos-reskia-integrated-2026-11-29.md#最終候補の音声再試験)
- 各段階の台帳を更新し、残件は再現手順と実行条件を記録する。完了時は、アプリ内の対象面に未分類の描画経路がなく、状態別の比較と通常動作時のReskia出力が確認できていることを点検する。比較・障害時のJUCE経路とOS／プラグイン所有面は実行ログで識別する。統合受入が揃った候補の既定切替可否を、変更前に記録する。

### 台帳の更新に使う検索

以下は入口の確認用。描画ヘルパーやテーマ未指定の標準部品も出力から追跡する。呼び出し件数とは別に、台帳で受入した画面と状態を数える。

```sh
rg -n 'paint[A-Za-z]*\(|draw[A-Za-z]*\(' apps/desktop/src --glob '*.{cpp,h,inc,mm}'
rg -n 'LookAndFeel|setLookAndFeel|juce::(Label|TextEditor|TreeView|ListBox|TableListBox|ToggleButton|Slider|ProgressBar|AlertWindow|DialogWindow|FileChooser)' apps/desktop/src
rg -n 'paintClassicControl\(|paintSequenceRegion\(|paintEditorRegion\(|paintWithOptionalReskia\(|renderReskiaRaster\(' apps/desktop/src
```

## 進捗

2026-11-29。前回の署名済み展開候補をハッシュで照合し、画面・部品・状態別の台帳とソース索引を用意した。段階1の先頭として、Segment Propertiesのページとグループの枠、開始時刻欄のベベル、上下スピン、チェックボックスに比較切替を接続した。通常構成とReskia構成のarm64 Releaseを構築し、CTestは各159件成功。実機の入力・保存・別起動と失敗時の描画比較を進める。[残存描画の台帳](../development/macos-reskia-remaining-rendering-inventory-2026-11-29.md)

「セグメント」タブの最初の受入を完了した。両方式と強制フォールバックで保存SGPが一致し、別起動後に開始位置と拍子延長を復元した。枠・入力ベベル・押下中のスピンの画素が一致し、文字とチェック印の画素差を記録した。次は同じ段階の表見出しとラジオボタン。[Segment Propertiesの受入](../development/macos-reskia-segment-properties-2026-11-29.md)

設定のショートカット表で共通見出しの通常・ホバー・押下、MIDI・再生設定で共通ラジオの押下・選択・キー操作・取消しを両方式で照合した。次は開閉／ズーム、進捗と専用ダイアログ。[表見出しとラジオの受入](../development/macos-reskia-shared-headers-radio-2026-11-29.md)

CCの開閉と水平ズームを実機で照合した。押下中の開閉アイコンとCCの展開・折りたたみ後の描画領域が一致し、時間倍率と編集位置も保持した。書き出し・プレビューの進捗表示を次に比較する。[開閉とズームの受入](../development/macos-reskia-disclosure-zoom-2026-11-29.md)

範囲書き出しとStylePlayerの進捗をクラシック外観に揃えた。長い書き出しの取消し、成功した短いWAVの全バイト一致、StylePlayerの実機試聴と進捗の復帰を確認した。未確定アニメーションの追試と、各画面固有のタブ・ダイアログの照合を進める。[進捗表示の受入](../development/macos-reskia-progress-bars-2026-11-29.md)

Wave・DLSの専用部品、Segment LengthとBoundaryを両方式の実機で比較した。Undo／Redo、保存値と別起動を照合し、Wave・DLSでは範囲WAVと実機Core Audioを再試験した。[専用Propertiesの試験](../development/macos-reskia-specialised-properties-2026-11-29.md) · [継続用プロンプト](macos-reskia-remaining-rendering-prompt.md)

新規ファイル・トラック追加・PChannel一覧と共通の枠・フォーカス、拍子ダイアログの枠を移した。トラックの複数選択、PChannel追加と拍子変更の確定・取消し・Undo／Redo、保存と別起動を比較した。次は音符の配色パレット、一括編集、参照・時刻指定と警告に残る専用描画。[一覧と拍子の試験](../development/macos-reskia-dialog-choices-2026-11-29.md)

音符の配色ダイアログをReskiaに接続し、色相と色面からのカスタム色選択、Undo／Redo、保存と別起動、描画面の生成失敗時の表示と編集を照合した。RGBスライダーの外観調整と、一括編集、参照・時刻指定、警告の固有描画が段階1に残る。[配色ダイアログの試験](../development/macos-reskia-note-colour-2026-11-29.md)

RGBスライダーをクラシック外観に揃え、Tab入力と別起動を比較した。一括編集の通常・無効・ポップアップ、保存確認の取消しと確定、時刻とFileOutput・空DLSの警告を実機で照合した。保存済みの一括編集データで範囲WAVとCore Audioの発音・停止を確認した。[一括編集と警告の試験](../development/macos-reskia-batch-warnings-2026-11-29.md)

DLS楽器選択の一覧と読取欄、Add Parameterの枠、時刻イベントの無効時のベベルを移した。DLS参照、Parameter Control、Script時刻の両方式の保存と別起動を照合した。段階1の追加状態の追試を台帳に残し、Project Treeの行・枝線・開閉から段階2の比較に進む。[参照選択と時刻欄の試験](../development/macos-reskia-reference-dialogs-2026-11-29.md)

段階2でProject Treeの背景・外枠、行・枝線・開閉を移した。矢印とEnterによる2文書の前面化、改名の確定・取消し、保存と別起動を照合した。浮動・再ドックとドラッグ中の描画を続ける。[Project Treeの試験](../development/macos-reskia-project-tree-2026-11-29.md)

Treeの浮動と右ドック、分割線の押下中と取消し、2文書の前面と再生対象への復帰を比較した。AppKitの子文書に隠れていたドック・幅調整のガイドは、ReskiaのCPUサーフェスを手前のAppKitビューで提示した。Waveの許可・禁止の表示と、配置のUndo／Redo、保存、別起動を照合した。TreeView内部の挿入ガイドとドラッグ像の最終表示の残りを台帳に置き、ツールバー・メインの罫線とステータス行、最小化した子文書の比較へ進む。[TreeのドックとWave配置の試験](../development/macos-reskia-tree-drag-2026-11-29.md)

ツールバーのグリップ周辺・区切り・ツールチップ、メインの背景とステータス、最小化欄を移した。StandardとTransportの浮動・上下への再ドック・別起動、2文書の前面・再生対象、復元と閉鎖を照合した。キャプション・ラベルの画素差と、Core Audio／範囲WAVを記録した。補助窓とHelpの詳細な台帳を分け、設定の分類行・ショートカット表と各ページのラベルへ進む。[ツールバー・ステータス・最小化欄の試験](../development/macos-reskia-workspace-bars-2026-11-29.md)

アプリ設定の分類行・ショートカット表・ページ枠とラベルを移した。日英で選択・スクロール・無効表示、MIDI・再生設定の取消しと復帰を確認した。日本語の別起動で設定値も照合した。次はOutput StatusとSynth Statusの固有描画を、再生中・停止・Mute／Solo・Resetの状態で比較する。[アプリ設定の試験](../development/macos-reskia-application-settings-2026-11-29.md)

Output Statusのメーターと改名キャプション、Synth Statusの数値欄と区切りを移した。単音・重奏、Mute／Solo、Reset、改名の取消しと別起動、浮動と再ドックを比較し、Core Audio出力の収録とオフラインWAVを個別に照合した。次はSecondaryのスロット数・番号・区切りと、予約・個別停止の比較を進める。[Output StatusとSynth Statusの試験](../development/macos-reskia-output-synth-status-2026-11-29.md)

Secondaryの枠数・番号・区切りを移した。枠数の増加と別起動、試聴設定の取消し、予約取消しと再予約、個別停止、浮動と再ドック、Core AudioとCue AのオフラインWAVを照合した。Bookmarkは既存の呼出しを比較した。次に作成・更新・削除と欠落時の表示、その後にTransport Options、DLS ConditionsとHelpの残存描画を進める。[Secondaryツールバーの試験](../development/macos-reskia-secondary-toolbar-2026-11-29.md)

Bookmarkの作成・全削除ダイアログと更新メニューをReskiaに接続した。作成、更新、削除、取消し、Undo／Redo、参照切れからの再割当と別起動を両方式で確認し、操作ごとのProjectが全バイト一致した。候補一覧の一部がAppKitの文書ビューに隠れる状態を段階6へ記録した。[Bookmarkの試験](../development/macos-reskia-bookmarks-2026-11-29.md)

Transport Optionsの5窓にReskiaの背景・ラベルを接続し、通常操作で数値入力・取消し、Echoから親への復帰、メトロノーム設定の別起動を比較した。DLS Conditionsは追加／編集ダイアログ、Helpは目次・一覧・記事とナビゲーションの実装に進んだ。[Transport Optionsの試験](../development/macos-reskia-transport-options-2026-11-29.md)

DLS試聴先の追加・編集で、再生レートの入力、取消し、別起動の復元を比較した。Helpは日英でF1、目次・索引・検索、折返し・表・リンク、履歴と印刷パネルを照合した。次にStylePlayer固有のダイアログ、プラグイン割当の行・ラベル・空状態と編集窓への復帰を試験する。[DLS試聴先の試験](../development/macos-reskia-dls-conditions-2026-11-29.md) · [Helpの試験](../development/macos-reskia-help-rendering-2026-11-29.md)

StylePlayerの本文・ラベル・エラーと、プラグイン割当の背景・行・ラベルを移した。固定Seedで試聴と停止、AU独立窓の開閉・割当窓への復帰とVST3の欠落表示を照合した。残る入力・ポップアップと汎用プラグインエディターを台帳に記録した。[StylePlayerとプラグインの試験](../development/macos-reskia-styleplayer-plugins-2026-11-29.md)

先に観測したSecondary候補一覧の重なりを修正した。AppKit文書ビューと重なる場合に独立ポップアップを使い、両描画で全幅、Escでの取消し、右端での選択を確認した。この候補の最終出力はJUCEウィンドウ経路で、段階6の検証を続ける。[候補一覧の試験](../development/macos-appkit-combo-popup-2026-11-29.md)

段階3でContainerの一覧とToolGraphの割当表を移した。参照の追加と取消し、割当と列のドラッグ、Undo／Redoを両方式で照合し、保存したContainerとToolGraphは全バイト一致した。別起動で参照と列順、割当を復元した。追加状態を台帳に残し、Scriptのルーチン・変数とMessage Windowへ進む。[ContainerとToolGraphの試験](../development/macos-reskia-container-toolgraph-2026-11-29.md)

Scriptのルーチン行・変数表とMessage Windowの診断行を移した。変数とSourceの確定・取消し、構文エラーの復帰、Undo／Redo、保存と別起動、Core Audioと範囲WAVを照合した。保存したScriptと診断エラーより前の範囲WAVは両方式で全バイト一致した。次にAudioPathのルーティング表・効果セルとPaletteに進む。[Scriptの試験](../development/macos-reskia-script-designer-2026-11-29.md)

AudioPathの表、効果セル、Palette、Bus・効果挿入を移した。取消し、Sendの減衰変更と効果順のドラッグ、Undo／Redo、埋め込み保存と別起動を両描画で照合した。AudioPath、Segment、範囲WAVは全バイト一致し、再演奏のCore Audio callbackも一致した。次にStyle DesignerとMotif周辺の追加描画を比較する。[AudioPathの試験](../development/macos-reskia-audiopath-2026-11-29.md)

Style Designerの一覧、見出し、Chord RhythmとMotifの開始線をReskiaに接続した。設定の取消し、既定BandのUndo／Redo、Tempoと保存値の別起動、MotifのCore Audio試聴を両方式で照合した。保存したStyleは全バイト一致した。[Style Designerの試験](../development/macos-reskia-style-designer-2026-11-29.md)

和声鍵盤とChord Inversionの候補鍵盤、ChordMapのSignpost表の背景を移した。節点のScaleにD♯を追加してUndo／Redoと保存・別起動を照合し、別のSegmentでChord Inversionの候補切替と試聴を確認した。続いてBand・DLS・WaveとChordMapの文書背景・枠の追加分を比較する。[和声鍵盤の試験](../development/macos-reskia-harmony-keyboard-2026-11-29.md)

Band・DLS・Wave・ChordMapの文書背景と、Band表枠、DLS Instrumentパネル、Wave Variationsの読取枠を比較した。鍵域・Sustain・ループ・VariationのUndo／Redoと別起動を照合した。DLSとWave文書の実機音声、S3とLayer Studyの範囲WAVも確認した。段階3の追加状態を台帳で引き継ぎ、段階4のルーラーへ進んだ。[背景と枠の試験](../development/macos-reskia-editor-surfaces-2026-11-29.md)

横TimelineのMusic／Clockルーラーと固定罫線、範囲色を移した。4/4→6/8をまたぐ範囲と拡大・縮小、再生と停止を比較した。Sequenceの白鍵・黒鍵では半透明の矩形が表示されたまま音高を追い、横位置と7,520 tickを保持した。次は横表示のトラック間の罫線と個別行へ進む。AppKit文書に重なるウィンドウ内Viewメニューの表示差は段階6に記録した。[横ルーラーと鍵盤の試験](../development/macos-reskia-timeline-ruler-2026-11-29.md)

横表示のトラック間の固定罫線も移した。ルーラー下端で罫線が1 pt欠けたため描画範囲を修正し、4状態で再試験した。再生中の拡大・縮小でCanvas描画p95はJUCE 1.24 ms、Reskia 3.13 ms、外部コールバックとルーティングの欠落は0。次にTempo・TimeSigの各行を `Meter Boundary.sgp` と `Meter Groups.sgp` で比較する。[罫線とクリップの再試験](../development/macos-reskia-timeline-ruler-2026-11-29.md#トラック間の固定罫線とクリップ)

Tempo・TimeSigの行とイベントを移した。同じ拍のTempoの切替、確定・取消し、先頭の拍子変更とUndo／Redo、保存・別起動の再配置、グループ別の拍子を照合した。111.75 BPMを別起動のCore Audio再生で確認した。[TempoとTimeSigの試験](../development/macos-reskia-timeline-timing-2026-11-29.md)

Band・ChordMap・Chord・Signpost・Commandと時刻イベント行の共通見出し、ルーラーとトラック選択のボタンを移した。S4のChordMap選択取消し、Cadence、Chord名、Groove、Band名を通常操作で比較し、保存SGPは全バイト一致した。続きをMarker・Lyric・Mute、Parameterと参照の行で比較する。[和声・Band・Commandの試験](../development/macos-reskia-timeline-harmony-tracks-2026-11-29.md)

Marker・Lyric・Mute、Parameter／Echo、Segment Trigger・Script・Styleの参照イベントを移した。上下段・選択、開閉とMuteのUndo、値と参照を比較し、範囲WAVはTempo・S4を含む5組が一致した。再生中のズームでCanvas描画のp95はJUCE 1.33 ms、Reskia 10.59 ms。最終提示までを含む統合時の再計測を残す。次は位置線の背景を含め、横表示の重なりと縦表示を進める。[時刻イベントと曲線の試験](../development/macos-reskia-timeline-event-tracks-2026-11-29.md)

横Timelineの位置線が参照する背景を1 pt幅のReskia描画面から取得した。ルーラー、選択セル、展開したPatternとトラック下の色を比較し、描画面を強制失敗させたときの音符編集と保存、別起動後にReskiaに復帰して追加編集できることを確認した。次は縦Timelineの背景・ルーラー・鍵盤と各列へ進む。横表示の追加状態、位置線を含む更新負荷と最終合成は台帳で追う。[位置線と復旧の試験](../development/macos-reskia-timeline-position-2026-11-29.md)

縦Timelineの背景・ルーラー・鍵盤と各列、プレビューと位置線をReskiaへ移した。英語1280 ptでノート・CC・Wave・Trigger・楽器の編集と横表示でのUndo／Redo、縦表示の別起動、鍵盤追従からのPage TurnとCore Audioを比較した。保存SGPと範囲WAVは両方式で全バイト一致した。日本語900 ptでは和声・参照・Marker／Lyric／Mute・Parameter／Echoの列、英語900 ptではスクロール端と倍率往復を比較した。ループ境界の追加状態と、描画および提示の時間は展開候補の統合ケースに引き継ぐ。次は段階5の単行Propertiesから文字・選択・キャレットを移す。[縦表示の試験](../development/macos-reskia-timeline-vertical-2026-11-29.md)

Propertiesの共通行と時刻欄の本文・選択・キャレットをReskiaへ接続した。名前欄とStartのBar／Beatで、Tab順、確定・取消し、Undo／Redo、保存と別起動、IMEの変換下線と候補位置を比較した。強制失敗中に編集・保存し、次の起動でReskiaに復帰して保存値を読み出した。単行欄の追加状態を台帳で追い、次は複数行Script Sourceの描画と改行・スクロール・履歴に進む。[Propertiesの文字入力](../development/macos-reskia-properties-text-2026-11-29.md)

Script Sourceの複数行入力をReskiaへ接続した。英語1280 ptで、通常のキー操作での改行と縦スクロール、複数行選択、構文診断からの修正、Undo／Redoと別起動を比較した。編集済みScriptと範囲WAVは両方式で全バイト一致し、Core Audioの診断も照合した。次はHelpの索引・検索欄とTree改名欄へ進む。[Script Sourceの試験](../development/macos-reskia-script-text-2026-11-29.md)

Helpの索引・検索欄とTree改名欄をReskiaへ接続した。日英の検索、空欄の案内、選択とフォーカス復帰、Tree改名の取消し・確定・保存と別起動を比較した。共通ダイアログと文書固有欄の残る状態は最終提示と合わせて照合する。段階6の最初は、浮動PropertiesのAppKitバッキングへReskiaで描画する比較経路を試す。[HelpとTreeの入力](../development/macos-reskia-help-tree-text-2026-11-29.md)

浮動Propertiesのバッキングへ直接描画する試作を接続した。Retina 2倍で部分リペイント、移動とリサイズ、IME、入力と別起動を比較した。描画面の強制失敗時にJUCEへ切り替えて編集・保存し、Reskiaへ復帰した後も追加編集と保存を確認した。等倍と倍率をまたぐ移動は未確認。次はメイン窓と子文書に適用し、重ね順と再生・ズーム中の描画と最終提示の時間を照合する。[AppKitバッキングの試験](../development/macos-reskia-appkit-frame-2026-11-29.md)

メイン窓と子文書をReskiaのAppKitバッキングへ接続した。2文書の前面、窓の移動・リサイズ・復元、全画面、編集と保存・別起動を旧経路と比較し、強制失敗時の保存と復旧を照合した。Event Track Studyの再生・ズーム中のCanvas描画p95は10.534→7.631 msで、Core Audioの欠落は0件だった。等倍と最終提示時間は継続し、残る別窓とメニュー・一時ビューの提示へ進む。[メイン窓と子文書の試験](../development/macos-reskia-appkit-workspace-2026-11-29.md)

ウィンドウ内の表示メニューがAppKitの子文書に隠れる問題を修正した。展開したarm64の同一候補でメニューの全幅、Esc、拡大と文書の保持を確認し、メイン窓・子文書の編集と別起動も再試験した。独立ポップアップの最終提示と他の一時窓・補助窓を引き継ぐ。[展開候補での再試験](../development/macos-reskia-appkit-workspace-2026-11-29.md#表示メニューの重なりと展開候補)

補助窓・メニューにReskiaからAppKitへ提示する経路を接続した。展開した同一候補で表示メニューとシーケンス描画サブメニュー、Secondaryの独立コンボ、5種の再生設定、日英Helpと印刷取消し、Standard・Transportの浮動化と再ドック、Script Message Windowと変数ダイアログを確認した。引き続き標準生成アラートを分類し、共通アラートとエディターの各ダイアログの追加状態、一時ビュー、Helpの連続スクロールと計時、等倍と倍率往復を追う。統合受入と既定切替は保留する。[補助窓とメニューの試験](../development/macos-reskia-appkit-auxiliary-2026-11-29.md)

標準生成・親付き・直接生成のアラートをAppKitバッキングに接続し、展開候補でAbout、StylePlayerのモーダル、DLS警告、保存確認、WaveとRoutineのProperties、プラグインの割当一覧を照合した。900 ptのウィンドウで実機の等倍と2倍を往復させ、メイン窓と表示メニューの寸法と操作を確認した。次は既定アラートのクラシック外観と、ホスト所有の汎用プラグイン窓、Treeと各エディターのドラッグ像を追う。Helpの連続スクロールと比較計時、倍率の異なる画面間の移動、全対象の統合検証を継続し、既定切替は保留する。[標準アラートと倍率の試験](../development/macos-reskia-appkit-alerts-2026-11-29.md)

標準メッセージ窓をクラシック外観に揃え、既存の確認でEscが破棄へ進む経路を取消しへ修正した。展開候補でAboutの状態とクリック領域、StylePlayerへの復帰、未保存の編集を保持する取消しを照合した。合成VST3の汎用窓をReskiaからAppKitへ提示し、Bypassと一覧復帰を確認した。次はProject TreeからWaveを配置する通常操作でドラッグ像の生成と最終提示を追い、AudioPathの効果セルとHelpの連続スクロールへ進む。統合検証と既定切替は保留する。[クラシックメッセージと汎用プラグイン窓](../development/macos-reskia-classic-messages-2026-11-29.md)

Project TreeとAudioPathで、掴んでいる間のドラッグ像の生成とAppKitへの提示をReskiaに接続した。Waveの禁止・Esc・有効配置、フォルダーの移動と複製、Paletteの取消しとSendの並べ替えからUndo／Redo・保存・別起動・実機Core Audio・WAVまで照合した。強制失敗からの復帰時もTree行のReskia描画と保存値を確認した。次は終了時の120 msのJUCEプロキシとTreeの標準マーカーの経路を追い、Helpの連続スクロールと比較計時、展開候補全体の統合受入を進める。既定切替は保留する。[ドラッグ像の試験](../development/macos-reskia-drag-images-2026-11-29.md)

Project TreeとAudioPathの解放・Esc後のドラッグ像をReskiaのAppKitバッキングに接続し、従来と同じ120 msのフェードと戻りの実機比較を行った。DLSのWavesへのドラッグでTreeの標準挿入線とグループ枠、取消し、保存と別起動も確認した。強制失敗の設定を解除した後にWaveを追加・保存し、別起動で確認した。次はHelpの日英の連続スクロールと旧経路との比較計時を進める。浮動Treeの有効なドロップ、実機の異なる画面間での倍率切替、展開候補の統合受入は台帳に引き継ぐ。既定切替は保留する。[ドラッグ終了時と標準マーカーの試験](../development/macos-reskia-drag-dismissal-2026-11-29.md) · [継続用プロンプト](macos-reskia-remaining-rendering-prompt.md)

Helpの日英の連続スクロールを展開候補で計測し、本文と表の文字画像を再利用して、下20回・上14回の入力ごとの画面更新を確認した。同じHelp窓の2倍→等倍→2倍では、バッキングの変更通知で再描画し、本文位置と往復前後の画素を保持した。浮動Treeから有効なWaveレーンへの配置、取消し、Undo／Redo、保存と別起動も同じ候補で照合した。[Helpの計時と倍率切替](../development/macos-reskia-help-scroll-2026-11-29.md) · [浮動Treeの試験](../development/macos-reskia-drag-dismissal-2026-11-29.md#浮動treeからの配置)

展開候補でメトロノームの独立ChoiceListを開き、128音からスクロール、Esc、クリックによる確定、フォーカス復帰、設定の別起動を確認した。診断用PNGではAppKit子文書2枚の重なりと指定パスへの出力を確認し、台帳に実装と結果を記録した。次は `Param Proof.pro` のAdd Parameterで埋め込み一覧を開き、スクロール、候補の確定・取消し、下の文書との前後関係と復帰を照合する。異なる倍率の物理ディスプレイ間の移動と全対象面の統合受入を継続し、既定切替は保留する。[独立ChoiceListの試験](../development/macos-reskia-appkit-auxiliary-2026-11-29.md#メトロノームの長い選択一覧) · [診断用PNGの試験](../development/macos-reskia-appkit-workspace-2026-11-29.md#診断用pngの回帰)

Add ParameterのVelocity・Echoと、浮動Propertiesの32件のTrack Group一覧について、埋め込み表示、確定・取消し、フォーカス復帰を照合した。Track Groupは125 ms間隔で下端までスクロールして26を選び、保存・Undo／Redo・別起動を確認した。42 ms間隔の試行では到達位置に差が出たため、統合候補で入力と更新を再計測する。AppKitバッキングの作成を一度だけ失敗させ、同じ起動のReskia復帰後に追加編集・保存、別起動、実機Core Audioと範囲WAVを確認した。macOSのOpenパネルで取消しと別Projectへの移動を照合した。次は保存パネルの取消し・確定と編集対象への復帰、Track Groupの短い間隔のスクロールを追う。異なる倍率の物理ディスプレイ間の移動と対象面全体の統合受入が残り、既定切替は保留する。[埋め込み一覧と描画の復帰](../development/macos-reskia-embedded-choice-2026-11-29.md)

macOSのSave Segment Asで取消し・確定・別起動を確認した。Track Groupの21／42／85 ms間隔を比較順を入れ替えて各2回実行し、到達位置が一致した。浮動Propertiesで倍率切替後に古い画像が残る問題を修正し、Reskiaを使う各ビューにバッキング変更通知を登録した。更新候補で浮動Properties・子文書・メイン窓・Helpの2倍→等倍→2倍と、描画面失敗からの同一プロセス復帰、独立ChoiceList、Save Asを確認した。次は `Script Audition Proof.pro` のScript Sourceで日本語IMEの変換・取消し・確定と、クリップボード操作・横スクロール時の位置を両方式で確認する。異なる倍率の実機画面間の移動と全対象面の統合受入を継続し、既定切替は保留する。[保存パネル・スクロール・バッキング倍率の試験](../development/macos-reskia-save-scroll-backing-2026-11-29.md)

Script Sourceの横スクロール、コピー・貼り付け、IMEの候補位置・取消し・確定を、同じ展開候補の両方式で照合した。変換中は文書への反映を保留し、SourceのUndo／Redoを文書履歴へ接続した。取消し後のUndoで仮名が戻らず、確定した「日本語」は右クリックからRedoでき、保存と別プロセス復元も一致した。範囲WAVと実機Core Audioを再試験した。次は `Windows Focus Baseline.pro` の `DenseStrips.sgp` をTreeで選択し、F2から日本語IME、コピー・貼り付け、取消し・確定をAppKit提示まで追う。異なる倍率の実機画面間の移動と、展開候補の全対象面の統合受入が残る。既定切替は保留する。[Script Sourceの日本語入力と横スクロール](../development/macos-reskia-script-ime-2026-11-29.md) · [継続用プロンプト](macos-reskia-remaining-rendering-prompt.md)

TreeとHelpの日本語IME、コピー・貼り付けとフォーカス復帰を同一展開候補で確認した。Treeでは改名したSGPとProjectの参照も比較し、別起動で復元した。子窓メニューのアイコンと専用カーソルの事前画像生成に残っていたJUCEのラスタ化をReskiaへ移し、メニューの表示、Treeの幅調整とWaveループのカーソルを照合した。更新候補で既存の範囲WAV9ケースを再試験し、両方式の全18本が基準と一致した。次は `Rack comparison.pro` のPChannel 1で合成VST3の汎用エディターを開き、パラメーターを変更して保存、別起動と発音を比較する。専用エディターの開閉とフォーカス復帰、異なる倍率の実機画面間の移動と、展開候補の全対象面の統合受入を引き継ぐ。既定切替は保留する。[TreeとHelpの入力、画像生成と範囲WAV](../development/macos-reskia-tree-help-input-icons-2026-11-29.md)

同じ更新候補で `Param Proof.pro` の一度きりの描画面作成失敗を再試験した。通常起動・同一プロセスでのReskia復帰後に、Velocity Gainの追加とUndo／Redo、保存、別起動を照合した。保存SGP、実機Core Audioと範囲WAVは両試行で一致した。この候補を次の統合受入にも引き継ぐ。次項目用の `Producer Routing Probe.vst3` は署名とarm64を照合済みで、先行試験の汎用エディターにはBypassがある。次の試験ではまずOnに変更して保存し、別起動の表示と出力を確認する。[更新候補の復帰試験](../development/macos-reskia-tree-help-input-icons-2026-11-29.md#描画面の一時的な失敗からの復帰) · [汎用エディターの基準](../development/macos-reskia-classic-messages-2026-11-29.md#ホストの汎用プラグイン窓)

VST3のBypass Onを保存し、別起動とWAVの無音区間を両方式で照合した。汎用エディターの水平スライダーに既存のクラシック描画を適用し、更新候補で溝とつまみの画素が一致することを確認した。合成VST3の汎用／専用画面から0.65へ変更し、フォーカス復帰、保存状態と別起動、また実機Core Audioと範囲WAVを比較した。次は `Meter Study.pro` のOutput Statusで、PChannel 5の改名欄のIME・テキスト選択・取消し・別起動と、多数チャンネルの横スクロールを追う。異なる倍率の実機画面間の移動と、展開候補の全対象面の統合受入が残り、既定切替は保留する。[汎用エディターと専用画面の試験](../development/macos-reskia-plugin-editors-2026-11-29.md)

同じ更新候補で `Meter Study.pro` を起動し、再生すると表示されるPChannel 5を右クリックして改名欄を開いた。ReskiaのAppKit提示、Escで閉じる操作と入力ファイルの一致を確認した。`scratch/reskia-plugin-editors.YgOiZu/next-output-name/` に素材のハッシュと画面を記録した。次の比較は同じ起動条件で改名欄を開き、日本語IMEで変換を始めるところから再開する。

Output Statusの日本語IME、取消し・確定、クリップボードと別起動を両方式で比較した。改名欄の文字描画をReskiaへ接続し、EscとReturnの後にPChannelのフォーカスを復元した。32チャンネルの横スクロールと右端のMuteは両方式で一致した。更新したarm64展開候補では、改名・スクロールで観測した暗黙のJUCE描画・合成が0件で、強制失敗から復帰した後も改名を続けられた。CTest各159件と範囲WAV全18本も照合した。次は同じ候補のProject Treeで `Meter Sequence.sgp` を選び、F11で開いたFile PropertiesのDesignパス欄から読み取り専用の選択・コピーとRuntimeページへの移動を比較する。初回のDesign表示と入力ハッシュは `scratch/reskia-output-channels.osiEdD/next-file-properties/` に記録した。全対象面の統合受入と異なる倍率の実機画面間の移動を引き継ぎ、既定切替は保留する。[改名・横スクロール・更新候補](../development/macos-reskia-output-channel-name-scroll-2026-11-29.md) · [継続用プロンプト](macos-reskia-remaining-rendering-prompt.md)

File PropertiesとContainer参照のパス欄を共通のReskia文字描画に接続した。更新したarm64展開候補で、長いパスの選択・コピー、読み取り専用、未生成RuntimeとDesignの往復、Container参照の3タブと文書へのフォーカス復帰を比較した。両画面の観測経路に暗黙のJUCE描画・合成は0件で、CTestは両構成各159件成功した。次は同じ展開候補の `Secondary Slots.pro` でツールバーのAdd Bookmarkを開き、初期値 `Host` の選択と文字編集を比較する。初回の窓とEscによる取消しは `scratch/reskia-output-channels.osiEdD/file-properties/next-bookmark/` に記録した。異なる倍率の実機画面間の移動と全対象面の統合受入を引き継ぎ、既定切替は保留する。[File PropertiesとContainer参照の試験](../development/macos-reskia-file-properties-2026-11-29.md)

共通ダイアログの標準入力欄をReskiaへ接続した。展開したarm64候補でAdd Bookmarkの文字・選択・キャレット、確定・取消し・Undo／Redo・別起動、DLS試聴先のTab・設定保存と取消し、範囲WAVの数値欄から保存パネルへの引き渡しを比較した。観測した暗黙のJUCE描画・合成は0件で、CTest各159件、範囲WAV、実機Core Audioを照合した。引き続き、標準入力欄を使う個別画面とStylePlayerなどの専用フォームを追う。[共通入力欄の試験](../development/macos-reskia-alert-text-2026-11-29.md)

StylePlayerの4欄をReskia文字描画へ接続し、別のarm64展開候補で値と選択、長さのエラー、固定Seedでの試聴・停止と実機Core Audio、取消しを比較した。同じ候補の強制失敗から復帰後にBookmarkを確定・Undo／Redo・保存し、別起動で呼び出した。次は `Count Study.pro` のTempo Modifierを右クリックして開くAlternate Tempoで、文字・選択・キャレットと確定後の再生を比較する。最新版で100→115→取消し後100の初回操作と入力ハッシュは `scratch/reskia-alert-input.T2EiWt/style-candidate-tempo-direct/edit/` に記録した。全対象面の統合受入と異なる倍率の物理ディスプレイ間の移動を引き継ぎ、既定切替は保留する。[StylePlayerと復帰の試験](../development/macos-reskia-alert-text-2026-11-29.md#styleplayerの専用入力欄)

ベベル付き共通入力欄の本文・選択・キャレットをReskiaへ接続した。Alternate Tempoの選択・スピン・取消し・別起動、Tempo Trackのある比較素材で120→138 BPMのCore Audio再生、Metronome、MIDI/PerformanceとEcho、Transition、新規ファイル名の有効・無効を両方式で比較した。Tempo Trackのない従来素材では115%確定後も120 BPMで、移行前候補でも再現した。更新したarm64展開候補の通常試行で観測した暗黙のJUCE描画・合成は0件。両構成でCTest各159件が成功し、強制失敗からの復帰後にOutput Statusの改名を確認した。次は `Showcase.cop` を開いて文書名と参照Aliasの入力欄を追う。取消しと入力ハッシュの初回記録は `scratch/reskia-inset-input.dVQTPl/next-container-candidate-direct/edit/` にある。全対象面の統合受入と異なる倍率の物理ディスプレイ間の移動を引き継ぎ、既定切替は保留する。[共通入力欄と再生の試験](../development/macos-reskia-inset-input-2026-11-29.md)

Containerの文書名と参照Alias、ToolGraph名、Script Contentの読み取り専用欄をReskiaへ接続した。arm64展開候補で選択・取消し・確定・Undo／Redo・保存・別起動、参照を維持したPlay AliasのCore Audio出力を比較した。通常試行の対象欄で観測した暗黙のJUCE描画・合成は0件で、両構成のCTestは各159件成功。強制失敗からの復帰後にToolGraphの改名・保存・別起動を照合した。次は `BandProject.pro` のTreeで `Band Host` を展開し、`Wave Track 5` を開いてVariation Lockの文字・選択・キャレットと設定の保存を追う。初回の0→17→取消しで0と入力ハッシュは `scratch/reskia-container-input.SFj9pn/next-wave-candidate-direct/edit/` に記録した。全対象面の統合受入と異なる倍率の物理ディスプレイ間の移動を引き継ぎ、既定切替は保留する。[文書名・Alias・描画面の復帰](../development/macos-reskia-container-input-2026-11-29.md)

Wave TrackのPart欄・Variation LockとWave文書のSample／Loop・PCM Editの入力欄をReskiaへ接続した。Wave Trackのタブの影に必要なアルファクリップもReskiaで処理し、その画面の通常試行で観測したJUCE再描画・暗黙の合成は各0件だった。両方式で設定の確定・取消し・Undo／Redo・保存・別起動とAutoの実機Core Audioおよび範囲WAVを照合した。同じ展開候補で両構成のCTest各159件、先行範囲WAV全18本と、強制失敗から復帰した後のOutput Statusの操作も照合した。次は `Style Designer Study.pro` の `Heartland Study` でStyle Settingsを開き、StyleFormの文字・選択・キャレットをReskiaに接続する。既存候補のTempo 112.000→116.125→Escの基準は `scratch/reskia-wave-input.hqOQ2l/style-next/style-reskia-baseline/edit/`。全対象面の統合受入と異なる倍率の物理ディスプレイ間の移動を引き継ぎ、既定切替は保留する。[Waveの受入と次の操作](../development/macos-reskia-wave-input-2026-11-29.md) · [継続用プロンプト](macos-reskia-remaining-rendering-prompt.md)

Style Settings、Pattern／Motifの共有フォーム、StyleツールバーのTempoをReskia文字描画に接続した。arm64展開候補で確定と取消し、Undo／Redo、保存・別起動を照合し、通常試行の対象画面で観測した暗黙のJUCE描画・合成は0件だった。強制失敗から復帰した後も編集と保存・別起動を確認した。両構成でCTest各159件、実機Motif試聴、範囲WAV 9ケース全18本を照合した。次は `Chord Edit.pro` のTreeから `C to G.cdp` を開いてF11を押し、Chordmap Nameの文字描画を切り替える。仮入力・選択・Escの基準は `scratch/reskia-style-input.q3zghI/chordmap-next/`。異なる倍率の物理画面間の移動は現時点で接続画面が1台のため未確認。全対象面の統合受入とあわせて引き継ぎ、既定切替は保留する。[Styleの受入と次の操作](../development/macos-reskia-style-input-2026-11-29.md)

Chordmap Propertiesの名前欄をReskiaへ接続し、arm64展開候補でEsc、ReturnとTabでの確定、Undo／Redo、保存・別起動を照合した。通常試行の対象画面で観測した暗黙のJUCE描画・合成は0件。強制失敗から復帰した後の編集・保存・別起動も一致し、両構成でCTest各159件と範囲WAV全18本を照合した。次は `Event Track Study.pro` の `Segment1` で第2小節第2拍のLyricを選び、F11からLyric Textの描画を切り替える。仮入力・選択・Escの比較基準は `scratch/reskia-chordmap-input.KotJeH/lyric-next/`。Wave Trackの標準タブではJUCEが生成する影のマスクをReskiaが合成しており、その生成処理を残件として台帳に追加した。全対象面の統合受入と異なる倍率の物理画面間の移動を引き継ぎ、既定切替は保留する。[Chordmapの受入と次の操作](../development/macos-reskia-chordmap-input-2026-11-29.md)

Lyric Propertiesの本文・選択・キャレット・空欄表示をReskiaへ接続した。同じ拍の2件をCycleし、2件目だけの変更、空欄、取消し、Undo／Redo、保存・別起動と3841 tickでの通知を比較した。通常試行の対象画面で観測した暗黙のJUCE描画・合成は0件で、強制失敗から復帰後も編集・保存・別起動と再生結果が一致した。両構成でCTest各159件と、実機Core Audio、Lyric変更前後の範囲WAV4本、先行範囲WAV全18本を照合した。次は `BandProject.pro` の `Band Host` を展開してWave Track 5を開き、標準タブの影の生成をReskiaへ移す。4タブを通常操作で切り替えた比較素材は `scratch/reskia-lyric-input.e7vdG9/shadow-{legacy,direct}/edit/`。全対象面の統合受入と異なる倍率の物理画面間の移動を引き継ぎ、既定切替は保留する。[Lyricの受入と次の操作](../development/macos-reskia-lyric-input-2026-11-29.md)

Wave Trackの標準タブの影の生成をReskiaへ移し、4タブの選択・押下・解放と浮動Wave Propertiesを比較した。arm64展開候補で観測した通常時の暗黙のJUCE描画・合成は0件。2倍→等倍→2倍で要素の論理寸法を保った。強制失敗から復帰した後にWave Trackの影とChordmapの編集・保存・別起動を確認し、両構成でCTest各159件と範囲WAV全18本を照合した。次は `Vertical Integration.pro` を縦表示にし、ループ境界と再生中のスクロール・ズームで両描画方式の描画および提示を計測する。更新候補でのループ1周・停止の基準は `scratch/reskia-path-shadows.nbQHGM/vertical-next-verified/`。全対象面の統合受入と異なる倍率の物理画面間の移動を引き継ぎ、既定切替は保留する。[タブの影の受入と次の操作](../development/macos-reskia-tab-shadows-2026-11-29.md)

縦Timelineで、再生中に表示範囲が動かないときの全域再描画を削減した。展開候補でMusic TimeとClock Timeのループ境界、折り返し、Page Turnの位置線と停止を比較した。スクロール24回とズーム14回の各入力に対しReskiaの描画回数は各1回になり、画面更新までのp95は83.66／125.40 msから48.29／77.91 msに短縮した。同じ候補のJUCEとの時間差は評価に引き継ぐ。Core Audioの欠落は0件、両構成のCTest各159件と範囲WAV全18本を照合し、強制失敗から復帰した後の編集・保存・別起動を確認した。次は同じ候補で `Event Track Study.pro` の横Timelineを開き、Play From Startの後にZoom In／Outとスクロールを繰り返し、位置線と画面更新を両方式で計測する。最初の再生・拡大・停止と入力ハッシュは `scratch/reskia-vertical-backing.eNApCr/horizontal-next-optimized-direct/`。全対象面の統合受入と異なる倍率の物理画面間の移動を引き継ぎ、既定切替は保留する。[縦Timelineの統合記録](../development/macos-reskia-vertical-backing-2026-11-29.md) · [継続用プロンプト](macos-reskia-remaining-rendering-prompt.md)

横Timelineの位置線を部分更新にし、arm64展開候補の両方式でスクロール16回・ズーム12回の全入力が表示に反映された。Reskiaの再生中の全幅描画は各225回から42回に減った。更新後のズームの画面更新p95には旧描画との約8〜43 msの差が残る。Pattern子ビューと鍵盤クリック、縦TimelineのClock TimeループとPage Turnを再試験し、Core Audioの欠落は各0件だった。CTestは各159件成功し、範囲WAV全18本と強制失敗からの復帰・編集・保存・別起動を照合した。全対象面の統合受入と異なる倍率の物理画面間の移動を引き継ぎ、既定切替は保留する。[横Timelineの統合記録](../development/macos-reskia-horizontal-backing-2026-11-29.md)

同じ展開候補でMIDI収録開始時刻の矢印キー・取消し・確定・別起動、保存先の警告と再試行を照合した。リードイン付きのSMFと再試行後のSMFはそれぞれ両方式で全バイト一致し、ReskiaからAppKitへの通常出力を確認した。次は日本語900 ptの `BandProject.pro` でCommand＋Option＋Eから0〜1,536,000 tickの範囲書き出しを開始し、開始直後とCancel Export直後の未確定進捗を両方式で比較する。ダイアログを開いて範囲とEscを確認した証拠は `scratch/reskia-horizontal-backing.PwsVwD/progress-next-line-direct/`。[MIDI収録の統合試験](../development/macos-reskia-horizontal-backing-2026-11-29.md#midi収録開始時刻のダイアログ) · [進捗表示の先行受入](../development/macos-reskia-progress-bars-2026-11-29.md)

範囲WAVの準備中・取消し中の未確定進捗を両方式で照合した。ブロックの幅と間隔が一致し、取消し後の出力・一時ファイルの不在と再書き出しのWAV一致を確認した。Timelineではクリップと交差する音符だけを描くよう変更し、位置矩形・鍵盤クリック・Pattern子ビューと再生を更新した展開候補で再試験した。両構成でCTest各159件、先行範囲WAV全18本、描画面の強制失敗から復帰後の編集・保存・別起動を照合した。次はUIF-06-37の `SSBird.sgp` でPChannel 13のVar Switch PointをCommand＋Aで全選択し、F11のEnter側Chord ChangeとVariation 2を混在から共通チェックに変更して、保存・Undo／Redo・別起動を比較する。混在の初回比較と入力ハッシュは `scratch/reskia-progress-backing.L3isST/marker-mixed-clipped-{legacy,direct}/`。全対象面の統合受入、異なる倍率の物理画面間の移動、ズームの応答差の評価を引き継ぎ、既定切替は保留する。[進捗とTimelineの統合記録](../development/macos-reskia-export-progress-backing-2026-11-29.md)

Var Switch Pointの混在チェックを両方式で変更し、保存値、Undo／Redoと別起動を照合した。PatternのPart追加ではPChannelの文字・選択・キャレットと、候補行の文字・選択色をReskiaに接続した。更新したarm64展開候補の英語1280 ptでリンクの取消しと確定、Undo／Redo・保存・別起動を照合し、900 ptで複数参照の未選択と選択後の取消しを確認した。この試行で観測した暗黙のJUCE描画・合成は0件だった。両構成でCTest各159件、実機Core Audio、当該範囲WAV、先行範囲WAV全18本と、強制失敗から復帰した後の編集・保存・別起動を照合した。同じ候補の `Identity Proof.pro` でEdit GUIDの生成前後、読み取り専用欄の選択、取消し、確定・Undo／Redo・保存と別起動、Project内の参照更新を照合した。次は `S3 Study.pro` のTreeで `Conditional Collection` → `Waves` → `330 Hz` を展開し、Wave行のコンテキストメニューにあるPropertiesから、InfoのEdit GUIDと取消し・保存を照合する。Wave一覧と入力ハッシュは `scratch/reskia-marker-persist.NTFiLw/part/dls/part-candidate-direct/baseline/` に採取した。F11で表示されたのはCollection Propertiesだったため、Wave専用のメニューを使って続ける。全対象面の統合受入、異なる倍率の物理ディスプレイ間の移動とズームの応答差の評価を引き継ぎ、既定切替を保留する。[Var Switch PointとPatternの受入](../development/macos-reskia-pattern-part-input-2026-11-29.md)

DLS WaveのTreeコンテキストメニューからInfoのEdit GUIDを開き、取消し・確定・Undo／Redo・保存・別起動を両方式で照合した。DLPの差分は対象WaveのGUIDに限られ、実機Core Audioと範囲WAVも一致した。同じarm64展開候補で横Pattern、縦Clock Time、Output Status、Container、ToolGraph、日本語Helpと先行試験を合わせた16実行の描画ログを集計し、描画名91件を識別した。観測した暗黙のJUCE描画・合成は0件だった。横Timelineで各方式を2回測り直し、全入力の反映とCore Audioの欠落0件を確認した。ズームの画面更新p95はJUCE 38〜43 ms、Reskia 70〜80 msで、差は再現した。同じ再生中のサンプリングでは、Reskia側の主な描画経路でステータスバーのラベル193サンプル、うち文字輪郭176サンプルを観測した。次はステータスバーの輪郭描画を短縮し、文字・位置・読み取り値と `Event Track Study.pro` の応答時間を再比較する。範囲を揃えた統合ログ集計はほかの画面にも広げる。異なる倍率の物理ディスプレイ間の移動を引き継ぎ、既定切替は保留する。[DLS Waveと候補別の統合記録](../development/macos-reskia-candidate-coverage-2026-11-29.md)

横Timelineの応答差を調べ、ステータスバーのラベルの輪郭を画素の隙間で分けて描く変更を採用した。小画像への描画と、AppKit更新領域の整数化はズームの応答を改善しなかったため取り消した。更新候補 `476d12d5…` でステータスバー帯の描画p95は4.21 msから0.63 ms、再生中のズームの画面更新p95は基準Reskiaの87 msから76〜83 msになった。日本語900 ptと同じ物理画面上の2倍→等倍→2倍でステータスの文言・配置と再生を照合した。両Release構成でCTest各159件が成功した。Sequence鍵盤、強制失敗からの復帰と編集・保存・別起動、先行範囲WAV全18本を再試験した。新しい候補の通常14実行で描画名84件を識別し、観測した暗黙のJUCE描画・合成は0件だった。合成VST3のホスト汎用窓と専用窓では編集・保存・別起動を確認した。次は `Event Track Study.pro` の再生中に、ズーム入力からCanvas描画開始、描画終了、画面更新の時刻を個別に採り、残る差の区間を特定する。描画台帳には新候補で照合した状態を追加し、全対象面の統合受入と倍率の異なる物理画面間の移動を引き継ぐ。既定切替は保留する。[ステータスバーの改善と回帰試験](../development/macos-reskia-status-paint-2026-11-29.md)

先行候補のSegment Triggerで、独立メニューとPasteサブメニューのReskia画像をJUCEが合成する経路を実機で観測した。共通のウィンドウ準備を呼ぶよう修正し、更新候補 `5d70629d…` で親子メニューのAppKitへの出力、Esc、MergeとUndo／Redo、保存と別起動、実機Core Audioと範囲WAVを照合した。両構成のCTestは各159件成功。別の診断候補を使った横Timelineのズーム計時で、Canvas描画のp95はJUCE 1.23 ms、Reskia 8.81 ms。入力配送と重ね描き後にも時間差があった。次は `Event Track Study.pro` の横表示を英語1280 pt・2倍で開き、Play From StartからZoom In／Outを繰り返して、Canvasのヘッダー・ルーラー・イベント描画を区間別に測る。再採取用の差分と12回分の前回計時は `scratch/reskia-zoom-menu.lmgtF2/` にある。統合受入では同じ専用LookAndFeelを使うMarker／Scriptのウィンドウ内メニューも開き、親子窓と最終出力を確認する。異なる倍率の物理画面間の移動と既定切替の判定を引き継ぐ。[メニューの受入とズーム計時](../development/macos-reskia-zoom-menu-2026-11-29.md) · [継続用プロンプト](macos-reskia-remaining-rendering-prompt.md)

横Timelineの描画を区間別に測り、時間の大きかった文字描画に、画素の隙間で輪郭を分ける既存の処理を適用した。arm64展開候補 `701168a7…` で、再生中のCanvas描画p95は先行Reskiaの8.50〜8.70 msから5.25〜5.38 ms、ズームの画面更新は59.52〜84.79 msから52.06〜56.35 msになった。同じ候補のJUCEでのズームは47.91 ms。Sequence鍵盤、Pattern子ビュー、日本語900 ptでの倍率往復、MarkerとScriptの親子メニューを再試験した。拍子ダイアログで上下スピンを長押しした場合の4→14→1とEscによる復元、Transitionで無効なスピンを長押しした場合の表示と入力値の保持も照合した。両構成のCTest各159件、実機Core Audio、先行9ケースのWAV全18本、強制失敗から復帰後の編集・保存・別起動を照合した。通常9実行で描画名76件を識別し、この範囲で観測した暗黙のJUCE描画・合成は0件だった。[Canvas計時と更新候補の試験](../development/macos-reskia-timeline-paint-cost-2026-11-29.md)

次は候補 `701168a7…` の統合試験として、`Start Length Proof.pro` の同一コピーを日本語900 ptで開く。Segment1の文書を開いてF11から「セグメント」タブを表示し、グループ枠、開始時刻、スピン、チェックボックスの通常出力を台帳の先頭行と対応づける。初回受入で採取した2倍の操作・保存値を引き継ぎ、等倍と往復、Bar／Beatの確定・取消し、保存と別起動を確認する。候補別の集計は `scratch/reskia-timeline-paint.7fArdy/release-drawing-routes.json` にある。描画を確認した面を台帳の状態ごとに対応づけて統合範囲を広げる。異なる倍率の物理画面間の移動と全対象面の統合受入を引き継ぎ、既定切替は保留する。[先行のSegment Propertiesの試験](../development/macos-reskia-segment-properties-2026-11-29.md)

候補 `701168a7…` を引き継ぎ、日本語900 ptのSegment Propertiesで2倍→等倍→2倍の枠と入力、等倍でのBar・Beatの確定と取消し、Undo／Redo・保存・別起動を照合した。6912 tickからの通常再生では保存した開始位置と無音の範囲をCore Audioで確認し、範囲WAVも両方式で一致した。設定の列見出し・ラジオ、CCの開閉・水平ズーム、範囲書き出しの確定・未確定進捗と取消し・再試行、StylePlayerの試聴・停止を同じ候補で再試験した。先行の結果と合わせた通常17実行で描画名101件を識別し、この範囲で観測した暗黙のJUCE描画・合成は0件。ケースと描画経路は `scratch/reskia-properties-integration.RfPiRD/covered-routes.json` に記録した。[Segment Propertiesと共通部品の統合記録](../development/macos-reskia-properties-integration-2026-11-29.md)

次は段階1の固有Propertiesを候補 `701168a7…` で統合試験する。`local/evidence/gui05c-wave-track/input/` の `Layer Study.pro` を別々に複製し、Wave Part 1のChimeからF11でWave、Loop、Performanceを開く。専用タブ、範囲ロック、減衰スライダーを等倍と2倍で照合し、Apply、Undo／Redo、保存と別起動、Core Audioと範囲WAVを先行基準に合わせる。その後はDLS減衰、Segment LengthとBoundary、新規文書・トラック追加の順に候補別の統合範囲を更新する。異なる倍率の物理ディスプレイ間の移動と全対象面の統合受入を引き継ぎ、既定切替は保留する。[Wave・DLSとSegmentの個別受入](../development/macos-reskia-specialised-properties-2026-11-29.md)

候補 `701168a7…` の等倍・2倍でWaveの専用タブ・ロック・減衰、DLSの減衰と無効スライダー、Segment Lengthと単独の境界Propertiesを照合した。編集の確定・取消し、Undo／Redo、保存・別起動は両方式で一致した。同じ候補で新規ファイル名の無効・有効、Band／Chordの複数追加・取消し・Undo／Redo・保存・別起動を再試験した。Wave、DLS、Segment、空の2トラック追加後の範囲WAVは先行出力と全バイト一致し、個別にCore Audioで発音・停止・再演奏を確認した。先行分と合わせた通常25実行で描画名119件を識別し、この範囲で観測した暗黙のJUCE描画・合成は0件だった。描画経路の集計は `scratch/reskia-specialised-integration.ZKRqW6/covered-routes.json`。[固有Propertiesと新規ファイル・トラック追加の統合記録](../development/macos-reskia-specialised-integration-2026-11-29.md)

次は候補 `701168a7…` の `choices-segment-{legacy,direct}/Project/` のコピーを使う。日本語900 ptの `Start Length Proof.pro` でBand1を開いてAdd/Remove PChannelsを表示し、一覧の選択・無効なRemove Selectedと候補17の追加・取消しを比較する。確定した場合はUndo／Redo、保存と別起動も照合する。その後は一括編集・配色・保存警告の入口を順に候補別の統合記録へ加える。異なる倍率の物理ディスプレイ間の移動と全対象面の統合受入は残っているため、既定切替は保留する。[PChannel追加の個別受入](../development/macos-reskia-dialog-choices-2026-11-29.md#拍子とpchannelの取消しと確定)

候補 `701168a7…` でPChannel 17の追加、VelocityとQuantize、RGB配色を両方式で照合した。取消し・Undo／Redo・保存・別起動で対象のSGPが一致し、Project参照の差分は更新時刻フィールドに限られた。PChannelと一括編集の範囲WAVは先行出力と全バイト一致し、実機Core Audioで発音・停止・再演奏を確認した。保存確認のCancelとYes All、負の時計時刻の警告と入力へのフォーカス復帰を確認した。先行分と合わせた通常32実行で描画名130件を識別し、この範囲で暗黙のJUCE描画・合成は0件だった。集計は `scratch/reskia-dialog-integration.qHIxWC/covered-routes.json`。[画面・操作・保存と音声の記録](../development/macos-reskia-dialog-integration-2026-11-29.md)

次は同じ候補で、`local/evidence/gui06b-file-output/input/` の `Path Designer Proof.pro` を英語1280 ptで開く。使い捨ての出力先に `Stems1.wav` を置き、WAV収録の保存先に同じディレクトリの `Stems.wav` を選ぶ。開始時の警告がReskiaからAppKitへ出力されること、閉じて再度開始を押した後の無効状態、既存ファイルのハッシュと入力の保持を両方式で確認する。続いて空DLS CollectionのInstrument追加警告を照合する。全対象面の統合受入と異なる倍率の物理ディスプレイ間の移動が残るため、既定切替は保留する。[警告の先行受入](../development/macos-reskia-batch-warnings-2026-11-29.md#時計時刻とfileoutputの警告)

候補 `701168a7…` でFileOutputの衝突警告と失敗状態の解除、空DLSの警告と一時文書の破棄を比較した。DLS楽器の選択、Parameter Controlの追加、Scriptの時刻欄で保存・別起動を照合した。3ケースの範囲WAVは先行出力と全バイト一致し、Core Audioで実機再生と停止を個別に確認した。段階2のTreeでは長い名前のDLS楽器を持つ検証素材を生成し、両バーを表示して横ドラッグ、縦ホイール、上端・左端への復帰を比較した。角の画素とスクロール位置が一致した。通常41実行で描画名143件を識別し、この範囲で暗黙のJUCE描画・合成は0件だった。集計は `scratch/reskia-warning-integration.fyTNqt/covered-routes.json`。[警告・参照選択とTreeの統合試験](../development/macos-reskia-warning-reference-integration-2026-11-29.md)

次は候補 `701168a7…` で、`local/evidence/wgui-5a6974aa/WGUI-06-01/integrated/work/` の `Windows Focus Baseline.pro` を日本語900 ptで開く。TreeからVelocity、DenseStrips、EditPosition、MixedRulers、DockOtherを順に開き、子文書の最小化ボタンで4件以上を最小化する。最小化欄の横スクロール、右端のRestoreとClose、前面とTransportの対象を両方式で照合する。開いた子窓の整列と重ね順、ツールチップの最終出力も同じ候補の台帳へ追加する。全対象面の統合受入と異なる倍率の物理ディスプレイ間の移動が残るため、既定切替は保留する。[最小化欄の先行受入](../development/macos-reskia-workspace-bars-2026-11-29.md#通常のmacos操作)

5文書の最小化欄に横バーが現れた状態で、描画方式間のボタン列の10 pt差を確認した。既定のLookAndFeelに依存していた横バーの寸法をクラシック部品と同じ17 ptに揃えた。更新したarm64展開候補 `baed6da3…` で両方式の表示位置とクリック領域、横スクロール、右端からの復元・閉鎖、前面とTransportの対象を照合した。4文書の整列・前面切替、ツールチップの表示・消去、Treeの角も確認した。両Release構成のCTestは各159件成功し、強制失敗から復帰後に編集・保存・別起動を確認した。更新候補の通常4実行で描画名68件を識別し、この範囲で暗黙のJUCE描画・合成は0件だった。新旧候補の集計は同じ証拠ルートの `fixed-covered-routes.json` と `covered-routes.json`。[最小化欄の修正と更新候補](../development/macos-reskia-minimised-workspace-2026-11-29.md)

次は候補 `baed6da3…` で同じ `Windows Focus Baseline.pro` を日本語900 ptで開き、Command＋コンマからショートカット表を表示する。行を選んでPage Down／Upし、列見出し、選択行、縦バー、無効な割当・削除・既定値ボタンの通常出力を両方式で比較する。オーディオ／MIDIから子ダイアログを開いてEscで設定に復帰する経路と、通常操作で表示できるスクロールバー角も確認する。先行候補の個別受入を引き継ぎ、変更の影響範囲と更新候補の実測を分けて記録する。全対象面の統合受入と異なる倍率の物理ディスプレイ間の移動が残るため、既定切替は保留する。[アプリ設定の先行受入](../development/macos-reskia-application-settings-2026-11-29.md)

候補 `baed6da3…` で、設定のショートカット表の選択、縦横スクロール、角の画素、MIDI・再生設定からの復帰を2倍と等倍で照合した。Output StatusとSynth StatusではMute／Solo、Reset、改名の取消し・保存・別起動、浮動と再ドック、32 PChannelのスクロールを再試験した。実機Core Audioと範囲WAVを別々に照合し、通常9実行で描画名85件、この範囲の暗黙のJUCE描画・合成は0件だった。[設定と補助ツールバーの統合試験](../development/macos-reskia-auxiliary-integration-2026-11-29.md)

Secondaryの枠数欄を直接編集したときの文字・選択・キャレットをReskiaへ接続した。更新候補 `816576df…` で入力の取消し・確定、12枠の左右端、試聴オプションと選択リスト、12枠目の実機再生・停止、別起動、Cue Aの範囲WAVを両方式で照合した。両Release構成のCTestは各159件成功。描画面の強制失敗から復帰後に枠数を保存し、別起動で12枠を確認した。更新候補で設定のMIDI・再生設定への出入りも再試験した。通常5実行の描画名64件で観測した暗黙のJUCE描画・合成は0件だった。候補別集計は `scratch/reskia-auxiliary-integration.ON7GuC/` の `covered-routes.json` と `secondary-covered-routes.json`。[更新候補でのSecondary試験](../development/macos-reskia-auxiliary-integration-2026-11-29.md#secondaryの枠数入力と12枠の操作)

次は候補 `816576df…` の `Secondary Slots.pro` を英語1280 ptで開き、BookmarksからPrepared Cuesを呼び出す。Add Bookmarkを表示し、入力欄で選択・キャレット・コピー・取消しを確認してから別名で確定する。更新・全削除のポップアップ、保存と別起動、欠落した参照の再割当を両方式で照合し、AppKitへの出力を候補別の台帳へ追加する。全対象面の統合受入と異なる倍率の物理ディスプレイ間の移動が残っているため、既定切替は保留する。[Bookmarkの先行受入](../development/macos-reskia-bookmarks-2026-11-29.md)

候補 `816576df…` でBookmarkの名前・選択・コピー、更新メニュー、削除の確定と取消し、Undo／Redo・保存・別起動を照合した。Cue Aの欠落からCue Bへの再割当と保存、Core Audioと範囲WAVを確認した。同じ候補でTransport Optionsの数値入力・子ダイアログ・無効状態、DLS試聴先の警告・ポップアップ・別起動と条件による発音差を比較した。先行と合わせた通常17実行で描画名80種類を確認し、この範囲の暗黙のJUCE描画・合成は0件だった。両構成のCTest各159件と強制失敗からの復帰は、同じ候補の先行結果を引き継いだ。[候補別の統合記録](../development/macos-reskia-bookmark-transport-integration-2026-11-29.md)

次は同じ展開候補で `StylePlayer Proof.pro` の別コピーを英語1280 pt・2倍で開き、Add-Ins → StylePlayerからSeed欄の選択とキャレット、Lengthに0を入力した警告、コンボと一時メニューを両方式で照合する。有効値へ戻した後に固定Seedで試聴・停止し、実機Core Audioを確認して台帳へ追加する。次いでプラグイン割当の通常経路を確認する。最終候補の全対象面の統合受入と異なる倍率の物理ディスプレイ間の移動が残っているため、既定切替は保留する。[StylePlayerの先行受入](../development/macos-reskia-alert-text-2026-11-29.md#styleplayerの専用入力欄) · [継続用プロンプト](macos-reskia-remaining-rendering-prompt.md)

候補 `816576df…` のStylePlayerでSeed欄、長さの警告、VariationとAbout、プレビューを比較した。固定Seedで作成した4小節は保存・別起動し、SGPは生成された2つのGUIDを揃えると一致した。オフラインWAVは両方式で全バイト一致した。プラグインは割当メニュー、ホストの汎用スライダーとプラグイン提供の専用窓、編集・保存・別起動を照合した。2種類のVST3の実機Core Audioと範囲WAV全4本を確認した。日英のHelpではF1、索引・検索、印刷取消しと文書への復帰、Containerでは名前・Aliasの編集と履歴、保存・別起動・Play Aliasを比較した。先行と合わせた通常31実行で描画名110種類を確認し、この範囲の暗黙のJUCE描画・合成は0件だった。[候補別の統合記録](../development/macos-reskia-styleplayer-plugin-integration-2026-11-29.md)

次は同じ候補で `Container ToolGraph Proof.pro` を英語1280 pt・2倍で開き、Treeから `Velocity Order.tgp` を開く。文書名の選択と確定・取消し、Undo／Redo・保存・別起動に続き、空・Off・Partial・Onの割当表示とPChannelの編集を比較し、AppKitへの出力を台帳へ追加する。文書名の再試験には `scratch/reskia-styleplayer-integration.HjfOBf/graph-next/run.zsh` を `direct candidate edit toolgraph` で実行し、保存後に `reopened`、旧方式に `legacy` を指定する。整理した別ケースでHelpの目次の手動開閉とContainerの空・埋め込み状態も引き継ぐ。全対象面の統合受入と異なる倍率の物理ディスプレイ間の移動が残っているため、既定切替は保留する。[ToolGraphの先行受入](../development/reconstruction-gui-toolgraph-2026-11-12.md)

候補 `816576df…` のToolGraphで文書名、PChannelグループの編集、Off・Partial・On・空の割当表示、10列の横スクロールを両方式で照合した。同じ候補で保存・別起動、Primaryへの割当と組み込み画面、実機Core Audio、範囲WAVを確認した。SegmentのEmbedded Libraryでは行の削除で一覧が空になり、Undoで行が復元した。日本語Helpの目次の開閉印と枝線、Script DesignerのLogEarlyメニューとMessage Windowも通常操作で照合した。先行と合わせた通常40実行で描画名133種類を確認し、この範囲の暗黙のJUCE描画・合成は0件だった。[候補別の統合記録](../development/macos-reskia-toolgraph-integration-2026-11-29.md)

次は同じ候補で `Script Audition Proof.pro` の別コピーを英語1280 pt・2倍で開き、`Scene Controller.spp` のInitialize、変数の確定と取消し、Sourceの3行目 `Count =` による構文エラー、修正とUndo／Redo、保存と別起動、Message WindowのClearを照合する。着手済みのルーチンメニュー再試験の素材と操作は `scratch/reskia-toolgraph-integration.F3Ur21/script-next/` にある。修正後はCore Audioと診断イベント、および欠落aliasより前の0〜512 tickの範囲WAVを確認する。全対象面の統合受入と倍率の異なる物理ディスプレイ間の移動が残るため、既定切替は保留する。[Script Designerの先行受入](../development/macos-reskia-script-designer-2026-11-29.md)

候補 `816576df…` のScript Designerで変数の確定・取消し、構文エラーと修正、Undo／Redo・保存・別起動を照合した。SourceとMessage Windowのスクロール、消去とフォーカス復帰も確認した。実機Core Audioの診断3件と0〜512 tickの範囲WAVを比較した。同じ候補のAudioPathではBus・効果挿入の無効状態、Send入力と取消し、効果順のドラッグ、Primaryへ組み込んだ保存と別起動を確認した。Paletteのドラッグ保持とEsc、Effects Listの解放時の像をAppKit出力まで照合した。音声は復元後の実機Core Audioと範囲WAVを比較した。次のStyle Designerは一覧・Chord RhythmとStyle Settingsの初期表示まで確認した。先行と合わせた通常48実行で描画名144種類を確認し、この範囲の暗黙のJUCE描画・合成は0件だった。[候補別の統合記録](../development/macos-reskia-script-integration-2026-11-29.md)

次は同じ候補の `Style Designer Study.pro` を英語1280 pt・2倍で開き、PatternのAを選択してメニューをEscで閉じる。Style SettingsのTempoを116.125へ変更して取り消し、112.000へ戻ることを照合する。その後は既定Bandの変更、Tempo・Pattern／Motifフォーム、Chord Rhythmの範囲とフラグを確認し、Undo／Redo・保存・別起動とMotifの実機試聴を比較する。初期画面、入力ハッシュと操作スクリプトは `scratch/reskia-script-integration.2vL4lW/style-next/`。全対象面の統合受入と異なる倍率の物理ディスプレイ間の移動が残るため、既定切替は保留する。[Style Designerの先行受入](../development/macos-reskia-style-designer-2026-11-29.md) · [入力の先行受入](../development/macos-reskia-style-input-2026-11-29.md)

候補 `816576df…` のStyle DesignerでTempo・既定Band、Pattern名とMotif Partフォーム、長さ・Groove・Embellishmentの編集とChord Rhythmの再表示を比較した。取消し・Undo／Redo、保存・別起動とMotifの実機Core Audioを照合した。BandがないStyleの無効状態と右クリックメニューは900 ptで確認した。外部Style Trackと組み込みPatternのS4範囲WAV全4本は先行出力と一致した。浮動Chordmap Propertiesでは名前の選択・取消し、ReturnとTab、保存・別起動とAppKitへの出力を照合した。先行と合わせた通常58実行で描画名151種類を確認し、この範囲の暗黙のJUCE描画・合成は0件だった。[候補別の統合記録](../development/macos-reskia-style-integration-2026-11-29.md)

次は同じ候補でWGUI-15-02の `EditMap.cdp` を開き、コード進行とSignpostを表示する。節点3のドラッグ、1BM端子の接続先変更、無効位置への解放と取消しを両方式で照合し、Undo／Redo、CDPの保存・別起動、Signpost表とPaletteのAppKitへの出力を確認する。試験素材の別コピーとハッシュは `scratch/reskia-style-integration.IEtFB5/chordmap-next/graph-fixture/` に用意した。続いて和声鍵盤・Inversionと生成経路を照合する。全対象面の統合受入と倍率の異なる物理ディスプレイ間の移動が残るため、既定切替は保留する。[グラフの先行受入](../development/macos-reskia-band-chord-map-2026-11-29.md#chordmap) · [分岐と接続の試験](../development/wgui-15-02-2026-11-20.md)

候補 `816576df…` でChordMapの節点と接続のドラッグ、空白への解放、Esc、重複警告、Undo／Redo、保存と別起動を照合した。PaletteのLayer 2とキー操作、D♯の保存・復元、Inversionの無効状態と実機試聴を両方式で比較した。変更した接続から生成したE経路は、保存して別起動で実機再生し、範囲WAVも一致した。Bandは表・枠、ミキサーと鍵盤の初期表示を両方式で確認した。先行と合わせた通常67実行で描画名176種類を確認し、この範囲の暗黙のJUCE描画・合成は0件だった。[候補別の統合記録](../development/macos-reskia-chordmap-integration-2026-11-29.md)

次は同じ候補で `Band0.bnp` のPChannel 10のRoomを選択し、ミキサーのPanとVol、ダウンロード鍵盤の範囲をドラッグする。取消し・保存・Undo／Redo・別起動と、受入済みの鍵盤試聴を両方式で照合する。初期画像・AX・素材のハッシュと再実行の入口は `scratch/reskia-chordmap-integration.1moBye/band-next/`。続いてDLS InstrumentとWaveの固有部品を追う。ChordMapのSignpost表の個別編集と、比較した範囲に含まれていない状態も台帳に残す。最終候補の全対象面の統合受入と倍率の異なる物理画面間の移動が残るため、既定切替は保留する。[Bandの先行試験](../development/macos-reskia-band-chord-map-2026-11-29.md#band)

2026-11-30。候補 `816576df…` のBandでPChannel 10のPan／Volとダウンロード鍵域59〜66、PChannel追加の取消し、Undo／Redoと別起動を照合した。DLS InstrumentでSustain 80.0%の保存・別起動と鍵盤試聴、Wave文書でPCM選択・倍率往復・ループ終端・試聴、Wave項目でVariationの有効・無効・保存・復元を確認した。保存文書は両方式で一致し、2ケースの範囲WAVは先行候補とも一致した。`EditMap.cdp` のSignpost表では1BMのGroup Bを切り替え、無効Pasteの表示とEsc、Undo／Redo、保存・別起動を照合した。累計の通常77実行で描画名183種類を確認し、観測範囲で暗黙のJUCE描画・合成は0件だった。[Band・DLS・Wave・Signpost表の統合試験](../development/macos-reskia-band-wave-dls-integration-2026-11-30.md)

次は同じ候補で `Band Study.pro` を900 ptで開き、SegmentのBands行からBand子窓を開いて親と左右に整列する。表と格子が上下に並ぶ狭幅状態で、無効PChannelの表示、PChannel追加とDLS割当の選択・取消し、スクロールと親への復帰を両方式で照合する。作業コピーの原本とハッシュ、試験用設定は `scratch/reskia-band-integration.33mKgR/band-narrow-next/`。DLSとWaveの未確認タブ・無効状態、SignpostのCadence編集、全対象面の統合受入と倍率の異なる物理画面間の移動を引き継ぎ、既定切替は保留する。[狭いBand子窓の先行試験](../development/reconstruction-r7-band-2026-11-12.md)

候補 `816576df…` の英語900 ptでBand子窓と親Segmentの整列、無効PChannel、スクロール、PChannel追加と空のDLS選択の取消し、親への復帰を照合した。別の素材では楽器を含むDLS割当の一覧・読取値・取消し・Undo／Redo・保存・別起動を照合した。Wave項目とDLSリージョンの減衰・無効欄を日本語、同一画面での等倍と2倍で再試験し、別起動、実機Core Audio診断と範囲WAVを照合した。Signpost表のC1追加、Paste有効化、Esc、保存と別起動を比較した。同じ候補で累計86回の通常操作と描画名188種類を観測し、その範囲で暗黙のJUCE描画・合成は0件だった。[狭いBand子窓ほかの統合試験](../development/macos-reskia-band-narrow-integration-2026-11-30.md)

次は同じ候補で `BandProject.pro` を開き、TreeからStereoを表示する。波形の右クリックからWave Toolsを開き、Sample／LoopのFine tune、PCM EditのPCM volumeの選択と取消しを両方式で照合する。続いてWave Track 5／6の標準タブの形・影、Lock／Persist／Mode、保存と別起動を再確認する。素材・ハッシュ・操作スクリプトは `scratch/reskia-band-integration.33mKgR/band-narrow-next/wave-controls-next/`。残る対象面の統合試験と倍率の異なる物理ディスプレイ間の移動を引き継ぎ、既定切替は保留する。[Wave ToolsとWave Trackの先行試験](../development/macos-reskia-wave-input-2026-11-29.md)

候補 `816576df…` のWave ToolsでFine tuneとPCM volumeの選択・取消し、Wave Track 5／6のタブ・影、Lock・Persist・Random RowとUndo／Redo・保存・別起動を比較した。PatternのPChannel欄と候補一覧の取消し、Partリンク、履歴と復元も比較した。WaveとPatternの実機Core Audioおよび範囲WAVを照合した。`Meter Boundary` ではMusic／Clockの切替と同じ4状態の罫線位置が両方式で一致した。同じ候補の通常97実行で描画名199種類を確認し、その範囲で暗黙のJUCE描画・合成は0件だった。[Wave・Pattern・横Timelineの統合試験](../development/macos-reskia-wave-controls-integration-2026-11-30.md)

横Timelineの `Event Track Study.pro` では、描画時間のログあり・なしの全8試行で水平スクロール16回とズーム12回が反映され、音声処理の欠落は各0件だった。ログなしの画面更新p95はReskiaで水平スクロール75.05〜76.26 ms、ズーム58.22〜69.47 ms、JUCEでそれぞれ56.13〜60.74 ms、40.50〜49.98 ms。更新時間差は既定切替の評価に引き継ぐ。[横Timelineの計時](../development/macos-reskia-wave-controls-integration-2026-11-30.md#横timelineの再生スクロールズーム)

次は `Tempo Study.pro` と `Meter Study.pro` の `Meter Groups` を同じ候補で開き、同拍内のTempo Cycleと確定・取消し、グループ別TimeSigと横スクロール、保存と別起動を照合する。素材と試験手順は `scratch/reskia-band-integration.33mKgR/band-narrow-next/wave-controls-next/tempo-groups-next/`。並行して検証記録から、横スクロールとズームの画面更新の差を、Canvasの処理と画面提示の区間に分けて追う。縦表示を含む残存対象面と倍率の異なる物理ディスプレイ間の移動を引き継ぎ、既定切替は保留する。[TempoとTimeSigの先行試験](../development/macos-reskia-timeline-timing-2026-11-29.md)

候補 `816576df…` の横Timelineで同拍内のTempo、グループ別TimeSig、和声トラック、Marker／Mute、Segment Trigger／Script、Velocity／Echo、Style参照とLyric本文を比較した。Tempo・拍子とS4のSGP、歌詞の空欄・変更後のSGPは旧描画と全バイト一致し、別起動で復元した。歌詞は3,841 tickの通知、保存済み各ケースは実機Core Audioと範囲WAVを照合した。通常109実行の描画名202種類で、観測した暗黙のJUCE描画・合成は0件だった。[横Timelineの統合試験](../development/macos-reskia-tempo-meter-integration-2026-11-30.md)

画面更新の診断では、両方式各1回のメインスレッドの採取で、Reskia側のCanvasを含むAppKitバックビューの描画に多くのサンプルがあった。Canvas内では字形の取得より輪郭の塗りつぶしを多く観測した。次の計時ではCanvas外の描画とAppKitへの引き渡し後を入力時刻と対応させる。[横Timelineのスタック採取](../development/macos-reskia-tempo-meter-integration-2026-11-30.md#横timelineの画面更新差を調べた診断)

次は `Vertical Integration.pro` を同候補で開き、縦表示のMusic Timeループ、鍵盤追従のスクロール・ズーム、Page Turnの位置線と停止を旧描画と比較する。続いて `Transport Proof.sgp` のClock Timeループを同じ候補で照合する。作業コピーの原本、ハッシュ、起動・計時スクリプトは `scratch/reskia-band-integration.33mKgR/band-narrow-next/wave-controls-next/vertical-next/`。全対象面の統合受入、更新時間差と倍率の異なる物理ディスプレイ間の移動を引き継ぎ、既定切替は保留する。[縦表示とバッキングの先行試験](../development/macos-reskia-vertical-backing-2026-11-29.md)

候補 `816576df…` の縦TimelineでMusic／Clock Timeループの境界位置と折返し、鍵盤追従、Page Turnの位置線と停止を照合した。スクロール24回・ズーム14回の全入力が反映され、音声の欠落は0件。Reskiaの入力から画面変化までのp95はスクロール45.48 ms、ズーム49.44 ms、旧描画では29.87 msと44.61 msだった。Tree改名とScript SourceでIME候補位置、取消し・確定、保存と別起動を、File PropertiesとContainerで読み取り専用パスとフォーカス復帰を比較した。Edit GUIDで取消し、確定・依存参照の更新と別起動を照合した。同じ候補の通常123実行で描画名206種類を観測し、その範囲で暗黙のJUCE描画・合成は0件だった。[縦Timeline・IME・読み取り専用欄の統合試験](../development/macos-reskia-vertical-ime-integration-2026-11-30.md)

次は `Start Length Proof.pro` を同じ候補の日本語900 ptで開き、浮動Segment PropertiesのStart Bar／Beatの選択・キャレット・Tab順、Esc、Returnでの確定、Undo／Redo、保存・別起動を比較する。続いて `Capture Notes.sgp` の名前欄で日本語IMEを照合する。素材の原本、ハッシュと先行操作スクリプトは `scratch/reskia-band-integration.33mKgR/band-narrow-next/wave-controls-next/properties-input-next/`。同候補で未確認の画面・状態、更新時間差、倍率の異なる物理画面間での移動を引き継ぎ、既定切替は保留する。[単行Propertiesの先行試験](../development/macos-reskia-properties-text-2026-11-29.md)

候補 `816576df…` で、浮動Segment PropertiesのStart Bar／Beatと名前欄、日本語Helpの索引・検索、DLS WaveのEdit GUIDを両方式で照合した。Startと名前の保存SGPは両方式で一致し、別起動で復元した。DLSの変更はGUIDの16バイトに限られ、別起動の演奏を48 kHzのCore Audioコールバックと4本の同一WAVで確認した。同じ配布ZIPを別の場所に再展開し、署名・arm64・実行ファイルとReskiaのハッシュを照合した。同候補の通常131実行で描画名206種類を観測し、この範囲で暗黙のJUCE描画・合成は0件だった。[浮動Properties・日本語Help・DLS Waveの試験](../development/macos-reskia-properties-help-release-2026-11-30.md)

次は再展開した `release-audit/fresh/` の同じ候補で `Windows Focus Baseline.pro` を開く。TreeからEditPositionを開き、VelocityとCascadeで重ねる。子窓の前面と描画順を実機画面で比較し、通常表示のAppKitへの出力と、台帳の「診断用PNGの生成」の旧方式／Reskia方式の出力を確認する。その後、統合ケースの実行ログを台帳の画面・状態に対応づける。全対象面の統合受入、Timelineの画面更新差と倍率の異なる物理画面間での移動を引き継ぎ、既定切替は保留する。[再展開先と候補の照合](../development/macos-reskia-properties-help-release-2026-11-30.md#配布候補の展開と残件) · [子窓と診断用PNGの先行試験](../development/macos-reskia-appkit-workspace-2026-11-29.md#診断用pngの回帰)

再展開した候補 `816576df…` を起動し、VelocityとEditPositionの重ね順・前面切替・最小化と復元・全画面を比較した。音符の削除とUndo／Redo、保存と別起動を照合し、編集したSGPは両方式で一致した。「表示」とシーケンス描画の親子メニューはAppKitバッキングへの出力を確認し、Escと拡大の操作結果が一致した。診断PNGは両方式で900×595 px、同一ハッシュ。台帳の対応する7状態群に実機画像・操作結果・描画ログを対応づけた。通常134実行で描画名209種類を観測し、この範囲で暗黙のJUCE描画・合成は0件だった。[再展開候補での子窓・メニュー・診断PNG](../development/macos-reskia-workspace-release-2026-11-30.md)
