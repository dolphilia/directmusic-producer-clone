# Windows追加調査をmacOS版に反映する計画（9ceedcdd）

2026-11-20（日本時間）策定。Windows版の追加調査を使い、Mac版の画面で操作の入口と状態を読み取れるようにし、確定・取消し・保存・再演奏の結果を原版の観測と照合する。配置、密度、操作中の手掛かりはスクリーンショットから読み取り、Mac版の既存部品と描画で表現する。

比較基準の採取から統合受入まで、WGUI-07〜17の52ケースで進める。再開するケースは[進捗表](#5-進捗)で確認する。[継続用プロンプト](macos-windows-gui-followup-9ceedcdd-prompt.md)は同じリポジトリのチャットで繰り返し使える。

## 1. 対象と引継ぎ

対象は `4eb821833a48bb37c34deb042c9e6c895f0d994c`（直接の親）から `9ceedcddd61c374c7c6e2797dd553c278ed8dca3` への単独差分。集合は `git diff --name-status 9ceedcdd^ 9ceedcdd` で確定する。追加は調査本文70件と画像2,680点（JPEG 2,671、PNG 9）、更新はMarkdown 34件（調査索引1件を含む）とUI互換台帳1件で、計2,785ファイル。追加画像は全点が調査本文から参照される。更新本文は差分行を確認し、旧版から続く関連図はその観測を読むために使う。調査索引と互換台帳には後続の `5a6974aa` でも変更が入ったため、この工程の記録には `git show 9ceedcdd:<パス>` の内容を使う。[調査索引の現行版](../../legacy/windows/docs/analysis/original-gui/README.md) · [UI互換台帳の現行版](../../legacy/windows/docs/analysis/ui-compatibility.json)

比較の出発点はWGUI-06-01で統合受入したarm64 Release。1280／900 ptのツールバー・右Tree、2文書のフォーカス、ルーラー・トラック／範囲選択、挿入・Velocity・試聴・Undo、保存と別起動を回帰基準にする。S2はStageのSequence／Expression、16秒の演奏SMF、768,000フレームの範囲WAV。S1／S3／S4は先行版と一致した範囲WAV、S5／S6はProjectとTreeの再読込を引き継ぐ。前回のCTestは148件成功。候補・入力ハッシュを確認し、現在の差があれば記録して新しい比較基準を採る。既存の作業ツリーの変更と過去の証拠は採取状態のまま扱う。[前回の統合受入](../development/wgui-06-01-2026-11-20.md) · [候補のビルド入力](../../local/evidence/wgui-5a6974aa/WGUI-06-01/build-inputs.sha256) · [先行計画](macos-windows-gui-followup-5a6974aa-plan.md)

WGUI-07-01で前回と同じビルド入力229件を照合し、今回のMac Releaseと代表17図の比較を採取済み。各ケースでは本文索引の `caseIds` と図索引の参照箇所から担当資料を引き、本文・画像の版と追加／継承を確認する。原版のProject・保存物・計測ログなど、作業領域に未収録の資料は本文に記された観測を使い、Macでは作業コピーか合成入力で該当条件を検証する。別の作業環境でローカル索引が見つからない場合は、ケースの資料リンクと固定コミットから担当分を引ける。[今回の比較基準](../development/wgui-07-01-2026-11-20.md) · [本文索引](../../local/evidence/wgui-9ceedcdd/WGUI-07-01/document-index.jsonl) · [追加図索引](../../local/evidence/wgui-9ceedcdd/WGUI-07-01/figure-index.jsonl) · [継承図索引](../../local/evidence/wgui-9ceedcdd/WGUI-07-01/inherited-figures.jsonl)

旧UIF第8節の監査残り、Windowsの物理Ctrl／Shift・Velocity 1・toolbar図30の来歴、Macの物理ポインター／Esc・仕切りカーソル・Insertは記録ごとの条件で追試する。音響録音・聴取と物理MIDIはR0／R3の残件を引き継ぐ。この工程の独立した比較は手元の資料とMacで進める。[旧UIF監査](../development/ui-fidelity-uif-09-09-2026-11-19.md) · [物理入力の引継ぎ](../development/wgui-06-01-2026-11-20.md#判定と次工程への引継ぎ) · [先行再構築計画](directmusic-producer-macos-reconstruction-plan.md#11-次の具体的な作業と後続計画への接続)

## 2. 比較条件と記録

原版の画面・操作・保存・試聴について、既存の原版資料とCrossOverで判断がつかない場合に、[UTMのWindows XP原版環境](../development/original-producer-utm-xp-2026-11-23.md#比較の進め方)を使う。ケース用の作業コピーを作り、同じ入力で観測した条件と結果をケース記録に追記する。UTMのXPは動作がかなり遅い。自動操作では各入力の反映と描画の完了を確認してから次に進み、起動・文書を開く操作・保存の待ち時間に余裕を持たせる。[自動操作時の待ち時間](../development/original-producer-utm-xp-2026-11-23.md#自動操作時の待ち時間)

Windows 98の標準部品の描画と操作を補足で調べる場合は、[Windows 98のUI観測環境](../development/windows-98-ui-reference-2026-11-29.md)を使う。ケースにはゲストの版・ComCtl32・DPIと採取状態を記し、Producerの原版観測とは別の根拠として扱う。

- **O** は原版観測。本文の操作、通常版と診断用コピー、画像の採取時点、キーの物理保持とメッセージ上の修飾ビットを区別する。ピクセル寸法、DPI、親子窓、Transport速度、音源、開始状態は各調査に従う。保持中を要求した画像が解放後に返った回、録音の読取り限界、原版の異常終了や未再現も条件付きの観測として記録する。
- **D** は形式資料・Help。小節／拍／Grid／tickと実時間、表示値・設計値・実行値を分ける。必要に応じてRIFFのイベント、参照ファイル識別子、GUID、フラグ、順序、SMFの時刻／チャンネル、PCMを独立に解析する。**L** はMacの実装・実測。**I** は資料不足やOS差を補う判断。原版の原物が手元にある場合はその版を固定し、本文と掲載図だけから使った条件は明記する。比較用素材は前回のコピーまたは単一の差を判別できる合成Projectから用意し、生成条件とハッシュを記録する。[参照基準](../reference/directmusic-producer-macos-baseline.md)
- Macの通常入口は1280 ptと900 ptを起点とする。Retina倍率、窓の寸法、実フォーカス、前面文書とPrimary、View、ズーム、Snap、拍子、テンポ、選択状態を記録する。保持中の状態を診断入力で測った回は通常GUIの操作と区別する。Windows固有のショートカットやOLEの観測は、転送種別、ドロップ先、確定・取消しとMacの対応する操作で比較する。
- コードはC++20＋固定JUCE 9.0.5＋CMake。共通画面・Timeline・Propertiesは `apps/desktop`、読み書きと文書の状態は既存の `modules/formats`・`modules/project`、音楽規則と再生は `modules/music`・`modules/engine` の責務を使う。形式・編集・再生の差を切り分け、関連する既存入力と旧保存物の読込みを回帰に含める。[リポジトリ構成](../architecture/repository-layout.md) · [開発環境](../development/building.md)

## 3. 作業順・原版資料・ケース別受入

### WGUI-07 比較基準

- **WGUI-07-01 資料の割当とMac Release。** 単独差分の全パスとSHA-256、本文・画像ID・ケースIDの対応を索引にし、未収録の保存物・ログ・録音と旧版からの参照を記録する。更新索引と台帳ではVariation／Style SeedとChord Pathの追記を確認する。前回の候補と現在の変更を照合し、構成・コンパイル・起動・CTestを行う。採取時の構成先は `build/wgui-07-01`。通常／狭幅でメニューと2文書、TimelineとTransport、Style／Patternから代表状態を採取し、修正前の差、流用できる入力と不足する入力を記す。この時点の代表図の照合と、後続ケースの割当図の目視結果をそれぞれ残す。[原版調査索引](../../legacy/windows/docs/analysis/original-gui/README.md) · [UI互換台帳](../../legacy/windows/docs/analysis/ui-compatibility.json) · [前回の採取手順](../development/wgui-00-01-2026-11-20.md)

### WGUI-08 共通画面

- **WGUI-08-01 メニューの状態とキー操作。** 図01〜07の7状態（Project未読込、Project行、未読込のファイル行、子を表示中の論理行、Timelineの空セル、選択中のノート、子を閉じた論理行）でFile・Editを照合する。文書種別、選択・Clipboard・履歴に応じたコマンドの有効状態と対象、Importの階層、Viewのチェック、Add-Ins・Window・Helpの入口をMacのアプリ内メニューと標準メニューで確認する。原版のAlt＋Eで有効表示が残った条件（図17〜24）も使い、Macでは選択変更直後の表示と実行対象の一致を確認する。クリック・キー操作、サブメニューからのEsc、閉じた後のTreeのキー操作とTimelineの選択、編集1回に対する履歴1件を照合する。[メニュー調査](../../legacy/windows/docs/analysis/original-gui/ui-01-main-menus.md) · [修正前のMacメニュー](../development/wgui-07-01-2026-11-20.md#代表図と修正前の比較)
- **WGUI-08-02 つかみ位置と幅。** 前回の同段・浮動・再固定を回帰にし、今回の資料にある両バーのグリップ／空白の対照、上辺・下辺での余白と見切れ、幅を往復した段送り、表示設定の別起動を確認する。原版で同じ軌跡の結果が異なる回は直前の配置を記録する。[ツールバー](../../legacy/windows/docs/analysis/original-gui/ui-01-toolbar-docking.md) · [Viewの追記](../../legacy/windows/docs/analysis/original-gui/ui-01-view-toolbars.md)
- **WGUI-08-03 Treeのキーと文書選択。** 上下・左右・EnterでProject、ファイル行、論理行の展開／選択／文書を開く動作を照合。左右固定・浮動、2文書、Propertiesと次回のPrimaryを対照にし、隠したときの前回のフォーカス復帰を確認する。改名と保存はWGUI-09-02へつなぐ。[Treeの操作](../../legacy/windows/docs/analysis/original-gui/ui-01-tree-rename.md)

### WGUI-09 作成・保存・参照

- **WGUI-09-01 新規作成とLength。** File・Standard・キーの3入口、複数種別と指定名、Add Tracksへの遷移・取消しを比較する。Bars 1／999とClocktimeのゼロ・3.250秒・999:59.999、単位切替時の保持と繰上げを表示・SGP・別起動で照合。異常終了が報告された入力は作業コピーで読み込んで閉じるまで試し、作業ファイルを再度読めることを確認する。[入力境界](../../legacy/windows/docs/analysis/original-gui/seg-01-create-length.md) · [作成手順の追記](../../legacy/windows/docs/analysis/original-gui/seg-01-creation.md)
- **WGUI-09-02 改名の入口と保存順。** ファイル行のRenameと論理行のF2・Propertiesを区別し、Esc、競合、確定、保存の順序を試す。Tree・Transport・Trigger表示、実ファイル名・論理名・GUID・Project内ファイル識別子・旧参照を、別プロセスで読んで照合する。[Treeの改名](../../legacy/windows/docs/analysis/original-gui/ui-01-tree-rename.md) · [複数文書での追記](../../legacy/windows/docs/analysis/original-gui/seg-15-multiple-documents.md)
- **WGUI-09-03 別名保存と閉じる。** Project内外の新しい保存先へSave Asし、元ファイル・新ファイル・Tree行・参照元・開いているエディターを追う。閉鎖確認の5ボタンを作業コピーで分け、保存・破棄・取消し後の再読込と、未保存変更の扱いを確認する。[Save AsとClose Project](../../legacy/windows/docs/analysis/original-gui/seg-13-save-as-close.md) · [再読込の追記](../../legacy/windows/docs/analysis/original-gui/seg-13-reopen.md)
- **WGUI-09-04 既存ファイルへのSave As。** 同じProjectの未読込／編集中ファイル、外部の既存ファイル、保存元自身を対照にし、上書き確認と取消し、閉鎖時にどの編集が保存されるか、別起動でのGUID・旧参照・他の文書の保持を照合する。失敗した保存を再試行できることも確認する。[既存Segmentへの別名保存](../../legacy/windows/docs/analysis/original-gui/seg-13-save-as-existing.md)
- **WGUI-09-05 欠落参照の復旧。** Project内改名、外に移したTarget、ファイル指定の取消し、Emptyを保存する前／後、外部指定、名前とGUIDが別の候補を比較。解析した参照値、Treeの状態、再演奏する対象を、復旧直後・保存後・別起動で照合する。[改名・欠落・復元](../../legacy/windows/docs/analysis/original-gui/seg-15-segment-reference-recovery.md) · [Trigger参照の追記](../../legacy/windows/docs/analysis/original-gui/seg-14-segment-trigger.md)
- **WGUI-09-06 読込順と別Projectの参照。** 先行読込の有無、候補一覧と自動選択、別Projectの明示参照、閉鎖時のYes／No、ファイル識別子だけを変えた対照を比較する。既存のMacのProject／参照モデルで作れる操作を確認し、複数Projectの扱いに差が残る場合は必要な状態と影響を記す。保存したDMRF・識別子と実際の起動先を確認する。[別Projectと読込順](../../legacy/windows/docs/analysis/original-gui/seg-15-reference-project-order.md)

### WGUI-10 Timelineの表示と時間変換

- **WGUI-10-01 横ズームと表示端。** 1小節と長いSegment、3種類の原版幅、Macの通常／狭幅でスクロール量、端での位置線、ズーム下限・上限、両ルーラー、別起動の横位置と倍率を照合する。子窓切替・最大化で表示状態の所属先を確認する。[横表示](../../legacy/windows/docs/analysis/original-gui/seg-03-horizontal-viewport.md) · [文書切替の追記](../../legacy/windows/docs/analysis/original-gui/seg-02-03-viewport.md)
- **WGUI-10-02 表示スケール。** Windowsの100%／125%とMacの論理寸法・Retina倍率を記録し、小節線間隔、トラック名列、Treeの仕切り、Properties内の見切れと操作可否を比較する。画面上のpx値を論理寸法と対応づけ、画面設定を戻したときの状態と保存物を照合する。[表示スケール](../../legacy/windows/docs/analysis/original-gui/seg-03-04-display-scale.md)
- **WGUI-10-03 トラックのグループと縦表示。** 多数のトラックでヘッダー境界、行高、グループ変更による並び、狭幅と縦スクロール、折りたたみを確認。グループ変更と表示上の並びを保存したデータ、Properties、開き直した位置で比較する。[ヘッダー・グループ・スクロール](../../legacy/windows/docs/analysis/original-gui/seg-04-headers-groups-scroll.md) · [トラックヘッダーの追記](../../legacy/windows/docs/analysis/original-gui/seg-04-track-headers.md)
- **WGUI-10-04 拍子境界とグループ別の格子。** 4/4→6/8と3/4対照、横幅とクリック順による先行値の薄いラベル、境界でのInsert／Undoを確認。複数Groupの共通ルーラーと各Sequence、拍子トラックがない対照、Segment Propertiesの参照先を区別する。[拍子境界と薄いラベル](../../legacy/windows/docs/analysis/original-gui/seg-03-09-meter-viewport.md) · [複数グループのTimeSig](../../legacy/windows/docs/analysis/original-gui/seg-09-time-signature-groups.md) · [Tempo／TimeSigの追記](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md)
- **WGUI-10-05 Tempoの入力と同時刻。** 小数の表示と保存精度、数値の上下限、不正値と取消し、同じ拍・tickの2件を選ぶ操作と絶対時刻0のレコード順を照合する。TimeSig移動後の再配置、保存・別起動・再生に使われたテンポを対照にする。[Tempoの入力境界](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-boundaries.md)

### WGUI-11 ノート・CC・Clipboard

- **WGUI-11-01 ノートの移動・伸縮・所属拍。** Grid／Noneで同軌跡の本体・左右端、上下の音高、選択前後とPropertiesのBelongs to Beatを比較。論理時刻、オフセット、物理時刻、長さ、音高、履歴1回分、保存・再読込を照合。前回の上端Velocityと試聴を対照にする。[ドラッグと所属拍](../../legacy/windows/docs/analysis/original-gui/seg-07-note-drag-resize.md) · [ノートのポインターの追記](../../legacy/windows/docs/analysis/original-gui/seg-07-note-gestures.md) · [選択の追記](../../legacy/windows/docs/analysis/original-gui/seg-05-selection.md)
- **WGUI-11-02 Snapと先頭・表示端。** None／Grid／Beat／Barlineの同じ座標で挿入と横移動、時刻ゼロ付近、鍵盤上での解放、右端と手動スクロールを比較。表示位置・Snap・イベントの別起動を確認する。[Snapの4方式](../../legacy/windows/docs/analysis/original-gui/seg-07-note-snap-viewport.md)
- **WGUI-11-03 ノートとCCの捕捉。** 原版のポインターと点線枠、押下・移動・解放直前・確定後、縦横端と手動スクロールを照合。Macの通常ドラッグと保持中の診断で、確定前の描画、Esc、端での位置変換、履歴と保存値を比較する。原版の物理ボタン保持で自動スクロールが未観測の条件は追試事項として残す。[保持中と確定前後](../../legacy/windows/docs/analysis/original-gui/seg-07-08-drag-viewport.md)
- **WGUI-11-04 一括VelocityとQuantize。** 選択範囲と適用対象3種、Offset／Limit Range、開始と長さの補正を、対象外イベントの保持、Undo／Redo、再読込で確認する。[一括編集](../../legacy/windows/docs/analysis/original-gui/seg-07-note-batch-edits.md)
- **WGUI-11-05 CCレーンと複数編集。** 中心移動、反転、値域、複数選択、削除、Undo、保存済み高さと開閉を確認する。保持中のハンドル表示はWGUI-11-03と共有し、個別高さを変える入口の未観測条件を引き継ぐ。[CCの移動と高さ](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-drag-selection-height.md) · [CC曲線の追記](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md)
- **WGUI-11-06 Sequenceの文書・グループ・拍子間貼り付け。** 別グループと別拍子へ、矩形のノートとルーラーの範囲だけを使ったCopyを比較。原版のMerge／Overwriteで消去される端と部分重複、宛先のGroup・PChannel、物理／論理時刻と長音、文書単位のUndoを保存して照合する。[グループ間](../../legacy/windows/docs/analysis/original-gui/seg-15-cross-group-paste.md) · [拍子間](../../legacy/windows/docs/analysis/original-gui/seg-15-cross-meter-paste.md) · [Clipboardと履歴の追記](../../legacy/windows/docs/analysis/original-gui/seg-05-clipboard-history.md)
- **WGUI-11-07 同時に選択した複数トラックとMarker。** 同種2本、Marker＋Sequence、MarkerとEnter Switch Pointの上下段を比較。1小節と半小節の範囲、貼り付けの始点・終点とOverwrite消去端、Propertiesと別起動の保存値を照合する。[複数トラック](../../legacy/windows/docs/analysis/original-gui/seg-15-multi-track-paste.md) · [Markerの部分範囲](../../legacy/windows/docs/analysis/original-gui/seg-15-marker-range-paste.md) · [Marker／Muteの追記](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md)

### WGUI-12 Transport・ループ・Reset

- **WGUI-12-01 ループ端点と再表示。** ルーラーの位置線と範囲選択から入口を比較し、LoopタブでMusic／Clock Time、逆順端点、Reset、Repeat 0を入力する。確定直後・別起動の表示と `segh`／設計値を比較し、原版が停止中だけで確認した逆順値の読込みと、Macで演奏を開始できる条件を区別する。[ループ端点](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-endpoints.md) · [Loop Boundaryの追記](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md)
- **WGUI-12-02 2文書とPrimary／Secondary。** 音色やPCMで2文書を識別し、再生中の前面・Tree切替、エディターを閉じた文書の再生、同時再生と枠だけの停止、境界の予約を照合。位置表示・演奏元・実際のNote Offを区別する。[複数文書での再生](../../legacy/windows/docs/analysis/original-gui/seg-15-multi-document-playback.md) · [Transport位置の追記](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md)
- **WGUI-12-03 CC Resetと直接切替。** PBend／Expressionの持続音と停止、短いReset Duration前後、直接切替、再有効化、保存・再読込を同じ音源で対照にし、変化時刻と音高・音量をcallbackとSMFまたはWAVで測る。[CCとResetの再生](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-playback-reset.md)
- **WGUI-12-04 音楽時刻ループのCC。** Instantの位置、2回の折返し、Enable Reset、Expressionの移動と再読込を同じループで照合。折返し前後を曲線の保存時刻・実際の出力で比較する。[ループ折返しとReset](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-loop-reset.md)
- **WGUI-12-05 時計時刻の長さ・ループ・CC。** Clocktimeの長さとClock Time Looping、Track Flags、Sequence時刻表示を独立に切り替え、終点の1 ms前／同時／後、終点を延ばした対照、Enable Resetのみ、Music Timeの1 tick前を比較する。tick・ms・参照時刻・サンプル位置の換算を記す。[Clock TimeのCC境界](../../legacy/windows/docs/analysis/original-gui/seg-08-12-clock-time-cc-reset.md)
- **WGUI-12-06 Sequenceの追加小節とピックアップ。** 実長の外と本体内に別の音を置き、Play From Start・有限／無限ループ・自然終了の時刻と発音を比較。末尾の追加小節に関するHelpとSequenceで観測された範囲を区別し、PatternはWGUI-14-05で比較する。[ピックアップと追加小節の追記](../../legacy/windows/docs/analysis/original-gui/seg-10-extra-bar-playback.md)
- **WGUI-12-07 直接TransitionとMarker／Align。** 上段Markerの前後、次のBeat、下段Enterの優先、3種のAlignと代替境界、既定と明示指定のBoundary／Timingを同じ切替素材で照合。切替先の実開始とピックアップを保存値・演奏出力で確認する。[MarkerとAlign](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-markers-align.md) · [ピックアップの追記](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md)

### WGUI-13 DLSとWave

- **WGUI-13-01 DLSの短いノートとRelease。** Forward／Loop and Release、短長のNote OffとVolume Releaseを対照に、実際に繰り返すPCMと終端側の区間、Region再表示・保存・別起動を確認する。[短いノート](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-short-note-release.md) · [Note Off後の追記](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md)
- **WGUI-13-02 WaveのTreeからの配置。** ファイルと論理子ノード、異なるLayer／PChannel、表示中の複数Variation、重なる位置と対象外を比較する。通常ドラッグのコピー／禁止と、診断コピーで観測した候補・確定を分け、確定した参照・Variation、取消し、Undo、再読込を照合する。[論理子ノード](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-child-native-drop.md) · [ドロップの経路](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tree-drop-routing.md) · [Variation配置の追記](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tree-variation-drop.md)
- **WGUI-13-03 再生中のWave Variation。** 同じ波形を使い、切替操作が効く境界と既に鳴ったPCMの継続、次の発音と保存される設定を照合。原版の第5小節で絞り込んだ入力時刻を、録音・画面・イベントの各時刻で区別する。[途中切替の時刻](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-variation-switch-time.md) · [発音境界の追記](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-live-variation-boundary.md)

### WGUI-14 PatternとVariation Choicesの編集

- **WGUI-14-01 Part／PartRefの表示と既定値。** 別表示のNote Color、リンクの選択共有・解除と実編集後のGUID、移動とPChannel、Default Play Mode、Chord Level、Inversion Boundariesの自動／手動を照合。既存ノートと新規挿入、保存・別起動・試聴の差を確認する。[Note Color](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-note-color.md) · [Partの既定値](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part-defaults.md) · [Partへの追記](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md)
- **WGUI-14-02 Pattern CCとPChannel。** 同一音符にPBend／ExpressionとVariationを割り当て、表示・番号・MIDI・PCM、別／同一PChannelの複数Part、Output StatusのMute／Soloを照合。曲線の所属変更とリンク／独立の保存値・再読込を確認する。[VariationとCC](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-cc-variation-audio.md) · [複数Partの発音](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-multipart-audio.md) · [Pattern Controlsの追記](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md)
- **WGUI-14-03 Variation Choicesの行とセル。** 行ボタンと条件セル、網掛けのEnable、修飾付き選択、縦横ドラッグ、有効／無効行のCopy・Pasteと行数警告を照合。保存した条件ビット、Partイベントと再読込を比較する。[行選択とEnable](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-choices-rows.md) · [セルとドラッグ](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-choice-cells.md) · [Ctrl／Shiftクリック](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-choices-key-click.md)
- **WGUI-14-04 別文書への貼り付けとIMA。** コピー元を閉じた場合と行数違い、IMA／DirectMusicの単独・混在行、形式切替、内部ビットと余分な変換の有無を保存、Undo、別起動で確認する。[別SegmentとIMA](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-cross-document.md)
- **WGUI-14-05 Patternの追加小節とRuntime。** 内蔵Partの左右の灰色小節で入力し、長さ・Quick Response／After Prepare・自然終了を変えた発音をWGUI-12-06と比較する。Runtime Save Asの音符・境界と設計用保存、別起動での演奏を照合する。[PatternとRuntime](../../legacy/windows/docs/analysis/original-gui/seg-10-pattern-extra-runtime.md)

### WGUI-15 和声・Variation選択・Style Seed

- **WGUI-15-01 Chordの試聴と転回候補。** Chord InversionのNext・Legal?、候補単独試聴、演奏中の試聴との対照、許可を減らした候補とPart音域を確認する。選択・保存・実際に鳴る音高を別々に照合する。[Chordの試聴](../../legacy/windows/docs/analysis/original-gui/seg-14-chord-audition.md) · [転回と音域](../../legacy/windows/docs/analysis/original-gui/seg-14-chord-inversion-range.md) · [Chordの追記](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md)
- **WGUI-15-02 Chord Pathの分岐と接続。** 空き／使用済み端子の捕捉、仮の接続線、接続先の確定・取消し、複数分岐、Weight 0と非ゼロ、Compose Chordsの固定条件を比較。保存・別起動の接続と生成された進行を照合する。[分岐と復元](../../legacy/windows/docs/analysis/original-gui/seg-14-chord-path-branches.md) · [端子とプレビュー](../../legacy/windows/docs/analysis/original-gui/seg-14-chord-path-drag-preview.md) · [Chord Pathの追記](../../legacy/windows/docs/analysis/original-gui/seg-14-chord-path.md)
- **WGUI-15-03 内蔵Partと外部Styleの和声変換。** Keep Constant、変更したChord Level、外部Styleの転回許可とLowの対照を同じ音列で比較。Segment側とStyle側の設定、実際のMIDI音高・範囲境界と別起動を照合する。[Patternのコードと音域](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-chord-range.md) · [外部Styleの転回](../../legacy/windows/docs/analysis/original-gui/seg-14-external-style-inversion.md) · [Lowの対照](../../legacy/windows/docs/analysis/original-gui/seg-14-external-style-low.md)
- **WGUI-15-04 Variationのコード条件。** Functions／Root／Type／Destを変え、画面の赤い番号、保存ビット、初回と再試聴の音列を比較する。単一／複合条件、条件外、表示だけを変えた対照、順序とrandomの範囲を照合する。乱数を含む回は観測系列から一般則を決める前に対照を取る。[コード条件](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-chord-criteria.md) · [単一・複合条件](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-condition-order.md) · [再試聴](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-criteria-replay.md)
- **WGUI-15-05 Play方式とReset。** 3方式、Resetオン／オフ、単独表示／全表示、同一起動・別起動の初回、連続再演奏、実際の有限ループを区別する。Partの設定値と発音のVariation系列を照合し、表示・試聴・演奏の履歴を確認する。[Playと有限ループ](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-play-modes.md) · [起動直後のReset](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-play-restarts.md) · [別起動のReset](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-reset-restart.md) · [Variation Orderの追記](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-order.md)
- **WGUI-15-06 先行試聴と内蔵／外部参照。** 全表示での最初の再生までの操作を切り替え、Part見出し、Variation Choices、単独試聴、前面とTransport対象、内蔵Patternと外部Styleを対照にする。別起動ごとの系列、表示と実発音を照合する。[全表示前の操作](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-order-prior-audition.md) · [内蔵／外部参照](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-style-reference.md) · [Pattern／Styleの追記](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md)
- **WGUI-15-07 Style Seedの入力・再適用。** 有効／無効、同値のOK、上限4,294,967,295、0・空欄・上限超過、キー入力と貼り付け、Cancel後の値を比較する。`psrd`・Enableと別起動後の音列を照合し、保存値の復元と同値再適用による実行状態の差を区別する。[Seedの境界](../../legacy/windows/docs/analysis/original-gui/seg-14-style-seed-bounds.md) · [Seedの追記](../../legacy/windows/docs/analysis/original-gui/seg-14-style-seed.md)
- **WGUI-15-08 複数Styleと外部Functions。** 参照を切り替える位置、有限ループと等長の直線再生、V単独／IV＋Vの素材、連続試聴を比較する。参照イベントからの編集入口、Seedの共有範囲とMIDI系列を保存・別起動で照合する。[複数Styleとループ](../../legacy/windows/docs/analysis/original-gui/seg-14-style-seed-references.md) · [外部StyleのFunctions](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-external-functions.md)

### WGUI-16 Trigger・Script・Parameter

- **WGUI-16-01 Segment Triggerのドラッグとコピー。** 同一拍の選択、Ctrl／Shiftでの移動・コピー、Segment Trigger内とSequence上のドロップ、確定しない操作を比較する。OLEの候補と確定は診断の条件ごとに記録し、Macでは既存のClipboard／ドラッグ経路で保存された項目、Undo、参照先を確認する。[修飾ドラッグ](../../legacy/windows/docs/analysis/original-gui/seg-14-trigger-modifier-gestures.md) · [ドロップ先の追跡](../../legacy/windows/docs/analysis/original-gui/seg-14-trigger-ole-routing.md) · [コピー・移動の確定](../../legacy/windows/docs/analysis/original-gui/seg-14-ole-tracked-copy-move.md) · [ドラッグの追記](../../legacy/windows/docs/analysis/original-gui/seg-14-trigger-drag.md)
- **WGUI-16-02 Script Trackの複数選択と確定。** 同一拍のRoutine、直前の選択、Ctrl／Shiftクリック、空拍からのドラッグ、表示範囲とコピー内容を比較。押下中・解放直後の描画、同じ小節のTriggerとの対照、保存イベント・配送時刻・Undoを確認する。[Scriptの修飾入力](../../legacy/windows/docs/analysis/original-gui/seg-14-script-modifier-gestures.md) · [Script選択の追記](../../legacy/windows/docs/analysis/original-gui/seg-14-script-selection-drag.md) · [コピー・移動の確定](../../legacy/windows/docs/analysis/original-gui/seg-14-ole-tracked-copy-move.md)
- **WGUI-16-03 条件付きEnterと親・子のコード。** TriggerとEnterを固定し、親／子のコードを1 Grid前・同時・1 Grid後・次の拍に置く。先頭コードと無条件の対照を取り、共有Chord・Align、保存時の拍頭への位置、初回Variationと出力を一緒に確認する。[コード変更位置](../../legacy/windows/docs/analysis/original-gui/seg-14-trigger-enter-chord-positions.md) · [親のChordの追記](../../legacy/windows/docs/analysis/original-gui/seg-14-trigger-parent-chord.md) · [Variation Enterの追記](../../legacy/windows/docs/analysis/original-gui/seg-14-trigger-variation-enter.md)
- **WGUI-16-04 Parameterの対象探索。** DMOの候補が消える条件、ToolGraph上の位置とStage、未設定・設定済み対象の保存、Enable Playの別起動直後の表示と実出力を比較する。Mac側で対応するAudioPath／ToolGraphの対象と効果の出力を同じ音源で確かめる。[対象探索](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-targets.md) · [ToolGraphの追記](../../legacy/windows/docs/analysis/original-gui/ui-12-toolgraph-editing.md)
- **WGUI-16-05 Parameter曲線の操作と境界。** Ctrl／Shiftの選択・複製、曲線本体と右上ハンドル、解放直前の描画と取消し、Use Clocktimeの切替で保存値が同じ場合の出力境界を照合する。複数選択と1操作分の履歴、別起動の時刻・値を確認する。[修飾キーとドラッグ](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-modifier-gestures.md) · [発音境界と表示](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-boundary-gestures.md) · [Parameter Controlの追記](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control-followup.md)
- **WGUI-16-06 Parameter曲線の初期値と評価順。** Start From Current、Linear／Sineの単独・重なり、異なる先行値、同時開始・同時終了の保存順、Enable Playを対照にする。曲線データ、実時刻の出力と残響、別起動の状態を照合する。[Start From Current](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-start-current.md) · [曲線順と発音](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-curve-order.md)

### WGUI-17 統合受入

- **WGUI-17-01 資料監査と候補の通し確認。** 2,785パスの来歴、2,680図の本文・ケース・結果への対応、更新本文と台帳の扱いを確認する。第4節の専用ビルド先に固定JUCEから新規構成した同じReleaseで、通常／狭幅の共通画面とフォーカス、2文書の編集・Undo・保存・別起動、境界再生とCC Reset、Wave／DLS、内蔵Pattern・外部Styleと変奏、欠落・競合からの復旧を通す。前回のS1〜S6のうち変更が波及する導線を対応する入力で照合し、保存物・SMF・範囲WAV・Core Audio callbackで受入を判断する。ケースごとのキー・境界・選択の細部は記録へ紐付け、再現可能な候補と残る差・追試条件をまとめる。[前回の統合受入](../development/wgui-06-01-2026-11-20.md) · [先行S1〜S6の監査](../development/ui-fidelity-uif-09-09-2026-11-19.md)

## 4. 1ケースの進め方

### ビルド・作業用コピー・保管先

RTL9210B-CGを日常のビルドと検証に使い、CT2000X8に完了済みの大容量資料を保管する。ローカルのチェックアウトはソースの編集と、受入結果を引く起点に使う。[外部ディスクの開発手順](../development/external-storage.md)

| 用途 | 保存先と運用 |
| --- | --- |
| 通常のRelease | `/Volumes/RTL9210B-CG/directmusic-producer-clone/build/macos-release/` を同じチェックアウトのケース間で再利用する。別のチェックアウトや異なるビルド条件には専用のディレクトリを使う。 |
| ケース別の作業領域 | `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/wgui-9ceedcdd/<ケースID>/` に、Projectと参照素材の作業コピー、候補アプリ、診断用コピー、試験用設定、固定コミットから展開したWindows資料、画像・WAV・SMFの採取先を置く。再試験や録り直しもここで行う。別起動の検証には同じ試験用設定を使う。 |
| WGUI-17-01の統合受入 | RTL9210B-CGの `build/WGUI-17-01-release/` に固定JUCEから新規構成する。そこが使用済みなら別の空ディレクトリを使う。通し試験に使うReleaseアプリ一式をWGUI-17-01の作業領域に複製し、実行ファイルのSHA-256を記録する。 |
| 作業ツリーと受入資料 | ソース、Git、JUCE submoduleはローカルのチェックアウトで扱う。判定と再現に使った比較入力・保存物・スクリーンショット・WAV／SMF・ログ・ハッシュは `local/evidence/wgui-9ceedcdd/<ケースID>/` から参照できるようにする。WGUI-06-01の回帰用入力・基準出力とWGUI-07-01の本文・図索引はローカルから使う。 |
| 長期保管 | `/Volumes/CT2000X8/directmusic-producer-clone/archive/<日付>/` に旧UIF資料・旧ビルドと、受入後に保管へ回す資料・候補を置く。保管済みの旧候補や素材は必要なものをケース別の作業領域へ複製して使う。[保存単位と復元方法](../development/external-storage.md#ct2000x8の保管資料を参照する) |

**着手・再開時。** 出力先の実体または最も近い既存の親が目的のディスクにあることと、書込み権限を確認する。`df -h` で確認した空き容量を、ビルド・候補コピー・収録はRTL9210B-CG、受入資料の採用分はローカル、保管の予定分はCT2000X8と、それぞれに必要な量に照らし合わせる。進行中のケースは採取済みの証拠に対応する候補・作業コピー・ビルド先を引き継ぐ。既存の `CMakeCache.txt` がある場合は `CMAKE_HOME_DIRECTORY` が現在のチェックアウトのルートを指していることを確認する。別のチェックアウトを指す場合やビルド先を切り替える場合は、移行先で改めて構成し、コンパイルとCTestにもそのパスを指定する。増分ビルドの前に、再試験に必要な修正前のアプリ一式を作業領域に複製し、パスと実行ファイルのSHA-256を記録する。Projectは素材を含めて相対参照が保たれる形でコピーし、絶対参照がある場合は作業コピーで参照先を確認する。[構成と実行のコマンド](../development/external-storage.md#rtl9210b-cgでビルドする)

**外部ディスクを使えないとき。** RTL9210B-CGを使えずローカルに空きがある場合は、`build/wgui-9ceedcdd/macos-release/` と `local/scratch/wgui-9ceedcdd/<ケースID>/` で進める。統合受入のローカル代替先は `build/wgui-9ceedcdd/WGUI-17-01-release/` などの新しい空ディレクトリ。ローカルの容量が足りない場合やCT2000X8の保管資料を読めない場合は、手元の資料と固定コミットでできる比較を進める。容量や保管資料に依存する検証には必要な素材と追試条件を残す。代替先を使った場合は、実施記録に実際のパスと切り替えた理由を記す。

**受入・引継ぎ時。** RTL9210B-CGで採取した資料から判定に使った分を選び、候補のパスとハッシュ、入力、設定、結果をケースの `local/evidence/` 配下で対応づける。固定コミットから再取得できるWindows本文・図は、元のGitパス・版・ハッシュを索引に記録し、展開物は作業領域で使う。録り直しや採用対象外の収録も作業領域で扱う。

- 各ケースの受入時に、次のケースやWGUI-17-01で再利用する候補・入力・基準出力と、保留の追試に必要な資料を実施記録に記す。図索引、ハッシュ、検証結果、再現手順、判定に必要な代表証拠と、次の比較・統合受入で使う入力・基準出力の実体はローカルに残す。進行中の作業コピーと直近の比較に必要な候補アプリはRTL9210B-CGで引き継ぐ。
- 完了ケースの大容量の収録一式、旧候補、過去のビルドはCT2000X8への保管候補とする。採用した大容量証拠を置く際は、RTL9210B-CGからCT2000X8へ直接コピーし、照合済みの保管先にケースの `local/evidence/` からリンクできる。Projectは参照素材と一緒に、候補はアプリ一式で扱う。コピーのSHA-256とリンク先を照合してから参照を切り替える。記録から参照する元パスにはリンクを残し、実施記録にある採取時のパスとハッシュを保つ。元パス・保管先・照合結果は `local/external-storage/` の移動一覧に記録する。CT2000X8を使えない場合は元の場所で資料を保持し、保管を引継ぎ事項に残す。
- WGUI-17-01の着手前に、通し試験へ持ち込む候補・入力・基準出力を一覧にし、参照先とハッシュを確認する。保管済みのProjectや素材は必要な一式をRTL9210B-CGの専用領域へコピーして使う。受入後は、最終候補のアプリ一式、固定JUCEと構成の記録、ソース入力のハッシュ、Gitから再取得できないビルド入力の控え、再現用の入出力・設定をCT2000X8へまとめる。保管先でケース記録のハッシュと照合し、ローカルの記録から保管先を引けるようにする。
- 統合受入の保管一式はCT2000X8の `archive/<日付>/wgui-9ceedcdd/<ケースID>/` に置く。候補、ソース、入力、設定、証拠の対応と保管先での照合結果をローカルのケース記録からたどれるようにする。再試験時は必要な一式をRTL9210B-CGに復元し、記録のパスとハッシュを照合する。別の作業ルートでビルドする場合は、新しいビルド先に構成する。ケース完了時に作業領域を見直し、次に使う資料とCT2000X8に保管した資料を確認してから、再生成できる中間物を整理対象にできる。

### 比較から受入まで

1. `git status`、進捗表、直近の実施記録を読み、進行中または最初に実施できる未着手ケースを選ぶ。節内の番号順を起点に、共有の参照・時間・和声の変更は先行ケースの結果を使う。真に依存する項目が残った場合は理由と追試条件を記録し、独立した項目を進める。
2. 原版の本文とケースの担当図を目視し、図ID、Gitの版、操作前／捕捉中／確定後、根拠の種類を記録する。Mac Releaseの同条件を作り、修正前の図・操作・保存値を採る。既存結果で成立する場合はその根拠で受け入れ、差があれば該当の描画、入力、文書モデル、形式、再生経路に絞って修正する。
3. 通常の操作入口で必要な正例・対照・取消し、狭幅、複数文書、保存・Undo／Redo・別起動を確認する。編集は対象イベントと対象外データ、表示は文書内容の保持、演奏は時間と発音元を確認する。構成、コンパイル、CTest、Release GUI、保存物、Core Audio callback、WAV／SMF、音響録音・聴取、物理MIDIの実施状況を個別に報告する。
4. `docs/development/wgui-<番号>-<日付>.md` に、比較条件、図ID、O／D／L／I、修正前後、受入と追試条件を記す。使用したビルド先、実際に起動した候補のパスとハッシュ、作業コピーと検証資料の参照先を残す。進捗表の当該行を更新し、次のケースを明記する。

途中で引き継ぐ場合は、進行中の行に採取済みの証拠と残る検証を記す。再開時は作業ツリーの差分、ケース別の証拠、直前の受入記録を確認し、実装済みの変更と検証済みの結果を区別する。既存の証拠は採取時の候補・入力に結び付け、今回の変更が影響する操作を現在の候補で確認する。

## 5. 進捗

| ケース | 状態 | 内容 |
| --- | --- | --- |
| WGUI-07-01 | 比較基準を採取済み | 2,785パス、追加図2,680点の索引、原版17図と1280／900 ptのMac Release、保存・別起動、Core Audio callback、SMF・範囲WAV、CTest 148件。[実施記録](../development/wgui-07-01-2026-11-20.md) |
| WGUI-08-01 | 修正して受入 | 原版40図、両メニューの7状態、Import、保存先と履歴、900 ptと別起動、CTest 148件。標準メニューの物理キー操作は追試。[実施記録](../development/wgui-08-01-2026-11-20.md) |
| WGUI-08-02 | 修正して受入 | 原版の追加43図と継承7図、枠・角の移動、上下辺、552 ptの配置履歴、900×768 ptと浮動位置の別起動、CTest 148件。[実施記録](../development/wgui-08-02-2026-11-20.md) |
| WGUI-08-03 | 修正して受入 | 担当6図と補足6図、矢印・Enter、左右固定と浮動、2文書とProperties・次回Primary、演奏SMF、保存・別起動、CTest 148件。[実施記録](../development/wgui-08-03-2026-11-20.md) |
| WGUI-09-01 | 修正して受入 | 3つの作成入口、複数種別と同名、Lengthの各境界と取消し、SGP 6本、別起動して上限・ゼロ長の開閉、CTest 148件。[実施記録](../development/wgui-09-01-2026-11-20.md) |
| WGUI-09-02 | 修正して受入 | ファイル行と論理行の改名、競合・同名、保存順、GUIDとファイル識別子、別起動、演奏SMFと範囲WAV、CTest 149件。[実施記録](../development/wgui-09-02-2026-11-20.md) |
| WGUI-09-03 | 修正して受入 | 新規パスへ別名保存、元文書と参照の保持、同じGUIDの開く順序、閉鎖の5ボタンと再試行、別起動と演奏、CTest 150件。[実施記録](../development/wgui-09-03-2026-11-20.md) |
| WGUI-09-04 | 修正して受入 | 原版21図、既存ファイルへの上書きと取消し、未読込／開いているC、ファイルGUIDと旧参照、失敗からの再試行、別起動・再演奏、CTest 151件。[実施記録](../development/wgui-09-04-2026-11-20.md) |
| WGUI-09-05 | 修正して受入 | 原版34図、同一フォルダー改名、欠落取消しとEmpty保存、外部復旧、候補の競合、別起動・SMF／WAV、CTest 152件。[実施記録](../development/wgui-09-05-2026-11-20.md) |
| WGUI-09-06 | 修正して受入 | 原版24図、同名競合、参照用Projectの閉鎖と再読込、別起動とファイル識別子の修復、Core Audio・SMF・WAV、S2回帰、CTest 153件。参照用Projectは読み取り専用。[実施記録](../development/wgui-09-06-2026-11-20.md) |
| WGUI-10-01 | 修正して受入 | 追加53図と継承8図、1280／946／900／531 pt、スクロールとズーム上下限、位置線と両ルーラー、子窓切替・別起動、S2回帰、CTest 153件。[実施記録](../development/wgui-10-01-2026-11-20.md) |
| WGUI-10-02 | 修正して受入 | 原版22図、通常Releaseと同じ外寸のアプリ内100%／125%、Treeと固定の名列、スクロール、Boundaryの見切れとUndo／Redo、別起動、S2回帰、CTest 153件。[実施記録](../development/wgui-10-02-2026-11-20.md) |
| WGUI-10-03 | 修正して受入 | 追加37図と継承6図、10トラックの行順、SequenceとMarkerのグループ変更、縦位置と鍵盤の別起動、SGP・Undo／Redo、S2回帰、CTest 153件。Hybrid Notationは差として記録。[実施記録](../development/wgui-10-03-2026-11-20.md) |
| WGUI-10-04 | 修正して受入 | 追加87図と継承26図、薄い拍子の選択順、第19小節の挿入・Undo／Redo、Group 1〜3の参照、別起動・Core Audio・SMF／WAV、S2回帰、CTest 153件。Group 3の原版の開始tick差と設計値の相互読込は追試。[実施記録](../development/wgui-10-04-2026-11-20.md) |
| WGUI-10-05 | 修正して受入 | 追加59図と継承26図、Tempo欄の境界・精度、同じtickの2件、拍子移動とAB／BA順、狭幅・別起動、Core Audio・SMF／WAV、S2回帰、CTest 153件。表示のみの操作では保存精度を保持した。[実施記録](../development/wgui-10-05-2026-11-20.md) |
| WGUI-11-01 | 修正して受入 | 追加48図と継承30図、Grid／Noneの本体・伸縮・音高、所属拍のTab・Esc・Undo／Redo、狭幅・別起動、Core Audio・SMF／WAV、S2回帰、CTest 153件。原版の捕捉と確定条件は追試。[実施記録](../development/wgui-11-01-2026-11-20.md) |
| WGUI-11-02 | 修正して受入 | 原版56図、4方式の挿入・移動、先頭と鍵盤／縦バー上の取消し、横スクロールと伸縮、狭幅・別起動、Core Audio・SMF／WAV、S2回帰、CTest 153件。右端の原版捕捉は追試。[実施記録](../development/wgui-11-02-2026-11-20.md) |
| WGUI-11-03 | 修正して受入 | 原版28図、赤いノートとCCの確定前の枠・端点値、境界とEsc、狭幅・別起動、SGP・Core Audio・SMF／WAV、S2回帰、CTest 153件。原版の端での捕捉条件と物理保持は追試。[実施記録](../development/wgui-11-03-2026-11-20.md) |
| WGUI-11-04 | 修正して受入 | 原版55図、3つの適用範囲、Offset／Limit Range、Strength 101・33・0、通常幅・狭幅・別起動、SGP・Core Audio・SMF／WAV、S2回帰、CTest 153件。異なる拍子・グループでの原版比較は追試。[実施記録](../development/wgui-11-04-2026-11-20.md) |
| WGUI-11-05 | 修正して受入 | 追加55図・継承34図、枠内ドラッグ、値域・途中値のUndo、レーン内の複数選択・反転・削除、保存済み高さと開閉、狭幅・別起動、SGP・Core Audio・SMF／WAV、S2回帰、CTest 153件。個別高さの入口と物理入力は追試。[実施記録](../development/wgui-11-05-2026-11-20.md) |
| WGUI-11-06 | 修正して受入 | 追加59図・継承16図、4/4⇄6/8の矩形とルーラー、Group 1→2の同一・別文書、Overwriteの両端、狭幅・Undo／Redo・別起動、SGP・Core Audio・SMF／WAV、S2回帰、CTest 153件。原版のルーラーOverwrite・Segment終端と別起動時のClipboardは追試。[実施記録](../development/wgui-11-06-2026-11-20.md) |
| WGUI-11-07 | 修正して受入 | 追加45図・継承27図、Marker 2本の順序と下段Paste、Marker＋SequenceのPChannel、1小節／半小節の消去端、Properties・狭幅・Undo／Redo・別起動、SGP・Core Audio・SMF／WAV、S2回帰、CTest 153件。変更拍子と複数Partの原版照合は追試。[実施記録](../development/wgui-11-07-2026-11-20.md) |
| WGUI-12-01 | 修正して受入 | 追加36図・継承32図、ルーラーと逆順端点の確定・再表示、同一点・Reset・Repeat 0、狭幅・Undo／Redo・7文書の別起動、SGP・Core Audio・演奏SMF／WAV、S2回帰、CTest 153件。Grid内と拍子境界の原版保存は追試。[実施記録](../development/wgui-12-01-2026-11-20.md) |
| WGUI-12-02 | 修正して受入 | 追加29図・継承24図、前面と背面の位置、閉じた文書の再生、両開始順、枠だけの停止、Barline予約と取消し、狭幅・別起動、SGP・Core Audio・演奏SMF／WAV、S2回帰、CTest 153件。原版の枠停止が成立しなかった初回は追試。[実施記録](../development/wgui-12-02-2026-11-20.md) |
| WGUI-12-03 | 修正して受入 | 追加38図、持続音・Reset期間内外・直接切替と停止、再有効化、狭幅・Undo／Redo・別起動、SGP・Core Audio・演奏SMF／WAV、S2のExpression差、CTest 153件。原版の期限ちょうどとOcarinaでのRMSは追試。[実施記録](../development/wgui-12-03-2026-11-20.md) |
| WGUI-12-04 | 修正して受入 | 追加40図、2回の折り返し、Instantの始点・途中・終点の前後、Enable Reset、縦線の表示と選択、Expressionの移動・Undo／Redo・狭幅・別起動、SGP・Core Audio・演奏SMF／WAV、S2回帰、CTest 153件。時計時刻と終点1 tick手前は次ケースへ。[実施記録](../development/wgui-12-04-2026-11-20.md) |
| WGUI-12-05 | 修正して受入 | 追加29図、Clocktimeの長さ・ループ・3トラックのFlags、設計値とSGP、通常・狭幅、取消し・Undo／Redo・別起動、終点前／同時／後と1 ms延長、Core Audio・演奏SMF／WAV、S2回帰、CTest 153件。フラグのない原版C-Base／R-Baseの無音は追試。[実施記録](../development/wgui-12-05-2026-11-20.md) |
| WGUI-12-06 | 既存実装で受入 | 継承30図、4／5小節と時計長8秒、全区間・部分・Infinite、初回ピックアップと末尾の発音、通常・狭幅、取消し・Undo／Redo・別起動、SGP・演奏SMF／WAV・Core Audio、S2回帰、CTest 153件。Transitionと内蔵Patternは後続で照合。[実施記録](../development/wgui-12-06-2026-11-20.md) |
| WGUI-12-07 | 修正して受入 | 追加29図・継承32図、上段Markerと通過後のBeat、下段Enter、3種のAlign、既定と明示のTiming・ピックアップ、通常・狭幅・SGP・取消し・Undo／Redo・別起動、Core Audio・演奏SMF／WAV、S2回帰、CTest 153件。原版未観測の代替境界と併用条件は追試。[実施記録](../development/wgui-12-07-2026-11-20.md) |
| WGUI-13-01 | 既存実装で受入 | 追加16図・継承37図、2方式×4段階のReleaseと短長5音、Regionの表示と保存種別、通常・狭幅・取消し・Undo／Redo・別起動、DLP／SGP・Core Audio・SMF／WAV、S2回帰、CTest 153件。Windowsと同一素材での終端成分の検出時刻は追試。[実施記録](../development/wgui-13-01-2026-11-20.md) |
| WGUI-13-02 | 修正して受入 | 追加38図・継承27図、Treeの両起点、表示中・非表示の重なり、複数Variation、Layer／PChannel、対象外・取消し・Undo／Redo、狭幅・別起動・SGP、Core Audio・SMF／WAV、S2回帰、CTest 153件。押下中の表示と原版の短い保持時間の条件は追試。[実施記録](../development/wgui-13-02-2026-11-20.md) |
| WGUI-13-03 | 根拠付きの近似 | 追加20図・継承30図。第5小節のCow／無音／Alarm、6.9秒付近の第6小節、発音済みPCMの継続、折り返し、1280／900 pt・Undo／Redo・別起動、SGP・Core Audio・SMF／WAV、S2回帰、CTest 153件。原版の準備処理と一部の第4〜6小節の発音差は追試。[実施記録](../development/wgui-13-03-2026-11-20.md) |
| WGUI-14-01 | 根拠付きの近似 | 追加97図・継承40図、表示別Note Color、解除から独立までの選択とGUID、PChannel・候補選択、Fixed 3方式と自動／手動音域、通常・狭幅・Undo／Redo・別起動、SGP・Core Audio・SMF／WAV、S2回帰、CTest 153件。Scaleの符号化と手動音域での出力差は追試。[実施記録](../development/wgui-14-01-2026-11-20.md) |
| WGUI-14-02 | 根拠付きの近似 | 追加75図・継承38図、原版形式のPBend、Variation表示・所属・別起動、同一／別PChannelとMute／Solo、通常・狭幅・Undo／Redo、SGP・Core Audio・SMF／WAV、S2回帰、CTest 153件。未操作の初回Variationと曲線イベントの密度は追試。[実施記録](../development/wgui-14-02-2026-11-20.md) |
| WGUI-14-03 | 根拠付きの近似 | 追加108図、行とセルのCtrl／Shift選択、ドラッグ、行数警告、無効行の貼り付けとEnable、通常・狭幅・Undo／Redo・別起動、SGP・Core Audio・SMF／WAV、S2回帰、CTest 153件。物理キーでのショートカットとドラッグ経路は追試。[実施記録](../development/wgui-14-03-2026-11-20.md) |
| WGUI-14-04 | 根拠付きの近似 | 追加50図、コピー元閉鎖後の貼り付け、行数警告、IMA／DirectMusicの混在と形式切替、通常・狭幅・Undo／Redo・別起動、SGP・Core Audio・SMF／WAV、S2回帰、CTest 153件。IMA個別ビットと原版の無効行の形式切替は追試。[実施記録](../development/wgui-14-04-2026-11-20.md) |
| WGUI-14-05 | 根拠付きの近似 | 追加32図、Partの前後1小節と5音の入力、6→7小節、Quick Response／After Prepareと自然終了、通常・狭幅・取消し・Undo／Redo・別起動、SGP／SGT・Core Audio・SMF／WAV、Sequence対照、S2回帰、CTest 153件。外部ホストとループ・切替中の末尾は追試。[実施記録](../development/wgui-14-05-2026-11-20.md) |
| WGUI-15-01 | 根拠付きの近似 | 追加90図・継承22図、4候補の順次試聴、禁止した第3転回の重ね試聴、Level 3のマスクと内蔵Patternの21音、1280／900 pt・取消し・Undo／Redo・別起動、SGP・Core Audio・SMF／WAV、S2回帰、CTest 153件。原版の遅延・音色、他のコード形状のマスク、外部Styleは追試。[実施記録](../development/wgui-15-01-2026-11-20.md) |
| WGUI-15-02 | 根拠付きの近似 | 追加71図・継承33図、端子の追加・付け替えと仮線、重複・左向き・空白の取消し、重みと拍数による分岐。1280／900 pt・保存・Undo／Redo・別起動、Core Audio・SMF／WAV、S2回帰、CTest 153件。原版の乱数列、仮線の条件、物理入力は追試。[実施記録](../development/wgui-15-02-2026-11-20.md) |
| WGUI-15-03 | 根拠付きの近似 | 追加155図、Keep Constantの音高対照、Chord Level編集とノート固定対照、外部StyleのLow／Highと転回許可。1280／900 pt、保存・Undo／Redo・別起動、SGP／STP、Core Audio・SMF／WAV 5演奏、範囲WAV 21条件、S2回帰、CTest 153件。別のコード形状・広い音域・Noteごとの上書きは追試。[実施記録](../development/wgui-15-03-2026-11-20.md) |
| WGUI-15-04 | 根拠付きの近似 | 追加155図。Functionsのコード境界、条件ビット編集、表示0と手動試聴、複合条件の順序・Reset、Root／Type／Dest。1280／900 pt、保存・Undo／Redo・別起動、Core Audio・演奏SMF 5件・演奏WAV 3件、範囲WAV 26条件、S2回帰、逐次CTest 153件。原版の赤表示の時点、乱数列、Rootの綴り、表からの直接保存は追試。[実施記録](../development/wgui-15-04-2026-11-20.md) |
| WGUI-15-05 | 根拠付きの近似 | 追加142図・継承35図。Repeat 0の再試聴、3方式×Resetの有限ループ6条件、冷起動・単独表示と復帰・同一プロセス再読込。1280／900 pt、保存・Undo／Redo、Core Audio・SMF／WAV、S2回帰、CTest 153件。原版の乱数列、折り返し直後の表示、ループと他の選択条件の併用は追試。[受入記録](../development/wgui-15-05-2026-11-21.md) |
| WGUI-15-06 | 根拠付きの近似 | 追加131図・継承29図。先行試聴・Part見出し・Variation Choices・表示復帰・ルーラー／空きロール、内蔵／外部3組、前面とTransport、単独試聴の折返しと小節停止。1280／900 pt、保存・Undo／Redo・別起動、Core Audio・SMF／WAV、S2回帰、CTest 153件。原版の表示時点・停止境界と未取得の先行操作条件は追試。[実施記録](../development/wgui-15-06-2026-11-21.md) |
| WGUI-15-07 | 根拠付きの近似 | 追加75図・継承36図。32-bit上限、打鍵／貼り付け、警告と取消し、Enable、同値OKと値変更の演奏差。1280／900 pt、`psrd`・Undo／Redo・別起動と同一PID再読込、Core Audio・SMF／WAV、S2とS4回帰、CTest 153件。未適用時の乱数初期化は追試。[実施記録](../development/wgui-15-07-2026-11-21.md) |
| WGUI-15-08 | 根拠付きの近似 | 追加99図・継承36図。Seed 1／777、複数Style・有限ループと等長の直線、V／IV＋Vの内蔵・外部8組。1280／900 pt、参照とSeedの入口、保存・取消し・Undo／Redo・別起動、SGP・Core Audio・SMF／WAV、S2・S4回帰、CTest 153件。別のループ構成と外部Band初期化は追試。[実施記録](../development/wgui-15-08-2026-11-21.md) |
| WGUI-16-01 | 根拠付きの近似 | 追加59図・継承27図。単独／Shift範囲の移動、同tick置換／1 tick差、Clipboard、Sequence・無効な解放、1280／900 pt・Undo／Redo・別起動、SGP 19本、Core Audio・SMF／WAV、S2回帰、CTest 153件。物理Optionドラッグと原版のSequence経路は追試。[実施記録](../development/wgui-16-01-2026-11-21.md) |
| WGUI-16-02 | 根拠付きの近似 | 追加46図・継承24図（共有12図を含む）。Commandで表示中の項目、Shiftで空拍と同一拍の全件、範囲移動、同tick置換／1 tick差、Trigger対照。1280／900 pt、Undo／Redo・別起動、SGP 17本、Script配送5件、Core Audio・SMF／WAV、S2回帰、CTest 153件。押下中の描画と物理修飾ドラッグは追試。[実施記録](../development/wgui-16-02-2026-11-21.md) |
| WGUI-16-03 | 根拠付きの近似 | 追加39図・継承48図。条件付きEnterと共有Chordを19条件で照合。5,376 tickの開始、次拍での変化、拍頭へのSGP保存、1280／900 pt・Undo／Redo・別起動、Core Audio・SMF／WAV、S2回帰、CTest 154件。先行の原版SGP間のMusic Value差などは追試。[実施記録](../development/wgui-16-03-2026-11-21.md) |
| WGUI-16-04 | 根拠付きの近似 | 追加25図・継承42図。Stage別の候補と欠落、保存・Undo／Redo・別起動、Enable Playの再読込とEcho 6テイク、Tool 2経路のCore Audio・SMF／WAV、S2回帰、CTest 154件。原版の試験ToolとInGain曲線の演奏は追試。[実施記録](../development/wgui-16-04-2026-11-21.md) |
| WGUI-16-05 | 根拠付きの近似 | 追加48図・継承38図。離れた選択と移動、端点・描画の確定と取消し、保存・Undo／Redo・別起動。Reference形式のClocktime境界3条件をCore Audioと範囲WAVで照合し、Music GUIDとS2の回帰を確認。CTest 154件。修飾キー保持ドラッグと解放前表示は追試。[実施記録](../development/wgui-16-05-2026-11-21.md) |
| WGUI-16-06 | 根拠付きの近似 | 追加35図・継承38図。Start From Currentの混在・一括変更と先行値10／82、一定値と同時開始の保存順、Enable Playの別起動。1280／900 pt、保存・取消し・Undo／Redo、Core Audio収録8条件・範囲WAV・S2とClocktime回帰、CTest 154件。[実施記録](../development/wgui-16-06-2026-11-21.md) |
| WGUI-17-01 | 統合受入 | 2,785パスと追加2,680図の来歴・担当ケースを照合。固定JUCEからのReleaseでCTest 154件、通常／狭幅のGUI、保存・Undo／Redo・別起動、境界と参照復旧、S1〜S6を確認した。候補と再現資料をCT2000X8に保管し、SHA-256を照合した。残差と追試条件は実施記録に引き継ぐ。[統合受入](../development/wgui-17-01-2026-11-21.md) · [保管の照合結果](../../local/evidence/wgui-9ceedcdd/WGUI-17-01/archive-verification.json) |

着手時に該当する範囲行を割って個別ケースを記録する。結果は「既存実装で受入」「修正して受入」「根拠付きの近似」「保留」「対象外」のいずれかと根拠を残す。統合受入では全対象をたどれ、代表導線が候補で成立し、編集・参照・保存・再生を壊す回帰が解消していることを確認する。保留は範囲・条件・影響と、次に測る操作を引き継ぐ。

## 6. macOS固有の追加

GeneralUser GS 2.0.3を既定の音源として同梱し、任意のSF2へ切り替える設定を追加した。今後、内蔵音で採取した既存の演奏資料とPCMを比較するときは、採取時の音源に合わせて `Producer PCM and built-in tones` を選ぶ。[SF2の実装と検証](../development/soundfont-2026-11-22.md)

VST3とAudio Unitのプラグイン音源をPChannelごとに割り当て、プロジェクトに音色設定を保存できるようにした。既存のGUI受入と区別してReleaseの動作、保存・別起動、WAVを照合した。[プラグイン音源の実装と検証](../development/plugin-instruments-2026-11-22.md)

無償のHALion Sonic 7とNovel Pianoを実機のVST3で調査した。3音色の状態呼び出し、2チャンネルの独立発音、MIDI CCと音色のパラメーター操作をプロトタイプで確認した。既存ReleaseのCore Audioで発音した。範囲WAVの読み込み待ち、MediaBayの全件取得と任意スロットへの読み込みは引き続き検証対象とする。[HALion Sonicのホスト接続試験](../development/halion-sonic-novel-piano-2026-11-24.md)

HALion 7体験版は、出力33バスを有効にした試験ReleaseでCore Audio再生を確認した。独立した試験ホストでは、Program TableをスロットのVST3パラメーターで切り替え、状態の保存・復元とA1/A2の独立発音を確認した。製品への出力互換対応、範囲WAVの準備待ちと複数MIDIポート配線は未実装。[HALion 7体験版のホスト接続試験](../development/halion-7-host-2026-11-24.md)

HALion 7の追加試験で、Program Table切り替え後の発音、保持音、音色固有のオートメーション、補助バスの個別PCMを照合した。処理とメッセージ配送を先行した試験Releaseで、GeneralUser GSと混在する範囲WAVの先頭欠けを解消した。[HALion 7の追加試験](../development/halion-7-followup-2026-11-24.md)

Sequence Partの音色名と右のBand操作を分離した。左右のクリック、DLS取消し、GM／DLS割当、保存・別起動、900 pt幅とCore AudioをReleaseで照合した。[音色ボタンの修正記録](../development/sequence-part-instrument-buttons-2026-11-22.md)
