# Windows 98 SEでのDirectMusic Producer原版スクリーンショット採取計画

2026-11-29（JST）。UTMの **Windows 98 SE - Producer Trial** で Microsoft DirectMusic Producer **5.3.0.900** を操作し、macOS C++版のUI比較に使えるスクリーンショットを集める。静止時の外観に加え、選択やフォーカス、押下・ドラッグ、確定・取消しによって、どの部品がどの位置で変わるかを確認する。[原版の起動・構成記録](../development/windows-98-ui-reference-2026-11-29.md#directmusic-producer-530900の起動試験) · [原版の参照基準](../reference/directmusic-producer-macos-baseline.md)

既存の原版調査を使って撮影する場面と入力を選ぶ。新規画像には実際に原版を操作したWindows 98 SEの条件を付ける。過去のWindows撮影、Helpの掲載図、別VMのWin32見本を参照した場合は、出典をそれぞれ記す。採取した事実を現行WGUIケースとmacOS C++版の画面へ対応付ける。実装と受入の順序は現行WGUI計画に従う。[既存の原版GUI調査](../../legacy/windows/docs/analysis/original-gui/README.md) · [資料台帳](macos-original-gui-source-register.md) · [現行WGUI計画](macos-windows-gui-followup-9ceedcdd-plan.md)

初回と別チャットでの再開には[継続用プロンプト](windows-98-producer-screenshot-prompt.md)を使う。

## 1. 撮影環境と開始状態

| 項目 | 基準 |
| --- | --- |
| 実行先 | UTM 5.0.8の `Windows 98 SE - Producer Trial`。英語版Windows 98 SE 4.10.2222、QEMU i386・i440FX、PS/2入力。採取開始時に実機の値を読み直す |
| 原版 | `C:\Program Files\Microsoft DirectMusic Producer\DMUSProd.exe`。ファイル版 5.3.0.900、SHA-256 `fad2eec4d5dacd3bfd67694ea63ca169517902b73e30d283998cf7726e41c011` |
| 表示 | 起動試験で使った800×600 px、High Color 16-bitを主条件とする。WindowsのDPI・配色・フォント・ComCtl32・ゲスト作業領域を原版VMで採取する。ゲスト描画の等倍PNGを基準にする |
| 窓 | 本体最大化を共通条件にする。空の本体、Projectを開いた状態、子窓を復元サイズにした状態を用意する。狭幅の比較は主条件と同じゲスト設定で本体だけ縮め、実寸と位置を記す |
| 追加解像度 | 全ツールバーや長い一覧が800×600で収まらないケースに限り、Cirrusドライバーが選べる広いモードを試す。ゲストの再表示とPNGを確認してから採用し、800×600の画像と撮影条件を別に記録する |
| 音声 | DirectX 9.0c 4.09.0000.0904、仮想 `sb16`、Windows付属 `SB16.VXD`。再生ケースでは使用ポート、AudioPath、音源、停止・再生の状態を記す。画面で見える再生位置やメーターと、実際の音の確認は別に記録する |
| 作業単位 | 採取開始時にアプリの起動先、警告の有無、開いているProjectを確認する。設定の初期状態を控え、再開時は意図したProject・ウィンドウ・表示設定に戻してから撮影する |

入力は、起動確認済みの `QuickStart.pro`、`DemoStyle.stp`、`heartland.sgp` などを入口にする。QuickStartはフォルダー名 `QuickStart` を保って一式を複製する。編集する資料はケースごとの作業コピーを使い、入力と保存後のファイルをSHA-256で識別する。既存Windows資料の入力が使えない場合は、原版のUIで同じ操作を再現できる最小のProjectを作り、作成手順を残す。追加のWAVやSMFは出自を記録し、正式な回帰用fixtureとして採用するときは `tests/fixtures/` で管理する。[起動時に使った入力](../development/windows-98-ui-reference-2026-11-29.md#directmusic-producer-530900の起動試験) · [ケースの進め方](macos-windows-gui-followup-9ceedcdd-plan.md#4-1ケースの進め方)

## 2. 採取順と撮影対象

前半で操作頻度の高い本体・共通部品を採り、その条件をTimelineと各Designerで使う。表の各行は入口と撮影状態を持つケース群。複数の画面を含む行は実施時に子ケースに分け、全体図と必要な詳細を対応させる。代表的な編集では、元に戻した直後や別起動後の状態まで撮る。

### 第1回　基準、本体、ドック

| ID | ケース | 撮る状態と比較点 |
| --- | --- | --- |
| W98-00 | 環境と最初の画面 | OS・原版の版、表示設定、デスクトップ、本体起動直後・Projectなし・QuickStart読込後。最大化と復元時の本体・クライアント領域、ツールバー構成を採寸する |
| W98-01 | 本体メニュー | File・Edit・View・Add-Ins・Window・Help。無文書、文書あり、選択あり、子窓切替後で、項目順、区切り、チェック、無効、サブメニュー、アクセスキーを撮る。コンテキストメニューは開いた行や空白が分かる全景も残す |
| W98-02 | ツールバーの移動 | Standard Toolbar、Transport、Bookmarks、複数段を代表に、グリップ、押下直後、移動中の枠、固定境界の内外、浮動化、上下の再固定、横移動、狭幅の段送り、浮動窓の閉じる操作とViewの連動、別起動後の配置を撮る |
| W98-03 | Project Treeの移動と選択 | 展開、選択と非アクティブ選択、改名、コンテキストメニュー。左固定、幅変更の押下とドラッグ、最小/最大幅、浮動、右固定、Viewで非表示/再表示、別起動後の位置・展開を追う |
| W98-04 | MDIと浮動Properties | 2文書でタイトル、フォーカス、移動・リサイズ、最小化・最大化・復元、Tile/Cascade、閉鎖後の対象。Propertiesを開いたまま文書を切り替え、前面、フォーカス、内容の追従を撮る |

第1回の最初に、現存するStyle DesignerとViewの画像を採取条件と照合し、来歴を確認できたものを既存図として索引に登録する。初回の新規撮影は **W98-00 → W98-01 → W98-02の浮動と再固定 → W98-03の左右固定** とする。通常画像の寸法と、ドラッグ中の枠・ポインターの採取方法をここで確認する。[本体メニュー](../../legacy/windows/docs/analysis/original-gui/ui-01-main-menus.md) · [原版ツールバー](../../legacy/windows/docs/analysis/original-gui/ui-01-toolbar-docking.md) · [原版Tree](../../legacy/windows/docs/analysis/original-gui/ui-01-project-tree-docking.md) · [Macのワークスペース](../development/macos-reskia-appkit-workspace-2026-11-29.md)

### 第2回　作成、保存、共通コントロール

| ID | ケース | 撮る状態と比較点 |
| --- | --- | --- |
| W98-05 | File New、Open、Save | New Project、New File、ファイルの種類一覧、Open Project、Import、Save As、Close。初期値、フィルター、無効な確定、上書き、保存／破棄／取消し、別起動の復元を撮る |
| W98-06 | 共通コントロール | 原版からボタン、チェック、ラジオ、数値スピン、コンボ、ツールチップ、進捗、スクロールバー、リスト列見出し、色ダイアログの実例を採る。通常、フォーカス、押下、選択、無効、ドロップダウンを開いた状態を必要な組で記録する |
| W98-07 | Segment Properties | Segment、Loop、Info、Boundaryの全ページを同じSegmentで撮る。Length、Start、Repeat、Infinite、Music／Clock Time、GUID、ページ間の有効状態、Tab順、正常値と入力警告、確定・取消しを追う |

共通部品の詳細図には、どの文書のどの操作から出したかを付ける。フォーカスや無効化で見え方が変わる例を優先し、同じ種類の静止図を各画面で繰り返さない。[Segment Properties](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md) · [Tab順](../../legacy/windows/docs/analysis/original-gui/seg-10-info-keyboard.md) · [Macの共通コントロール](../development/macos-reskia-controls-2026-11-29.md)

### 第3回　Segment、Timeline、日常編集

| ID | ケース | 撮る状態と比較点 |
| --- | --- | --- |
| W98-08 | Segment作成とトラック追加 | 名前・長さと初期トラック、Add New Tracksの全項目とスクロール、単独/複数選択、確定/取消し、グループと順序、空のストリップ |
| W98-09 | ルーラー、スクロール、分割 | 4/4と6/8、Tempo/Time Sigの前後、倍率、横端、縦スクロール、Trackヘッダー、列幅、行高、折りたたみ、狭幅。時刻0、主要目盛りとイベントの相対位置を記す |
| W98-10 | Sequence Partとノート | 背の異なるPart、鍵盤、PChannel、Instrument、縦ズーム。単独・矩形・範囲選択、ノート中央／両端のカーソル、Snapあり/なしの押下・途中・解放・Esc、Note Properties、複数選択、Undo/Redo |
| W98-11 | CCとClipboard | CC／PBend等のレーン作成、選択、曲線端点とReset、ズーム境界、Curve Properties。Copy/Cut/Paste、Merge/Overwrite、文書をまたいだ対象とUndo/Redo |
| W98-12 | 時刻付きトラック | Chord、ChordMap参照、SignPost、Style/Pattern、Band、Command、Lyric、Marker、Mute、Wave、Segment Trigger、Script、Parameter Controlを個別に確認。空行、代表イベント、選択中、専用Properties、移動・取消しを撮る。W98-08で確認した原版の追加一覧と照合し、漏れを補う |

同じSegmentを別の工程で使う場合は、トラック順、PChannel、拍子、ズームとスクロールを固定する。カーソル形状、プレビュー、確定後のデータ位置が別々に変わる操作では、各状態を同じ倍率で残す。[既存のSEG-01〜15調査表](../../legacy/windows/docs/analysis/original-gui/README.md#segment-エディターの調査表) · [現行WGUIのTimeline・編集ケース](macos-windows-gui-followup-9ceedcdd-plan.md#3-作業順原版資料ケース別受入)

### 第4回　文書別Designer

| ID | ケース | 撮る状態と比較点 |
| --- | --- | --- |
| W98-13 | Band・DLS・Wave | Bandの表と鍵盤、PChannel、音色選択、Pan/Volume。DLSのCollection/Instrument/Region、Velocity・鍵域・Envelope、Waveの波形・拡大・ループ・選択範囲、Trackへの配置、参照変更。空と素材あり、選択連動、境界と取消しを撮る |
| W98-14 | Style・Pattern・Motif | Style一覧、Default Band、Pattern／Motifの入口、Partの共有/独立、Variation Choices、鍵盤・ロール、Properties、内蔵Patternと外部Styleの選択。代表的な試聴状態と停止後を撮る |
| W98-15 | Chord・ChordMap・SignPost | 鍵盤とコード階層、ルートと表示、節点とリンク、作成・選択・解除・無効ドロップ、Cadence、Compose Chordsの選択・生成後、対応するTimeline |
| W98-16 | AudioPath | PChannel、行と列、Buffer、Send、効果の順序、PaletteとProperties。空/設定済み、選択、並べ替え、無効な宛先、確定と取消し |
| W98-17 | Container・ToolGraph | 参照と埋め込み、alias、Script Content、Tool順序とPChannel割当、要素の追加・削除と読込先の切替、保存・復元 |
| W98-18 | Script・Message Window | Source、Routine、Variable、手動起動とTimeline配送の入口。実行前後、メッセージ、エラー行、修正後、ウィンドウ切替 |

各Designerは最低限、入口から開いた全画面、主なペインの選択状態、専用の設定ページを採る。編集・保存の代表ケースでは、親文書や参照先の変化も採る。[既存のアプリ全体調査表](../../legacy/windows/docs/analysis/original-gui/README.md#アプリ全体の調査表) · [Macの残る描画の台帳](macos-reskia-remaining-rendering-plan.md#残る描画の台帳)

### 第5回　再生、出力、補助画面

| ID | ケース | 撮る状態と比較点 |
| --- | --- | --- |
| W98-19 | Transportと境界 | Primary・Secondary、停止・再生・要求中、現在位置、テンポ、ループ折返し、Boundary、Transition、Queue、個別停止。操作対象の文書と時刻の単位を対応させる |
| W98-20 | オプション、状態表示、出力 | MIDI/Performance Options、メトロノーム、Bookmarks、Synth／Output Status、WAV/MIDI収録と書き出し。待機・動作中・完了、無効、取消し、保存先・上書き・エラーを比較する |
| W98-21 | Helpと補助アプリ | Helpの目次・索引・検索・前後移動・F1、編集画面への復帰。StylePlayer、Farmなどは、現在のVMで使える配布物と入口を確認し、使える範囲で起動・代表操作を撮る |
| W98-22 | 複合ケースと取りこぼし | 2文書でのTree・Properties・Transportの対象、外部参照欠落・再指定、保存失敗・再試行、別起動での復元。先行回の保留や画像だけでは判断できない状態について、条件を絞って撮り直す |

見た目の変化が依存環境によって起きない場合は、操作前と到達した画面を採り、必要な依存物と試した経路を記録する。[原版のTransportと出力](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md) · [原版Help](../../legacy/windows/docs/analysis/original-gui/ui-14-help.md) · [原版の補助アプリ](../../legacy/windows/docs/analysis/original-gui/ui-14-companion-apps.md)

## 3. 1ケースの撮影手順

1. **開始状態を記録する。** ケースID、原版の起動先と版、環境ID、入力のパスとSHA-256、表示中の文書、部品の選択・有効状態を確認する。文書を使う場合は、子窓とツリーの状態、拍子・時刻・ズーム・スクロール・PChannelなど、結果を再現する最小限の条件を記す。
2. **何が変わるか分かる順で撮る。** 一操作ずつ入力し、ゲストの反映を見て次へ進む。通常は操作前、必要な中間、確定または取消し後の順。ツールバーやTreeは「押下 → 移動中 → ドロップ境界の手前/内側 → 解放 → 復帰」を分ける。キーやマウスボタンを保持した瞬間は、その状態のまま採取する。
3. **原図と詳細を保存する。** ゲストの全画面をPNGで採取し、余白と対象の関係が分かる状態を残す。測定用にはゲスト画面の画素寸法と一致する方法を使い、UTM枠を含む画像しか得られない場合は、切り出した矩形と親画像の対応を記録する。接写は原図から切り出し、リサイズや注釈を加えた説明図は別ファイルにする。ポインターが取得できない場合はその図に明記し、必要なら別のキャプチャ方法で追試する。
4. **寸法と条件を残す。** 比較対象の枠・キャプション・行高・分割線・パディング・スクロールつまみ・メニュー起点などを、原図のゲストpx座標で記す。色を採る場合は色深度・配色・フォーカスとサンプル位置を記す。macOS側のpt換算と見た目の判断は、Windowsの実測値から分けて記録する。
5. **操作と図を照合する。** 名前と番号を付け、誤操作や途中の別画面の混入、スケールの変化、読み取れない文字や端点、欠落した押下状態を確認する。保存を伴うケースは作業コピーを再読込する。終了時は一時的なView・ツールバー・ウィンドウ状態を基準状態へ戻すか、次のケースに引き継ぐ状態を明記する。

UTMの表示とゲスト入力は別々に確認する。PS/2の相対マウス操作を基準にし、自動入力を使ったケースでは入力方法を記録する。起動や描画が遅い場合は直前の状態を見てから再試行する。既知のロゴ停止ではゲストディスクの状態を確認し、復旧手順に従う。[UTMでの起動・復旧記録](../development/windows-98-ui-reference-2026-11-29.md#directmusic-producer-530900の起動試験)

## 4. 保存先とmacOS版への引継ぎ

- 採取作業は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/` に置く。ケースと実施回をディレクトリで分け、`W98-02-010-before-toolbar-drag.png`、`W98-02-020-drag-float-outline.png` のように操作順が分かる名前にする。図索引と検証結果の入口はリポジトリの `docs/development/` の実施記録へ載せる。確定した原本一式はCT2000X8の `archive/<日付>/` へ保管し、収録元・保管先・サイズ・SHA-256を照合する。[外部ディスクの運用](../development/external-storage.md)
- 図索引は1図1行とし、図ID、相対パス、SHA-256、画素寸法、撮影時刻、ケース/実施回、環境ID、入力ID、操作、前後状態、ポインターの有無、親画像と切出し矩形を記す。比較欄に旧原版資料、現行WGUIケース、対応するMac画面と検証箇所を記す。
- 各ケースの短い比較メモに **観測した事実 → macOS側で確認する項目 → 比較の合格条件** を残す。例として、Toolbarの再固定では、グリップの実測位置、解放前の枠、解放後の段と隣接バー、Viewのチェック状態を対応付ける。同じ図に複数の用途があれば索引から再利用する。
- 優先度は、共通部品の差、頻繁に使う編集フロー、既存仕様の不明点、個別Designerの差の順で判断する。Win98特有の見え方とProducerの操作上の挙動を比較メモに残し、実測できなかった寸法や挙動には推定・保留の根拠を付ける。[参照基準と根拠の区分](../reference/directmusic-producer-macos-baseline.md#根拠の区分)

## 5. 各回と全体の完了判定

- **各回**。開始条件、操作、原図、必要な詳細と画像の来歴を索引からたどれる。通常・選択・無効、ドラッグ前・中・後など、該当する状態をケース表の項目に対応付ける。撮れなかった状態には到達点、理由、再試行に必要な条件を記す。
- **全体**。W98-00〜22および実施時に追加した子ケースについて「採取済み」「既存Win98図で充足」「一部採取」「保留」「対象外」の結果と根拠を記録する。原版の版・入力・画面条件・操作順を再現でき、macOS版で確認する箇所が各完了ケースにある。音や保存については、そのケースで確認した範囲を記す。
- **開始時点**。Windows 98 SEでの原版起動、Viewメニューのチェック、QuickStart読込とStyle Designer表示は構築時の観測がある。ケース表は計画段階。W98-00で既存図を索引と照合して、以後の採取を開始する。[既存Win98図の記録](../development/windows-98-ui-reference-2026-11-29.md#directmusic-producer-530900の起動試験)

## 6. 採取の進捗と再開点

| ケース | 状態と証拠 | 次の操作 |
| --- | --- | --- |
| W98-00 | 2026-11-29。基準画面20図、表示設定、最大化・復元の採寸、QuickStart作業コピーの読込、既存Style／View図との来歴照合を採取。図とアーカイブを照合済み。通常停止後にゲスト作業コピーを照合し、4素材の一致とProjectのバイト差を記録した。[実施記録と図索引](../development/windows-98-producer-w98-00-2026-11-29.md) | W98-01で専用コピーのQuickStartルートを選択し、File／Editを開く。 |
| W98-01 | 2026-11-29。メニュー6種、Project・Tree・Timelineの選択、ImportとEsc、2文書の切替を原図40点と詳細3点で採取し保管を照合した。通常停止後のゲスト作業コピーのSHA-256も記録した。[実施記録と図索引](../development/windows-98-producer-w98-01-2026-11-29.md) | W98-02でケース用QuickStartのheartlandを開き、Standard Toolbar右端の押下と浮動枠を採る。 |
| W98-02 | 2026-11-29。Standard・Transport・Bookmarksの浮動／再固定、候補枠、取消し、狭幅の段送り、View連動、別起動の配置を原図48点と詳細5点で採取し保管を照合した。[実施記録と図索引](../development/windows-98-producer-w98-02-2026-11-29.md) | W98-03で専用コピーのheartlandを開き、左固定のProject Treeの仕切りを押す。 |
| W98-03 | 2026-11-29。左と右の仕切り、幅の限界、浮動と左右の候補枠、View、選択と改名、別起動時の位置と展開を原図42点と詳細6点で採取し保管を照合した。[実施記録と図索引](../development/windows-98-producer-w98-03-2026-11-29.md) | W98-04で専用QuickStartを開き、DemoStyleとheartlandの2文書を表示する。 |
| W98-04 | 2026-11-29。2文書のMDI整列、移動・リサイズ、最小化・復元・最大化、Propertiesの選択追従と閉鎖後の対象を原図30点と詳細4点で採取し保管を照合した。[実施記録と図索引](../development/windows-98-producer-w98-04-2026-11-29.md) | W98-05でFile → Close Project、続けてFile → Newの既定値を撮る。 |
| W98-05 | 2026-11-29。新規、Openとフィルター、MIDI取込、Save Asと上書き確認、保存・破棄・取消し、別起動での復元を採取した。保存物4点と図の保管を照合した。[実施記録と図索引](../development/windows-98-producer-w98-05-2026-11-29.md) | W98-06で専用QuickStartのDemoStyleを開き、列ヘッダーとチェックの採取から始める。 |
| W98-06 | 2026-11-29。共通部品の通常・フォーカス・押下・選択・無効、Colorの展開・変更・取消しを採取。進捗を同VMのW98-05の原図で照合し、全景38点と詳細6点を保管した。[実施記録と図索引](../development/windows-98-producer-w98-06-2026-11-29.md) | W98-07で専用コピーのheartlandを開き、F11でSegment Propertiesを表示する。 |
| W98-07 | 2026-11-29。Segment Propertiesの4ページ、Tab順、Length・Start・Loop・GUID・Boundaryの有効状態、警告、確定／取消し、保存と別起動を原図74点と詳細4点に記録した。保存値と保管を照合した。[実施記録と図索引](../development/windows-98-producer-w98-07-2026-11-29.md) | W98-08でPropsとProjectを閉じ、専用Project TrackStudyを新規作成する。 |
| W98-08 | 2026-11-29。Segmentの作成、全17トラックの一覧、単独・複数選択、確定／取消し、グループと並び、空ストリップを採取。2文書を保存し別起動とRIFFのグループ値を照合した。[実施記録と図索引](../development/windows-98-producer-w98-08-2026-11-29.md) | W98-09で複製版TrackStudyのTracksMainを開き、4/4の基準図を撮る。 |
| W98-09 | 2026-11-29。4/4→6/8、Tempo、秒と小節のルーラー、横拡縮、縦横端点、ヘッダー拡幅と狭幅を採取。RIFFと別起動を照合して保存した。[実施記録と図索引](../development/windows-98-producer-w98-09-2026-11-29.md) | W98-10で検証済みの専用UI98Casesを開き、DemoMIDIのSequenceを展開する。 |
| W98-10 | 2026-11-29。ノート中央と左右端、Grid/None、押下・途中・解放・Esc、Undo/Redo、矩形／範囲、Partの高さと鍵盤、保存・別起動を採取。原版の終了時異常と保存後の1音の差分を記録し保管を照合した。[実施記録と図索引](../development/windows-98-producer-w98-10-2026-11-29.md) | W98-11で専用UI98CasesのDemoMIDIを開き、Part 4のCC欄を操作する。 |
| W98-11 | 2026-11-29。PBend／Expressionの描画・端点・Reset、横拡縮、Copy/Cut/Paste、文書別Undo/Redoと別起動の復元を採取。保存後の曲線と宛先ノートを照合した。[実施記録と図索引](../development/windows-98-producer-w98-11-2026-11-29.md) | W98-12で専用QuickStartのheartlandを開き、既存イベントを確認する。 |
| W98-12 | 2026-11-29。既存イベントと10種の追加トラック、専用Properties、Waveの配置とUndo、InGain曲線、保存と別起動を採取。W98-18でScript配送、W98-22とW98-22-Tで各イベントの移動・取消しと、Chordmap・Muteの同じドラッグ操作に対する挙動を補った。[初回の実施記録と図索引](../development/windows-98-producer-w98-12-2026-11-29.md) · [W98-22の追試](../development/windows-98-producer-w98-22-2026-11-29.md) · [W98-22-Tの追試](../development/windows-98-producer-w98-22-t-2026-11-29.md) | W98-13の専用QuickStartでHeartland StyleからBand Defaultを開く。 |
| W98-13 | 2026-11-29。BandのPan／Volumeと音色、DLSのWave依存・Region・Envelope、Waveの範囲選択・ズーム・ループ端、Treeからの配置と参照変更・Undoを採取。保存ファイルとProject再読込を照合した。[実施記録と図索引](../development/windows-98-producer-w98-13-2026-11-29.md) | W98-14の専用QuickStartでHeartlnd.stpのStyle Designerを開き、一覧とDefault Bandの候補を採る。 |
| W98-14 | 2026-11-29。Style一覧とDefault Band、Partリンク・解除・独立、Variation Choices、Motif設定と試聴中／停止、外部Styleと内蔵Patternを採取。RIFFと再読込結果を照合した。原版終了時の例外を記録した。[実施記録と図索引](../development/windows-98-producer-w98-14-2026-11-29.md) | W98-15の専用QuickStartでFile → NewからChordmapを作り、初期Designerを採る。 |
| W98-15 | 2026-11-29。Chordの4段鍵盤と転回、Signpost FとCadence、Pathの節点・2本の接続、禁止と許可、Composeの警告・生成・Undo／Redoを採取。生成値と保存・再読込を照合した。[実施記録と図索引](../development/windows-98-producer-w98-15-2026-11-29.md) | W98-16の専用QuickStartでFile → NewからAudioPathを作る。 |
| W98-16 | 2026-11-29。空と標準テンプレート、PChannel・Bus・Buffer、PaletteからEcho追加、効果順と取消し、無効GUID、Sendと受信Bufferを採取。列・ペイン位置と保存後の再表示を確認。[実施記録と図索引](../development/windows-98-producer-w98-16-2026-11-29.md) | W98-17の専用QuickStartでContainerを作り、Add/Remove Filesを開く。 |
| W98-17 | 2026-11-29。ContainerのEmbed／Reference、Script Contentの識別子、ToolGraphの3ペインとグループ、保存と再読込を照合。登録前の空のPaletteを採取し、Tool追加と割当はW98-17-Tで補った。[実施記録と図索引](../development/windows-98-producer-w98-17-2026-11-29.md) | W98-18の専用QuickStartでScriptを作成し、Add-InsのMessage Windowを開く。 |
| W98-17-T | 2026-11-29。試験Tool2種を一時登録し、未改変の原版でPalette、追加、列順とEsc、青色のPChannel割当を採取。別起動、RIFFの値、一時登録の解除を照合した。[実施記録と図索引](../development/windows-98-producer-w98-17-t-2026-11-29.md) | W98-21-Sで配布アーカイブの `Essentials` からStylePlayerを探す。 |
| W98-18 | 2026-11-29。AudioVBScriptのSource・Routine・Variable、構文診断と復旧、手動呼び出しとTimeline配送を採取。別起動後に小節2でログを再現した。[実施記録と図索引](../development/windows-98-producer-w98-18-2026-11-29.md) | W98-19の専用QuickStartでheartlandを開き、停止時のTransportと空のSecondary枠を採る。 |
| W98-19 | 2026-11-29。Primary／Secondary、枠個別停止、現在位置、有限ループと境界停止、TransitionとQueueを採取。ループ設定を保存し再読込した。[実施記録と図索引](../development/windows-98-producer-w98-19-2026-11-29.md) | W98-20の専用QuickStartでViewからTransport Optionsを表示する。 |
| W98-20 | 2026-11-29。Options、メトロノーム、Bookmarks、Synth／Output Status、MIDIとWAVの待機・記録・終了、上書き取消しと保存先エラーを採取。SMFの発音とWAVの非ゼロPCMを照合した。[実施記録と図索引](../development/windows-98-producer-w98-20-2026-11-29.md) | W98-21でHelpのContentsと編集画面のF1を確認し、Farm Demoへ進む。 |
| W98-21 | 2026-11-29。Helpの目次・索引・検索・履歴とTree／TimelineのF1、Farmの起動と押下を採取。CHMとFarmの入力SHA-256を照合した。[実施記録と図索引](../development/windows-98-producer-w98-21-2026-11-29.md) | W98-22の専用QuickStartでheartlandと別のSegmentを開く。 |
| W98-21-S | 2026-11-29。同じ配布物から実行ファイル・Style・ChordMapを再取得し、216ファイルを照合。StylePlayer 1.0の起動、候補一覧、再生、停止、再生成、Motif、Aboutを採取した。[実施記録と図索引](../development/windows-98-producer-w98-21-s-2026-11-29.md) | W98-22-Tで既存のChord、Groove、Style、Band、Patternの移動と取消しを補う。 |
| W98-22 | 2026-11-29。2文書の選択と前面、保存先エラーと別名保存、参照欠落と明示再指定、再読込、イベント移動の追試を原図66点と詳細5点で採取。保存物と元の外部参照ファイルを照合した。[実施記録と図索引](../development/windows-98-producer-w98-22-2026-11-29.md) | W98-22-TでChordとGrooveから移動を追試する。 |
| W98-22-T | 2026-11-29。Chord、Groove、Style、Band、Patternの移動を原図25点と詳細2点で採取。Styleはドラッグ中のEscで元位置を保持し、PatternノートはEsc後も移動が残った。Undoと作業コピーの破棄を照合した。[実施記録と図索引](../development/windows-98-producer-w98-22-t-2026-11-29.md) | W98-00〜22と3子ケースの統合索引と保管を監査する。 |

2026-11-29に第5節の完了判定を実施した。W98-00〜22と追加3ケースは採取済み。W98-00の構築時の図も索引で対応を確認した。26ケースの全景1,084図と詳細102図を統合索引に収め、CT2000X8の2,626ファイルを作業側と照合した。[全体の実施記録](../development/windows-98-producer-capture-audit-2026-11-29.md) · [統合図索引](../../local/evidence/win98-producer-screenshots/figure-index-all.jsonl) · [保管の監査結果](../../local/evidence/win98-producer-screenshots/capture-audit.json)
