# Timelineのキー配送とAppKit文書ホスト

2026-12-06。比較候補は `211254c0…`。横Timelineの入力面はAppKitのfirst responderになっていたが、`Actions` のキーコールバックは製品側とラスター側で異なる定義を使っていた。両方で同じ定義を使い、キー等価と通常のキー入力をフォーカス中のビューへ配送した。処理したキーはそこで消費する。シートとモーダルが有効な間は編集面に配送しない。[完了計画](../plans/macos-juce-rendering-retirement-completion-plan.md) · [キー配送](../../apps/desktop/src/appearance/AppKitEditorPointer_mac.mm)

独立方式で横・縦TimelineのReskia面、入力面、バーをAppKitの文書ビューへ直接取り付けた。コンテキストメニューは文書ビューを親とし、TreeからのWaveドラッグは作業領域の最前面と文書内の範囲から受け手を決める。配置位置はAppKitの画面座標から編集面へ変換する。横・縦とも編集中の文書モデルと既存の選択・編集処理を使う。[AppKit文書ホスト](../../apps/desktop/src/appearance/AppKitDocumentHost_mac.mm) · [座標変換](../../apps/desktop/src/appearance/NativeEditorCanvas.h) · [ドラッグ](../../apps/desktop/src/appearance/ReskiaDragImage.cpp)

## 独立方式の検証

- `Keyboard Proof.sgp` の英語2×で、右矢印が1,152→1,344 tick、Option＋左が1 tick戻った。ピッチ、Snap、I／O、Option＋Returnでの挿入、Command＋S、Undo／Redo、F11の表示切替を照合した。Undo後のSGPは入力と全バイト一致し、48 kHzで再生・停止した。作業コピーの診断値は `activeDocumentHasPeer=false`、`timelineAppKitKeyboardFocus=true` だった。
- `Vertical Integration.pro` の英語2×で、縦Timelineにpeerがない状態からTempoを挿入した。Undoで入力SGPに戻り、Redoで保存SGPと一致した。Wave子文書の前面化とControl＋Tabでの切替も確認した。ページ送り中は位置線の部分更新を観測し、48 kHzで非無音フレーム94,718、外部callback欠落とレンダー期限超過は各0件だった。
- `Layer Study.pro` の浮動TreeからChimeを横Timelineへ運び、Escで取消し、解放で配置した。Undo／Redo、保存、別起動まで確認した。保存SGPのSHA-256は先行の `65fe79ddcf30122c9d4a58749e78aaeff72f89180f4d71589114d5b465b7b6bd` と照合した。

外部作業領域のReleaseで全160件のCTestが通過し、候補のad hoc署名を確認した。作業記録はRTL9210B-CGの `scratch/juce-retirement-completion-keys.wQHGW23N/` にある。今回の記録は段階途中の候補に対応する。

## 共有方式と独立方式の照合

共有方式の編集用JUCEホストを撤去し、両方式でAppKitの作業領域と文書ホストを共用した。共有方式の移動・リサイズの制約と子窓の影の設定は引き継いだ。AppKitの前面順を表示・入力・ドロップに使う。署名済みZIPから展開したarm64候補の実行ファイルSHA-256は `07e5d70b09d567afe75502d4df3f76ae3d520a566a13f32705de8be890ce480a`、ZIPは `97f3afcac2e8de51504b239ec3ceec19aae77117b2a9ce86b3c72a2c8414ffaa`。

- 横Timelineでは両方式で `activeDocumentHasPeer=false`、`sharedEditorEmbeddedPeer=false`。右矢印1回で192 tick進み、Option＋左で1 tick戻った。音符挿入、Undo／Redo、保存、ズームを照合した。新規ファイルのモーダルで日本語テキストに左矢印で挿入し、Timelineの時刻が変化しないこと、Escで編集面へ復帰することを確認した。
- 共有方式の縦TimelineではTempo編集と保存、Undo／Redo、子文書の前面切替、別起動での48 kHz再生を確認した。Wave配置はEsc、Undo／Redo、保存と別起動を照合し、独立方式の保存SGPと全バイト一致した。
- CTestはReskia Releaseで160件、比較構成で159件が通過した。

共有方式の署名済み展開候補と操作記録は、CT2000X8の `archive/2026-12-06/juce-retirement-timeline-host.jgVbCGIu/` に保存した。同梱の `manifest.json` で296ファイルを照合した。

## 文書ホストの回帰とリンク監査

- 共有方式でLayer HostをWave文書の背後に置いて浮動Treeからドラッグすると、ドロップを拒否し入力SGPと全バイト一致した。Layer Hostを前面へ移した後は同じ位置に配置できた。Esc、UndoとRedo、保存後の別起動を確認した。先行の配置と保存SGPが一致した。候補は次項の展開候補と同じ。
- Containerは単独文書とSegment埋め込みから編集、削除、Undo、保存、参照aliasでの再演奏、別起動を確認した。Script Content内のContainerも保存して別起動した。Wave項目の浮動Propertiesでは時間欄の編集、Esc、Undo／Redo、別起動を確認した。
- 直接提示型に揃えた後の署名済み展開候補 `6f1220b71a0db411b029ff562c8b0b2041449e9cbdbdc2131a850c0e10294366` では、コンパイル単位238件中45件がJUCE GUI系ヘッダーを参照した。リンク入力とマップには `juce_graphics` 18件、`juce_gui_basics` 5件があり、未stripシンボルの該当行は5,691件。同梱Mach-O 2本にJUCE GUI系の動的依存は0件だった。監査ツールは静的リンク残存を検出して終了値1を返した。結果と生ログは作業領域の `peerless-linkage/` にある。[監査ツール](../../tools/audit-macos-desktop-rendering.py)

## 共用キー、ドラッグと編集部品の回帰

- `host-fallback.app.path` の候補でDLS Instrumentの入力欄、ボタン、ポップアップへのキー移動を確認した。同じ候補のToolGraphでは単独文書とSegment埋め込みの両方から編集し、保存・別起動・再演奏を確認した。日本語入力ソースに切り替え、名前欄の「あこ」の変換前表示とEsc取消し、入力ソースの復元を確認した。記録は `dls-proof/shared-en2/` と `toolgraph-proof/root-and-embedded/` にある。
- 共通のAppKitキー型をコマンド、Properties、ツールバーに渡す。 `key-stroke.app.path` の候補で英語2×の共有／独立Timelineのキーボード編集を再試験した。Settingsのショートカット一覧では矢印、Page Down、Home／End、列メニューとEscを確認した。記録は `key-stroke-shared/`、`key-stroke-independent/`、`settings-proof/shortcuts-en2-keys/` にある。
- `tree-drop.app.path` の候補では、Project Tree、Workspaceと横・縦Timelineが製品のドロップイベントを受け取る。共有方式の浮動Treeで文書の重なり、取消し、配置、Undo／Redo、保存・別起動を再試験した。保存SGPは先行と一致した。記録は `wave-proof/wave-reskia-shared-independent-drop/` にある。
- `table-layout.app.path` の候補で、共有方式の縦Timelineを再生しながらスクロール24回とズーム14回がすべて画面に反映した。Core Audio 48 kHzで1周して自然終了し、非無音1,117,907フレーム、外部callback欠落、ルーティング欠落、レンダー期限超過は各0件だった。集計は `vertical-timing/vertical-flow.summary.json` にある。表とメニュー整理後の `menu-core.app.path` の候補で、AudioPathの表のHome／Endとホイール、バス選択をEscで閉じた後のフォーカス、Tab移動を確認した。
- `pcm-controls.app.path` の候補で、Waveから6,000フレームをCutし、Undo／Redo、末尾へのPaste、DLS内Waveの3,000フレーム目へのPasteをボタンから確認した。保存したWaveは48,000フレーム、DLS内Waveは30,000フレームで、PCMの独立照合の不一致は0件だった。ループ端、DLS pool cueと隣のWave、Segmentの保存バイトも照合した。記録は `pcm-proof/shared-dls-root/` と `pcm-proof/independent-audit.json` にある。
- 別プロセスでも保存したDLSのWaveを開き、選択範囲の上限30,000フレームを確認した。記録は `pcm-proof/reopened-dls-root/` にある。

## Project Treeと横Timelineの再試験

Project Treeの選択、入力フォーカス、リネームと描画の状態をAppKitに集約した。英語2×の共有方式で、浮動Treeから重なった子文書へのドロップを試した。後面で拒否、前面で配置、Esc、Undo／Redoと保存を確認した。別プロセスでもChime配置を確認し、Layer Hostの保存SGPは先行候補と全バイト一致した。記録は `wave-proof/wave-reskia-tree-model-shared/` にある。

同じ変更のarm64 ReleaseではCTest 160件が成功した。展開候補の実行ファイルSHA-256は `a76fe9d6d53f9c9ed204d4b0aa2c14827abe2d7a0032fb8700d45d04c0ad8dfa`。構成からの再リンクと署名済み実行ファイルのコード領域が一致した。GUI系ヘッダーを参照した単位は238件中34件。リンク入力とマップは各23件、未stripシンボルの該当行は5,508件。同梱Mach-O 2本にJUCE GUI系の動的依存は0件だった。監査の結果は `audit-tree-model/summary.json` にある。

- 横Timelineの再生中にスクロール24回とズーム14回がすべて画面に反映した。位置線の部分更新とループ1周後の自然終了を確認した。Core Audio 48 kHzで非無音1,117,907フレーム、外部callback欠落・ルーティング欠落・レンダー期限超過は各0件。集計は `horizontal-timing/tree-model-horizontal.summary.json` にある。
- `Batch Study.pro` の横Timeline、共有方式からCtrl＋LでEdit Velocity、Ctrl＋QでQuantizeを開いた。Velocityは符号付きの値、Tab、Esc、85への一括変更、保存・Undo／Redo・別起動を確認した。Quantizeは分割候補のキーボード選択とマウス選択、取消し、分割2と強度33の確定、保存・Undo／Redo・値の別起動復元を確認した。記録は `note-batch-peerless/shared-velocity/` と `note-batch-peerless/shared-quantize-retry/` にある。
- Muteの折り畳みヘッダーから開いた「Add/Remove PChannels」でPChannel 17を確認し、Escで閉じた後のProjectとSegmentは入力と全バイト一致した。記録は `note-batch-peerless/shared-mute-channel/` にある。

署名済みZIP、リンク監査、横Timelineの計測、Waveドロップと音符一括編集の証拠をCT2000X8の `archive/2026-12-06/juce-retirement-peerless-tree.KtVTEGge/` に保存した。 `manifest.json` で261ファイルを照合した。

## AppKitの確認画面とWave項目のタブ

- `palette-geometry.app.path` の候補で浮動Output StatusからPChannel 5のMute、Soloと停止を確認した。48 kHzのDLSコールバックで監視欠落は0件だった。PChannel名は右クリックとF2から編集でき、Escでの取消しと確定後の `Left Keys` を別起動で確認した。キーイベントを注入したOption＋SpaceはSoloを解除できず、物理キーの確認は引き継ぐ。記録は `toolbar-proof/floating-en2-retry/` と `toolbar-proof/output-rename-en2-retry/` にある。
- `wave-tab-layout.app.path` の候補で、Wave Track文書と浮動Wave項目Propertiesの4タブをAppKitから操作した。文書のVariation ModeはNo Repeatを確定し、Undo／Redo、保存を確認した。浮動Propertiesでは参照をPulseに変更して保存し、別プロセスで同じ参照を確認した。記録は `wave-properties-proof/appkit-tabs-document/`、`appkit-tabs-edit/`、`appkit-tabs-reopened/` にある。
- `native-focus.app.path` の候補でVelocityを変更した直後に子文書を閉じ、Unsaved changesの取消しを選んだ。入力SGPは全バイト一致した。記録は `message-model-proof/unsaved-document/` にある。
- `headless-dialog-deps.app.path` の候補で既存の署名済みVST3フィクスチャを試験用の一意の場所へ配置した。Parameter Probeのアプリ汎用画面とEditor Probeの専用ビューを割当窓から開いて閉じ、割当窓への復帰とProjectファイルのバイト一致を確認した。フィクスチャを外部作業領域へ回収した。記録は `plugin-deps-proof/vst3-parameter-installed/` と `plugin-deps-proof/vst3-dedicated-installed/` にある。
- 新しい外部ビルド先で、環境変数から既存のReskia作業ツリーとarm64共有ライブラリを解決し、固定コミットでmacOS Releaseの構成と生成が成功した。異なるコミットの作業ツリーは構成時の検査で拒否した。今回の確認は依存解決と構成まで。記録は `reskia-pinned-configure.log` と `reskia-mismatched-revision.log` にある。[ビルド手順](building.md#依存取得構築試験)

## Timelineのキー型と実コンパイル依存

横・縦Timelineの編集とSequenceツールバーが、AppKit共通のキー情報を直接受け取る。英語2×の共有／独立で、右矢印で192 tick、Option＋左で1 tick、ズーム、入力、Undo／Redo、保存、新規ファイルの日本語テキスト入力とEsc復帰を照合した。縦TimelineではTempoの入力、Undo／Redo、保存と再生を確認した。記録は `stroke-shared/`、`stroke-independent/`、`stroke-score-vertical/` にある。

同じarm64 ReleaseのCTestは160件、比較構成は159件が成功した。署名済み展開候補のSHA-256は `76fa444b562573fed03346d8665c4d9099d6e72f5be92c646fadfa0e3a84b40f`。Ninjaに記録された実際のコンパイル依存を照合した。GUI系ヘッダーの参照は235単位中25単位、GUI系リンク入力とマップは各23件、未stripシンボルの該当行は5,401件、同梱Mach-O 2本のGUI系動的依存は0件。結果と生資料は `audit-timeline-native-key/` にある。

## 文書入力、デザイナーのドラッグとフォーカス

- `native-document-input.app.path` の共有方式で、前面のAppKit文書へWaveドロップを送り、後面への拒否、Esc、Undo／Redo、保存と別起動を照合した。ToolGraphの単独文書と埋め込みの両方で名前欄を編集し、日本語IMEの変換前の「あこ」とEsc取消し、保存・別起動と再生を確認した。記録は `wave-proof/wave-reskia-native-drop-shared/`、`native-drop-shared-reopened.driver.log`、`toolgraph-proof/document-input-owners/` にある。
- `appkit-designer-drag.app.path` でTool Paletteから有効な割当へのドロップ、範囲外とEsc、Undo／Redo、保存・別起動を確認した。`appkit-menus.app.path` ではAudioPathのEffect PaletteからWavesReverbを挿入し、取消しとUndo／Redo、エフェクト行内の並べ替えとその別起動を照合した。共有方式のダイアログは主窓に載るシートとしてAXを採取した。記録は `native-drag-toolgraph*.driver.log` と `designer-drag-proof/appkit-menus-*-en-audiopath*/` にある。
- `native-window-focus.app.path` でScript Sourceに未保存の編集を加え、F1でHelpを開き、Command＋Wで同じSourceへ戻ってから保存した。横Timelineのキー操作とメニュー・モーダルからの復帰、Wave項目のVariation Modeと別起動も確認した。記録は `focus-shared/`、`wave-properties-proof/direct-field-reopen/` と、先行作業領域の `script-source-tests/appkit-native-focus-direct/` にある。

共用コンテキストメニューがAppKitビューと画面座標を受け取り、浮動Propertiesのタブの選択・見出し・幅を描画部品から独立した状態に移した。共用表とToolGraph割当表ではAppKitのバーと入力面を使い、論理部品から別に作っていたバーと割当セルを取り除いた。署名済み展開候補 `0f47bcf82d5c0ad3b1ad43fb8e909f4ee1804cf66356e321dde01379b9021811` では、235単位中23単位がJUCE GUI系ヘッダーを参照する。リンク入力とマップは各23件、未stripシンボルの該当行は5,226件、同梱Mach-O 2本のGUI系動的依存は0件だった。Release 160件と比較構成159件のCTestが通過した。[タブの状態](../../apps/desktop/src/appearance/PropertyTabs.cpp) · [共用メニュー](../../apps/desktop/src/appearance/ClassicContextMenu.cpp) · [監査結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement-completion-keys.wQHGW23N/audit-appkit-property-tabs/summary.json>)

同じ展開候補でSegmentのTrack、Boundary、Segment、Info、Loopのタブを切り替え、Propertiesに埋め込みpeerがないことを確認した。DLS Instrumentの入力欄、ボタン、ポップアップをキーボードで操作した。Helpから「Pattern Editor and Part Displays」を開き、macOSの印刷パネルからPDFを保存し、入力Projectの全ファイルが一致した。Motifは名前欄まで確認した。長さダイアログを独立窓として探索する既存ドライバが停止したため、この回のMotifの保存と別起動は未確認。署名済みZIPと監査、通過した検証資料89ファイルをアーカイブへ保存し、SHA-256を照合した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-appkit-controls.PJbXE9Ma/>)

## Container Designerの直接表示

文書ホストで指定していたJUCEのLookAndFeelを取り除き、デザイナーの既定色と明示色をAppKitとReskia側の描画に渡した。Containerの一覧とファイル選択はAppKitのビューとウィンドウを直接使う。先行する `direct-container-list.app.path` で、単独・埋め込み・Script ContentのContainer、一覧の選択、ファイル選択の取消し、保存、別起動と48 kHzのalias試聴を確認した。ToolGraphの単独・埋め込みとAudioPathの表・バー・シートのキー操作も通過した。

`container-controls.app.path` ではContainer Designer本体が既存のAppKit入力部品とReskia描画を所有する。Ninjaの実コンパイル依存で `ObjectGraphEditor.cpp` のJUCE GUI系ヘッダーは0件。英語2×→1×→2×で名前欄を確認し、一覧の選択、ファイル選択の取消し、編集・Undo／Redo・保存、単独・埋め込みの別起動とalias試聴を再試験した。Script Contentも別起動で名前を復元した。Release 160件と比較構成159件のCTestが通過した。記録は `container-controls-deps.txt`、`container-proof/native-controls/`、`container-proof/native-controls-script/` にある。

`workspace-document-owner.app.path` で作業領域が文書の直接提示インターフェースを保持し、Container DesignerはAppKitの親ビューへ直接接続する。署名済み候補で共有子窓の重なり・最小化・復元・閉鎖、独立Timelineのキーボードとモーダルからの復帰、共有TimelineへのWaveドロップ・保存・別起動を確認した。Containerの単独・埋め込みからの編集履歴、保存と別起動も確認した。Release 160件と比較構成159件のCTestが通過した。検証ドライバと出力は `document-owner-mdi.driver.log`、`document-owner-keyboard/`、`wave-proof/wave-reskia-document-owner-drop/`、`container-proof/document-owner-container/` にある。グリップの追加リサイズ試験は移動量の検査で停止したため、ここでの受入には含めていない。

## Script Designerの直接表示

Script DesignerはAppKitのSource入力、ルーチン一覧、変数表とボタンを文書ビューへ直接配置する。Ninjaの実コンパイル依存で `ScriptEditor.cpp` のJUCE GUI系ヘッダーは0件。ReleaseのCTest 160件、比較構成の159件が通過した。[Script Designer](../../apps/desktop/src/editors/ScriptEditor.cpp)

共有の英語2×と独立の日本語1×で、ルーチン一覧からボタンへのTab、F1 Helpから未保存のSourceへの復帰、保存と別起動を確認した。日本語入力は未確定の「あこ」をEscで取り消し、入力ソースを試験前の状態へ戻した。独立の英語2×で、変数表のセル・列見出しのAX、クリックとControl＋E、変数変更の取消しと確定、メニュー・シート・Message Window・Help後のフォーカス、一覧の複数選択とControl＋Rを確認した。StartSceneで48 kHzのDLS発音を確認し、ルーティング欠落、外部callback欠落、レンダー期限超過は各0件だった。

署名済みZIPのSHA-256は `73ba74efd308410a4230886a8e1b2cab5649e42b0dd5e12a62a07d9ffcbe88f2`、展開バイナリは `8281bac71f501111fc82fd88a0f0499b04d6c5f1f8366f398c2a841f9ddf3b63`。同じバイナリの監査で、235単位中21単位がGUI系ヘッダーを参照する。GUI系のリンク入力とマップは各23件、未stripシンボルの該当行は4,964件、同梱Mach-O 2本のGUI系動的依存は0件だった。厳格監査の終了コードは1。ZIPと操作・監査資料264ファイルをCT2000X8のアーカイブで照合した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-script-document.p1C4wz2r/>)

## AudioPathとToolGraphの共用部品

`designer-control-state.app.path` は、AudioPathとToolGraphの名前欄、ボタン、通知の状態をAppKitに接続し、旧論理ボタンと通知ラベルを撤去した。ToolGraphでAppKitの区切りを二つ動かし、PChannel Groupのダイアログ、名前欄からボタンへのTab、単独・埋め込みの改名とUndo／Redo、保存・別起動、発音を確認した。AudioPathでは共有作業領域の信号経路表からAdd/Remove Busesを開き、取消し時のフォーカス復帰と表前後のTabを確認した。保存前後のプロジェクト一式は同じハッシュだった。ReleaseのCTest 160件と比較構成159件が通過した。記録は `toolgraph-proof/button-state-en/` と `audiopath-proof/button-state-en-audiopath/keyboard/` にある。[AppKitの共用ボタンと通知](../../apps/desktop/src/appearance/DesignerControls.h)

## AudioPath Designerの直接表示

AudioPathはAppKitの文書ビューに、信号経路表、列見出し、二方向のバー、区切り、Effect Paletteを直接配置する。列幅の配分とホイール移動量は先行の表・Viewportと同じ計算を共有する。Ninjaの実コンパイル依存で `AudioPathEditor.cpp` のJUCE GUI系ヘッダーは0件。ReleaseのCTest 160件と比較構成159件が通過した。[AudioPath Designer](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [列幅](../../apps/desktop/src/appearance/TableColumns.h) · [ホイール](../../apps/desktop/src/appearance/ViewportWheel.h)

共有子窓の信号経路表をキーボードで操作し、Busesシートを閉じた後に表へ戻った。PaletteのWavesReverb挿入、Escと範囲外への解放、Undo／Redo、Effects List内の並べ替えと保存・別起動を照合した。幅560 ptの試行ではバーの値が0→20→0と変わり、Effects Listの見出しとセルが共に20 pt動いて戻った。32行の素材では最終行まで移動して先頭へ戻った。横・縦の試行前後でAUPは一致した。

署名済みZIPのSHA-256は `8faaeb99eef56e277c3607f7e1989a578e63c9f30045e503af6060536b5f5951`、展開バイナリは `e180be5bf07381628d6c1d1ecc5fe70c41e4f61c85e423757bc605f1c808e994`。監査は235単位中20単位がGUI系ヘッダーを参照し、GUI系リンク入力とマップは各23件、未stripシンボルの該当行は4,901件、同梱Mach-O 2本のGUI系動的依存は0件だった。厳格監査の終了コードは1。ZIPと操作・監査資料193ファイルをCT2000X8で照合した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-audiopath-document.P81xaBnS/>)

## ToolGraph Designerの直接表示

ToolGraphのPChannel Group、Tool Palette、割当表、列見出し、区切り、PChannelのダイアログをAppKitの文書ビューに接続した。PChannel Groupと割当表の縦スクロール位置を共有する。Ninjaの実コンパイル依存で `ToolGraphEditor.cpp` のJUCE GUI系ヘッダーは0件。ReleaseのCTest 160件と比較構成159件が通過した。[ToolGraph Designer](../../apps/desktop/src/editors/ToolGraphEditor.cpp)

共有方式で単独・Segment埋め込みの名前編集、Undo／Redo、保存・別起動と再生を確認した。英語2×→1×→2×で表示、Tab、二つの区切り、PChannel Groupのダイアログの表示と取消しを照合し、日本語IMEの未確定入力をEscで取り消した。Move Tool Earlierで列順を変えて保存し、Undoで入力TGPと一致した。Primaryと単独AudioPathへの割当は保存先のRIFFを照合した。Tool Paletteからのドロップ、Escと範囲外解放、Undo／Redo、保存後の別起動も通過した。

署名済みZIPのSHA-256は `2dd7b7b78d8f2f9b41825edc1692de541e2b73cf170ae7675551e12d05edaa29`、展開バイナリは `b01cca47c35404ec0ac53ad0a4fe8c9a0efa770ad9c96272fd762d76f668d188`。監査は235単位中19単位がGUI系ヘッダーを参照し、GUI系リンク入力とマップは各23件、未stripシンボルの該当行は4,893件、同梱Mach-O 2本のGUI系動的依存は0件だった。厳格監査の終了コードは1。ZIPと操作・監査資料253ファイルをCT2000X8で照合した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-toolgraph-document.QxUk2Aa3/>)

## Band Designerの直接表示

BandのPChannel表、ミキサー、DLS Download Keys、ボタンをAppKitの文書とそのビューポートに載せた。列見出しはAudioPathと共用する。Ninjaの実コンパイル依存で `BandEditor.cpp` のJUCE GUI系ヘッダーは0件。ReleaseのCTest 160件と比較構成159件が通過した。[Band Designer](../../apps/desktop/src/editors/BandEditor.cpp) · [共用列見出し](../../apps/desktop/src/appearance/AppKitColumnHeader.h)

英語の単独BandでPCh#列を33→52 ptへ変更し、16行目までのスクロールと先頭への復帰、行メニューとPChannelダイアログの取消しを確認した。日本語の埋め込みBandでは、親Segmentとの整列後にDLS鍵盤までスクロールし、先頭行へ戻った。AppKitではビューポート外の行をAXから外すため、埋め込みのスクロール中はDLSラベルの移動を計測した。両ケースでPan 75とDLS Download Keys 60〜72、単独のVolume 107と埋め込みの71をUndo／Redo、保存、別起動後に確認した。保存BNP `da27aabefb681f169446d97ff4c93a77ed460d5a1d2e580fb8c2e2ec0f389caa` とSGP `16400447344c0761d190ac820db9ab7db65930dc249293097308f8f98f160c9b` は先行受入と全バイト一致した。別起動で親Segmentの48 kHz再生と停止を確認した。[先行Band受入](macos-juce-retirement-band-designer-2026-12-02.md)

署名済みZIPのSHA-256は `df9633c9f3895fff8973e5f88da6af12b482b4d2c17a08cdb433ce2270822961`、展開バイナリは `09563bf03fff444b13a2f3e351642434e81c2849013e58bcf4d0c1a92613fee1`。監査は235単位中18単位がGUI系ヘッダーを参照し、GUI系リンク入力とマップは各23件、未stripシンボルの該当行は4,715件、同梱Mach-O 2本のGUI系動的依存は0件だった。厳格監査の終了コードは1。ZIPと操作・監査資料289ファイルをCT2000X8で照合した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-band-document.nUV23dIm/>)

## ChordMapとChord Trackの鍵盤

ChordMapの詳細画面のChord／Scale鍵盤はAppKitの表示とキー操作を直接保持する。Chord TrackのKeyページは既存のAppKitペインを使用し、標準構成のJUCE鍵盤を削除した。Ninjaの実コンパイル依存で `HarmonyKeyboard.cpp` のJUCE GUI系ヘッダーは0件。ReleaseのCTest 160件と比較構成159件が通過した。[鍵盤実装](../../apps/desktop/src/editors/HarmonyKeyboard.cpp)

英語2×の共有・独立ウィンドウでChord C2をクリックし、方向キーとSpaceでC♯2を追加した。TabからScaleに移ってC♯を追加し、Undo／Redoの保存結果を比較した。独立ウィンドウでの別起動後は3音とも選択済みで、無変更保存前後のCDPが一致した。別のSegmentでChord TrackのKeyページを開き、Tab／Shift＋Tab、Esc、スピン、Sharps／Flats、Scale鍵盤、Key Scale 555とKey Root 3の別起動を確認した。日本語1×では補助プログラムがウィンドウ寸法を保存する段階で停止し、この候補の操作結果に含めていない。

署名済みZIPを展開し、署名とバイナリの一致を確認した。実行ファイルSHA-256は `f120543abbd5e257fa1e8b333cd9df4cceb23ffeb099c0619096bd62193f803c`。実コンパイル235単位中17単位がGUI系ヘッダーを参照した。静的リンク入力23件、リンクマップ23件、対象シンボル4,692行、bundle内Mach-O 2件のGUI系動的依存0件。監査は残存を検出して終了コード1。ZIPと操作・監査資料247ファイルを保管した。[検証アーカイブ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-harmony-keyboards.TiE407f0/>)

## 単独Waveの直接表示

単独WaveはAppKitの文書として入力、スクロール、波形と再生位置、Wave Toolsのフィールドとページを保持する。Wave Trackと浮動配置Propertiesは別の翻訳単位へ分けた。Ninjaの実コンパイル依存で `WaveEditor.cpp` のJUCE GUI系ヘッダーは0件。ReleaseのCTest 160件と比較構成159件が通過した。[Waveエディター](../../apps/desktop/src/editors/WaveEditor.cpp)

英語2×の共有ウィンドウでPCM 12,000〜18,000フレームを切り取り、Undo／Redoし、同じWaveの42,000フレーム目とDLSプールの3,000フレーム目へ貼り付けた。保存後に別起動し、先行受入のWVP・DLP・SGP・PROと全バイト一致した。ループ端のドラッグはEscで保存値を保ち、確定すると開始15,000・長さ13,096を保存した。Undo／Redoと別起動後の無変更保存も照合した。2回の拡大、右矢印スクロール、Fitで表示範囲が0–12,000、1,200–13,200、0–48,000へ変化した。48 kHzの試聴コールバックでWave 7,680フレーム、ピーク0.1046、欠落と期限超過0件を確認した。Wave ToolsのStreamingの取消し、設定保存と別起動も行い、Read-ahead 3,760,000（100 ns）とLoad on demandを確認した。展開候補で波形PNG（2,188×1,280 px）を取得した。

署名ZIPを展開した実行ファイルのSHA-256は `9b51d1a41d89c26e30b618130aa3f643f1b9f081089e27688bc31be1f38700be`。分離後の実コンパイル236単位中17単位がGUI系ヘッダーを参照した。GUI系リンク入力とマップ各23件、該当シンボル4,653行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠278ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-wave-document.dhLuDQ11/>)

## Wave Track文書と浮動Wave Properties

Wave TrackのPart・項目・参照選択、4ページの入力とコントロール状態をAppKitに渡し、JUCEの部品ツリーとWave Properties専用の入力ラッパーを外した。Ninjaの実コンパイル依存で `WaveTrackEditor.cpp` のJUCE GUI系ヘッダーは0件。ReleaseのCTest 160件と比較構成159件が通過した。[Wave Track文書](../../apps/desktop/src/editors/WaveTrackEditor.cpp)

英語2×の共有と独立で、空のPartへの切替と復帰、Tab移動、入力のEsc、Variation ModeをNo Repeatへ変更してUndo／Redoと保存を確認した。別起動でNo Repeatを復元し、保存SGP `b7afa64797dcbf2788e60c42501fa8c802baf48ffe16e6534cb6b3061992f9f1` が先行受入と一致した。浮動Propertiesでは参照WaveをPulseへ変更して別起動し、Wave Part Nameの保存も確認した。同じPart設定から別プロセスで書き出した192,000フレームの48 kHz WAVは先行と全バイト一致し、Core AudioのStop 2回ともピーク0だった。

初回候補の展開バイナリは `a3bd5d43d781fd3eae2c337a7574388c9a36a748ab74a788f5c9aad62da72b57`。監査は235単位中15単位、GUI系リンク入力とマップ各23件、該当シンボル4,649行、同梱Mach-O 2件のGUI系動的依存0件で、終了コード1。文書の操作と音声のほか、単独Waveの座標修正候補で共有／独立とも波形左側から1,581〜6,942フレームを選択した試験を保管した。浮動Wave Propertiesから主窓へ戻った場合のUndoは初回候補で不成立だった。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-wave-track-document.ISGr5egX/>)

## Pattern Rollと浮動Wave Propertiesのフォーカス

Pattern／Motifと横Timeline内のPattern Rollは、AppKitで入力、スクロールバー、ピッチズームを保持する。ノートの位置計算と描画に、Reskiaから独立した `sequence::Rect` と `sequence::Point` を使う。Ninjaの実コンパイル依存で `PatternRoll.cpp` のJUCE GUI系ヘッダーは0件。ReleaseのCTest 160件と比較構成159件が通過した。[Pattern Roll](../../apps/desktop/src/editors/PatternRoll.cpp)

英語2×の共有ウィンドウでOption＋Returnによる音符挿入、独立ウィンドウでメニュー挿入、ダブルクリック、ドラッグ、Esc、履歴とピッチズームを確認した。別起動でGrid Start 6、Duration 191、Music Value 69、Variations `ffffffff` を復元し、保存STP `10ebaf243f4b3b23283bddce51df32481086a603a5272672c184bab40e5017e8` は先行と全バイト一致した。共有ウィンドウのMotifではメニューをEscで閉じた。横Timelineの内蔵Patternでは共有／独立のViewsサブメニューと復帰、独立のダブルクリックとメニューからの音符挿入、Undo／Redoを確認した。保存SGP `8378b00ac51ee78f620d8af48fb87a440cfca5fd552e2127c8f814c94a648921` は先行と一致した。外部Style・内蔵Pattern各192,000フレームの48 kHz範囲WAVも先行と全バイト一致した。

浮動Wave Propertiesの入力フォーカス判定にキーウィンドウを含めた。Start MsのEsc、25 msの確定と保存、主窓からUndo／Redo、別起動を再試験し、SGPは先行と一致した。[Wave Propertiesのフォーカス判定](../../apps/desktop/src/editors/NativeWaveItemProperties_mac.mm)

署名ZIPを展開した実行ファイルのSHA-256は `0ec63dd3df29cce71cce4647b608c84e857517ea0ccb353ff8038b8770103692`。実コンパイル235単位中14単位がGUI系ヘッダーを参照した。GUI系リンク入力とマップ各23件、該当シンボル4,642行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠638ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-pattern-roll.zr0Z7zFO/>)

## DLS Collection・Instrument・Wave Pool

DLS文書を直接提示型に移した。Collectionの入力欄と選択肢、Wave Poolの波形、Instrumentの鍵盤とEG1、縦横スクロールをAppKitの入力とReskiaの表示で維持する。Ninjaの実コンパイル依存で `DlsEditor.cpp` のJUCE GUI系ヘッダーは0件。ReleaseのCTest 160件と比較構成159件が通過した。[DLS文書](../../apps/desktop/src/editors/DlsEditor.cpp)

英語2×の独立ウィンドウでTab／逆Tab、Region Wave、Esc、ルート音とEG1の変更、Undo／Redo、CollectionとPoolへの切り替え、別起動を照合した。Sustain 80.0の保存DLP `1512c2f031a06e9f1018a80b06e082219036eb26f834a5833671c93aa5d6e840` は先行と全バイト一致した。白鍵・黒鍵の試聴はCore Audioの48 kHz callbackで各24,705 DLSフレームを生成し、停止後のピークは0だった。日本語1×の共有表示では狭い主窓で左右・上下の矢印とホイールによる入力位置の変化と復帰を照合した。

CollectionのループとPCM編集後のDLP `783f86b304c0a9f4f438638816ea2da5a23d37a4c8a8d4512f2062326243d6ce` は先行と全バイト一致した。Wave Poolの英語2×独立ウィンドウでは波形をズーム・スクロールし、選択削除でAlternate 660を4,800から4,703サンプルに変更した。Undoでは4,800に戻り、Redoで保存したDLPと別起動後のDLPはともに `6ff265e7c1de916048ec422d3035bc98bba5c102e0c2bf8da1e0a2b3e443a4e6`。初回のPool復元試験は保存操作を有効にせずに開始したため、保存・復元を一組として再実行した。

署名ZIPのSHA-256は `4dc38401402277658075aa74545d374090da9d429ed30b2121440efce3562dde`、展開した実行ファイルは `f06430e1a9e7fdc57a993c99b6ec538e4ec33b7b39136c50726c7aec1617eefd`。実コンパイル235単位中13単位がGUI系ヘッダーを参照した。GUI系リンク入力とマップ各23件、該当シンボル4,627行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠583ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-dls-document.Bk6cTpZb/>)

## Style・Variation・Signpostの共用テーブル

共用テーブルが列寸法・行選択・スクロール位置を保持し、AppKitの行入力、列見出し、縦横バーに直接提示する。StyleのPattern／Motif一覧、PatternのVariation互換表、ChordMapのSignpostが使う。Ninjaの実コンパイル依存で `NativeFixedTable.cpp` のJUCE GUI系ヘッダーは0件。ReleaseのCTest 160件と比較構成159件が通過した。[共用テーブル](../../apps/desktop/src/appearance/NativeFixedTable.cpp)

英語2×の共有ウィンドウでStyleの行メニューから復帰し、PatternをReturn、Motifをダブルクリックで開いた。独立ウィンドウではStyle名とテンポの編集、Undo／Redo、別起動を照合した。日本語1×の独立ウィンドウでPattern行と狭い表示のスクロールを照合した。Variation表はセルの確定とUndo／Redo後に、AXから水平711・垂直96のオフセットを確認した。Signpostは共有でGroup A、New Signpost、Cadenceを編集し、独立でTabとSpace、別起動で編集後のメニューを照合した。保存したStyle、Variation、Cadenceのファイルはいずれも先行候補と全バイト一致した。

署名ZIPのSHA-256は `6d696215183fc56137e3d0296953ef56c83a1c7c64d0e2a80a0f09b945b8b229`、展開した実行ファイルは `56e1f6320b5e43f684b9de4d87faed80741975b2914ac039b54a8c7ddc5c50eb`。実コンパイル235単位中12単位がGUI系ヘッダーを参照した。GUI系リンク入力とマップ各23件、該当シンボル4,493行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠284ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-fixed-table.jrT97vfw/>)

## Style・Pattern・ChordMapの共用フォーム

共用フォームをAppKitのテキスト欄・選択欄・縦バーで構成した。StyleとPatternの設定およびChordMap詳細で使う。Ninjaの実コンパイル依存で `NativeStyleForm.cpp` のJUCE GUI系ヘッダーは0件。ReleaseのCTest 160件と比較構成159件が通過した。[共用フォーム](../../apps/desktop/src/editors/NativeStyleForm.cpp)

英語2×でStyle名とテンポ、ChordMapの名前とカデンツについてTab、Esc、確定、Undo／Redoと別起動を確認した。保存STPとCDPは先行と全バイト一致した。Patternの設定ページを順に開き、Variation表のセルの編集履歴と縦横スクロールも再確認した。狭いChordMapはAXリサイズ補助が失敗したため、共有ウィンドウの起動設定を760×520にして再試行した。フォームの縦軸は矢印で0→16→0、ホイールで73へ進み、下方のLevelsが表示された。無変更保存は入力と全バイト一致した。

署名ZIPのSHA-256は `526d3144d62d24994147837cd17254bcf9064e0dcdfc949b898890317a9fb5a3`、実行ファイルは `4a0bc8ea2fad24e5d61d1e48117d5810f22619fa95532efed5d0d03ed6f91628`。実コンパイル236単位中12単位がGUI系ヘッダーを参照した。GUI系リンク入力とマップ各23件、該当シンボル4,493行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠276ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-style-form.kIuk4bKg/>)

## ChordMapのパレット・選択欄・グラフ

パレット行選択、配置ドラッグ、七つの詳細選択欄をAppKitに移した。英語2×の共有／独立ウィンドウで配置、履歴とEscを確認した。詳細選択は英語2×・日本語1×で確定と取消しを試し、保存と別起動も照合した。中間候補の実行ファイルは `e1d666ef6ac6dcfd561e4183639e15e163ddc6362cd7f481b660f39d903deb7e`。ReleaseのCTest 160件と比較構成159件が通過した。[パレットと選択欄の署名候補・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-chordmap-palette.R4ZE0Yv6/>)

グラフの座標・ノード・接続ポート・スクロール位置を文書側で保持し、Reskia描画と個別のAppKit入力に接続した。共有のノード移動、Esc、Undo／Redo、別起動、独立での配線リダイレクト、パレット配置、詳細ノードと狭いフォームの操作を確認した。パレット配置のCDP `472743a13fc773faed952dbe75dc9890472726606f39bfc6f4f7cfd3cd41c690` と配線変更の `eeab88dd9544eeb1d5f911ddbe254a98c0993a24a71d1fce5e48d55406534867` は先行と全バイト一致した。ReleaseのCTest 160件と比較構成159件が通過した。[グラフ](../../apps/desktop/src/editors/ChordMapGraph.inc)

グラフ候補の署名ZIPは `c282da187d53e0922a4ca76c93af8140903435fb2ebf0329dded3709d6b7b5a1`、実行ファイルは `cb03f992f35f28d94f64dfa514ecdb982a0f6340f69b32bf62e1c68b6b18cb18`。実コンパイル236単位中12単位がGUI系ヘッダーを参照した。GUI系リンク入力とマップ各23件、該当シンボル4,457行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。グラフ候補の証拠301ファイルを保管した。[グラフの署名候補・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-chordmap-graph.qAAwckPz/>)

## ChordMap文書とStyle Designerの直接提示

ChordMapの作業領域とSignpostの仕切り、詳細ボタン、ルーラーをAppKitで直接提示する。Ninjaの実コンパイル依存で `ChordMapEditor.cpp` のJUCE GUI系ヘッダーは0件。共有・独立のノード、配線とパレット配置、詳細の保存、別起動、日本語の選択欄、狭いフォームを署名済み候補で照合した。仕切りのドラッグ、Esc、矢印は共有／独立で一致した。AXクライアントからの幅の直接設定は候補と、その直前の比較用グラフ候補の双方で `kAXErrorAttributeUnsupported` だった。ReleaseのCTest 160件と比較構成159件が通過した。[ChordMap文書の署名候補・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-chordmap-document.t6OKVvhK/>)

Style Designerの文書、一覧、設定、テンポ欄とBand操作をAppKitで直接提示する。英語2×の共有で名前とテンポを編集しUndo／Redo、独立で別起動を照合した。独立でテンポの上下、Bandの右クリック、ラベルからのメニュー、Shift＋F10、Defaultの保存と履歴を確認した。日本語1×の狭い表示で文書が直接提示され、Pattern行とスクロールが復帰することを照合した。AXのメニューが返すDescriptionと日本語の文書名を検証コードで認識するようにして再実行した。ReleaseのCTest 160件と比較構成159件が通過した。[Style Designer](../../apps/desktop/src/editors/StyleEditor.cpp)

Style候補の署名ZIPは `0aad88a18876db4200fc739d61b2981d4500b86c6e2c477291ea1900c1712815`、実行ファイルは `4ee0fcf77f016ef63d208b4dfeb6860951f798cb132a8ea2b8c77377a8511cf2`。同候補は移行途中のPatternとStyleを同じ翻訳単位でコンパイルした。実コンパイル236単位中11単位がGUI系ヘッダーを参照した。GUI系リンク入力とマップ各23件、該当シンボル4,363行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。Style候補の証拠290ファイルを保管した。[Styleの署名候補・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-style-document.FtutL8ss/>)

## 内蔵PatternのVariation Choices

内蔵PatternのVariation ChoicesをAppKitのグリッド、行入力と縦横のバーで構成した。Style DesignerとPatternを別の翻訳単位に分け、同候補の `StyleEditor.cpp` のコンパイル依存でJUCE GUI系ヘッダーは0件だった。英語2×の独立ウィンドウでセルドラッグのEsc、セル編集、Undo／Redo、行コピー・貼り付け、DirectMusic／IMAの切り替えと別起動を確認した。Shift＋F10でメニューを開き、Escの後も保存内容が一致した。[Variation Choices](../../apps/desktop/src/editors/EmbeddedVariationChoices.inc)

共有ウィンドウを保存設定から900×610で開き直し、End／Homeで縦軸は0→143→0、左右キーで横軸は0→16→0と移動した。スクロールの前後で保存内容は全バイト一致した。日本語1×の共有ウィンドウでは日本語のAXメニュー名を使い、行の無効・有効と履歴を確認した。別起動後の再生はCore Audioの48 kHz callbackで23,552フレームの非ゼロ出力を観測し、停止後のピーク、ルーティング欠落、外部callback欠落、期限超過はいずれも0だった。

署名ZIPのSHA-256は `4775469f7385d2b38791438d8fbbdedd5c48cbc4501021d06d851594a89b9b80`、実行ファイルは `128c9e079e45bddcf873a29af79c08b0da5d32cf8776251eca25d7531e747eb0`。実コンパイル237単位中11単位がGUI系ヘッダーを参照した。GUI系リンク入力とマップ各23件、該当シンボル4,322行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠389ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-embedded-variation.SuGZXm50/>)

## PatternとMotifの直接提示

PatternとMotifの文書本体、選択欄、Variationボタン、互換表、Motifの時間軸をAppKitへ移した。Ninjaの実コンパイル依存で `PatternEditor.cpp` のJUCE GUI系ヘッダーは0件だった。Release 160件と比較構成159件のCTestが通過した。[Pattern・Motifの操作面](../../apps/desktop/src/editors/PatternDesignerChrome.inc)

共有・独立の英語2×で名前とVariationの編集、フォームのTabとEsc、Undo／Redo、保存と別起動を照合した。PatternのSTPは `14ce2ba6bcaac2b0541e1a17f97f984015bdcb786560ee62620b584f2e021823`、MotifのSTPは `ffe01bed216b8ac7bda06484a78ca85f0867f5927a2d4a5ae121399d8a0513bf` で、別起動後も一致した。Rollの音符挿入、ドラッグのプレビューと取消し、移動・拡大・保存、互換表のAXセルと両軸、Variationの単独表示、日本語1×の狭い表示も確認した。狭い英語フォームの縦軸は0→16。Motif試聴は48 kHzで26,110フレームの非ゼロ出力を観測し、停止後のピークと三つの欠落・超過カウンターは0だった。

署名ZIPのSHA-256は `7ce7b7f32ebcc4165fb8989e17a37c0fb60837a001366fe69bba8eb10f009cda`、実行ファイルは `ed0edd45fc5edea22c371059092c4797ff33562c52fbc1bdc2ff52d49f25b698`。実コンパイル237単位中10単位がGUI系ヘッダーを参照した。GUI系リンク入力とマップ各23件、該当シンボル4,311行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠429ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-pattern-motif.k1Wb73nO/>)

## 作業領域の座標と参照Segment

作業領域の子窓が直接提示の入口で寸法とタイトルを取得し、最小化・復元と前面順をAppKitで扱う。作業領域の座標、境界制約、影のクリップを製品の幾何型へ移し、使われなくなった旧テキスト入力とプロパティスライダーをビルド対象から外した。Ninjaの実コンパイル依存で `Workspace.cpp` のJUCE GUI系ヘッダーは0件。Release 160件と比較構成159件のCTestが通過した。[作業領域](../../apps/desktop/src/appearance/Workspace.cpp)

英語2×で共有・独立の重なり、ドラッグ移動、最小化・復元、最大化、全閉鎖と48 kHz再生中のズームを確認した。共有の子窓を右上の角からリサイズし、閉じるボタンとCommand＋Wも照合した。日本語1×では狭い窓から最小化・復元した。浮動TreeからのWaveは背面へのドロップが拒否され、同じ位置でも対象を前面にすると配置された。別起動後のSGPは `65fe79ddcf30122c9d4a58749e78aaeff72f89180f4d71589114d5b465b7b6bd` で一致した。参照Projectを開き、Tempo Boundaryをpeerのないプレビューで表示してAXのMeasure rulerを確認し、Treeのメニューから参照を解放した。参照Projectのハッシュは操作の前後で一致した。

署名ZIPのSHA-256は `ae17836d718bd06c32d5fe6e821314028a4b3ad5918ccbc403088ef01faf1635`、実行ファイルは `7ab32bcaf2d450c7f6dc67dc8478ff4675760b1db2328b07f18ac6d8de991dc4`。実コンパイル235単位中7単位がGUI系ヘッダーを参照した。GUI系リンク入力とマップ各23件、該当シンボル4,297行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠515ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-workspace-geometry.DzIcjWea/>)

## 浮動Propertiesの状態と編集

浮動Propertiesで使う文書・選択・タブの状態をAppKitの各ページに渡す。Track FlagsとKeyは同じ編集コマンドを使う値モデルで保持する。英語と日本語で無効なフラグのクリックとTabの移動、Spaceでの変更、Undo／Redo、保存と別起動を確認した。ChordMapのKeyページではKey RootとSignature、Tab、Esc、スピン、異名同音とスケール鍵盤を照合した。Lyricの時刻入力、取消し、履歴と別起動も通過した。ReleaseのCTest 160件と比較構成159件が通過した。[Properties](../../apps/desktop/src/editors/ProducerProperties.cpp) · [Track FlagsとKey](../../apps/desktop/src/editors/NativeTrackPropertyState.inc)

署名ZIPのSHA-256は `961040a38c14efd6c8c625b5dc386f5ce9db2032d307182291217b2ea23e9c5a`、実行ファイルは `30efb9de05de574947bb3a8a65a1cd859de6528f82cb8e01e3ada3a50690c81f`。実コンパイル235単位中7単位がGUI系ヘッダーを参照した。GUI系リンク入力とマップ各23件、該当シンボル4,248行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠404ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-properties-model.53NCm1qv/>)

## Timelineのビューポート

Timelineの公開型からJUCE Viewportを外し、文書の寸法とスクロール位置を直接提示側で管理する。Ninjaの実コンパイル234単位中、GUI系ヘッダーを参照したのは5単位だった。この候補では `ProducerProperties.cpp` のGUI系ヘッダー参照が0件になった。ReleaseのCTest 160件と比較構成159件が通過した。[ビューポート](../../apps/desktop/src/editors/TimelineControlLayout.inc)

英語2×で共有・独立の横Timelineを開き、フォーカス、矢印、編集、Esc、Undo／Redoを照合した。縦Timelineでは共有でテンポ編集、保存、別起動を確認し、独立で再生中のページ送りと位置線の更新を照合した。保存SGPのSHA-256は `496d698ce760408bec6b799ad7d6ab8ff884ded0d526d9e59cffb74e23378424`。別起動後の48 kHz callbackで再生中に28,158フレームの非ゼロ出力を観測し、停止後のピークとmonitorDropsは0だった。前面だけにWaveが配置され、Esc、Undo／Redo、別起動のSGPが作業領域の候補と一致した。

署名ZIPのSHA-256は `d39047180aec4eb3e59c5ba05bc38d76aead2149dd4ed1fa9b35cf348c2807ee`、実行ファイルは `0227c24c7df86147ba767fb002a8e87280530b19265bb7ee464acbc357b67af0`。GUI系リンク入力とマップ各23件、該当シンボル4,238行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠185ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-timeline-viewport.PETt8t6o/>)

## 縦Timelineの描画・スクロール・ドロップ

縦Timelineが文書ホストから表示領域を受け取り、Reskiaの描画面、入力と両軸のAppKitスクロールバーを直接配置する。TreeのWaveドラッグも文書座標で縦Timelineへ届く。英語2×の共有・独立でテンポ挿入、Undo／Redo、保存と別起動を照合した。両方のSGPとビューポート候補のSGPが一致した。再生中の位置線の部分更新を両方式で54回ずつ観測し、停止後の出力ピークは0だった。子窓の前面切り替えとBandメニューからEscでの復帰も確認した。[縦Timeline](../../apps/desktop/src/editors/VerticalSegment.inc)

縦Wave列へのTreeドロップではEscで既存SGPを維持し、配置の確定、Undo／Redoと別起動を確認した。保存SGPのSHA-256は `17fbb1ad035516a9176c59da1fe8630618c01343103d32f44f8fbfd2c26fc531`。別起動後のCore Audio callbackは48 kHz、再生中のWave出力30,720フレーム。停止後のピーク、ルーティング欠落、外部callback欠落、期限超過は0だった。

署名ZIPのSHA-256は `60e3f9441fcdf001cead11eaa3799253e609ac5e679d726241cb07ed37537712`、実行ファイルは `47afdc4d20aab3ca7f2ee262e33629a67fc0e2a966a18839dd39b77fc3603a8b`。ReleaseのCTest 160件と比較構成159件が通過した。実コンパイル234単位中のGUI系ヘッダー参照は5単位、GUI系リンク入力とマップは各23件、該当シンボル4,232行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠317ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-vertical-surface.Xawxk808/>)

## 主窓・Project Treeの座標と入力

主窓とProject Treeの座標、起動時に復元するウィンドウ座標の読み取り、キー割当、警告の色、Optionドラッグの修飾キーを製品型とAppKitへ移した。Ninjaの実コンパイル依存で `Main.cpp` のJUCE GUI系ヘッダーは0件だった。ReleaseのCTest 160件と比較構成159件が通過した。[主窓](../../apps/desktop/src/Main.cpp) · [整数座標型](../../apps/desktop/src/sequence/IntegerGeometry.h)

英語2×でTreeのドックからのドラッグとEsc、浮動、並べ替え、保存を確認した。フォルダーの移動、取消し、Optionでの複製後に元と複製先の内容が一致した。共有・独立Timelineで矢印、挿入と履歴を照合した。日本語のPChannel名は変換中にEscで取り消し、再入力で「日本語」を確定して別起動で復元した。物理入力の代わりに検証ドライバーからかなキーを送った。

署名ZIPのSHA-256は `302517160d988b049e1beaead6c0957a5e44970043fe7318d95647017a295518`、実行ファイルは `c8666431145869416245cca35db0d9f08ec46d3e4a9c16db7e001477b0524398`。実コンパイル234単位中のGUI系ヘッダー参照は4単位、GUI系リンク入力とマップは各23件、該当シンボル4,231行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠262ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-main-geometry.Ml6vLCPv/>)

## Timelineのスクロールバー

横Timelineの文書、ピッチ、Mute PChannel、Waveレイヤーのバーが、スクロール範囲モデルをAppKitコントロールへ直接渡す。旧スクロール部品の2翻訳単位をAppKitのビルドから外した。ReleaseのCTest 160件と比較構成159件が通過した。[Timelineの範囲](../../apps/desktop/src/editors/TimelineScrollBar.h)

英語2×の共有・独立で親バーの短いクリック、ページ、矢印キー、Home／Endを照合した。横は1行704 tick、末端3,552 tick、縦は1行19 pt、末端158 ptだった。Waveレイヤーは矢印で0→1→0、つまみで0→2、ホイールで2→1→2。横Timelineのフォーカス、編集と履歴を確認し、縦Timelineでは48 kHz再生中に位置線の部分更新を53回観測した。

署名ZIPのSHA-256は `9c3e78ce31f436bbc83cbc2ef74b05f91e049c950d2a5b967e98539c63a69b9d`、実行ファイルは `fa11eadf4c944e86aa7de6c42b409f4fe9eddd0a66d1c850a3772a41f6f92e46`。実コンパイル232単位中のGUI系ヘッダー参照は2単位、GUI系リンク入力とマップは各23件、該当シンボル4,206行、同梱Mach-O 2件の対象動的依存0件。監査は終了コード1。証拠316ファイルを保管した。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-timeline-rails.GfCXdD85/>)

## 横Timelineの直接提示とトラック部品

横Timelineの表示面と拡大ボタンをAppKit文書ビューに接続した。初回の拡大ボタンの移行で起動時に未初期化の文書ビューを参照したため、初期化順を直した。再試験は検証プロセスに限ってmacOSのウィンドウ復元を無効にした。英語2×の共有・独立で横の時間倍率が0.375→0.46875→0.375と変わり、押下後にボタンの外へ移動して解放した場合は倍率を保った。横のキーボード編集と縦のメニュー復帰を再確認した。

トラック選択・開閉・高さ調整、Ruler、Variation、Waveレイヤー、BandとピッチのボタンをAppKit入力と製品側の状態へ移した。共有・独立で3トラックを押下とドラッグで選択し、再度ドラッグして解除した。Rulerのチェック、CC開閉と履歴、Pattern Variationの選択・Solo・保存、Waveレイヤーの矢印・つまみ・ホイール、縦のBandメニューを確認した。

横Timelineの編集本体と埋め込みPatternのクリップをAppKit文書ビューに直結した。この候補で共有・独立のキーボード編集、音符本体・左右端・Velocityのポインターとドラッグ、Esc、保存・Undo／Redo、開閉、文書両軸のスクロール、Wave拡大、Pattern Variationを照合した。音符のドラッグ試験は、重なった別文書のAX座標を拾った初回を単独文書の作業コピーでやり直した。

中間4候補の実コンパイルは各232単位で、GUI系ヘッダー参照は各2単位、対象リンクとマップは各23件、同梱Mach-Oの対象動的依存は各0件。署名済み展開実行ファイルのSHA-256は直接提示 `c1f07f9d83b1ea555c673f44a375f72886ea8d8f5721279764b15bd584656eff`、トラック選択 `dbbba32ef851be0bfe29191ab1e18ee160854987a5ece1752b9e6bb692e57798`、ボタン状態 `39eca656b71927399ade1d15c7c49e2a632941d1ac776a12e8d609c23d1fb8c8`、編集本体 `714d0babcd719295a480bd3fec5162cef05433429a7cf4072dc73225d6b110fb`。各候補と操作資料は同じ保管先から参照できる。[署名済みZIP・監査・操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/juce-retirement-timeline-canvas.HDeyQMLS/>)
