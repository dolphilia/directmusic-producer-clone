# C版プロトタイプの実装計画

2026-11-28（日本時間）策定。最初の対象はmacOS arm64。現行Mac版と同じProjectを開き、Timelineの編集、履歴、再生、保存、別起動をCのアプリで通す。**描画にはGanesh GLES改修を取り込んだReskiaの最新版を採用する。** C版で確認済みのANGLE MetalとCPUラスタの両経路を引き継ぐ。 [C版の技術基盤](../decisions/0006-c-technology-foundation.md) · [Reskiaの採用版](#3-reskiaの採用版とangle-metal接続) · [継続用プロンプト](c-prototype-implementation-prompt.md)

**実機試験の延期中もC移植を継続する。** 物理MIDIの送受信・切断復帰と実音の録音・聴取は「未検証・延期」。機材準備の確認や再開指示を待たず、第7節で着手できるソフトウェア項目を順に進める。実機試験はユーザーから再開の指示を受けた項目から行う。 [後続の実機受入](#後続の実機受入) · [C移植の通過条件](#7-機材を待たずに進めるc移植)

**変更ごとのテストは直接影響する範囲に絞る。** 影響のない合格済みテストは既存の結果を引き継ぎ、全件のCTestや共通のGUI・音声回帰は計画終盤の統合監査でまとめて実施する。 [変更ごとのテスト](#変更ごとのテスト) · [終盤の統合監査](#8-終盤の統合監査)

**C版のClay移行を通過した。** CPU専用とANGLE統合の展開候補 `clay-layout` でレイアウトを確認した。行送りとアプリ固有の座標・操作はCで処理し、共通画面の矩形をClayから取得する。 [Clayの実装と照合](../development/c-prototype-clay-2026-11-28.md)

**現在の再開点はDirectMusicのTempo `tetr`／Time Sig `tims` レコードの読み書き。** 時刻・拍子、和声、RIFFのチャンク境界とパディング、SMFの可変長整数、WAVの書き出し、Project保存・参照パス・文書履歴、Music TimeとClock Timeのフレーム変換、同じフレームにある再生イベントの順序と配送、共有テンポに従う再生位置の更新、有限・無限ループの境界判定とPlay Markerの待ち時間、MuteとPChannel再割り当ての検索、MIDIコントローラーの値域とCC・Parameter曲線の評価、MIDIコントローラーイベントのサンプリングとエンコード、SMFトラックのイベント読み取り・書き出し、PPQ換算、SMFコンテナのヘッダーとチャンク処理、DirectMusic Sequenceのレコードの読み書きのC17移植と照合を通過した。 [現在の受入状況](#6-受入条件と照合先) · [次に着手する作業](#7-機材を待たずに進めるc移植)

## 1. GLES改修と並行して進めた初期試作

この節はYogaで組んだ初期試作の順序と比較条件を記録する。現行のレイアウト採用方針と既存箇所の移行は第2節に従う。 [Clayへの移行](#clayへの移行)

| 順序 | 実装する作業 | 次へ進む条件 |
| --- | --- | --- |
| 1. 比較基準とビルド入口 | `EditPosition`、`Close Study`、`Stage` の作業コピーを用意し、現行C++版Releaseの版・ハッシュと期待値を記録する。`apps/c-prototype` にC17の任意ターゲットを追加する。ルートCMakeの入口は `PRODUCER_BUILD_C_PROTOTYPE`、実行ターゲット名は `producer_c_prototype` を予定する。GLFW・Yoga・Reskiaの採取元とコミットを固定する。 | C試作を有効にした構成を単独でビルドでき、既存のデスクトップとRust試作の構成も通る。比較Projectの素材と基準の保存物・再生出力を対応づけられる。 |
| 2. GLFWとCPU描画 | GLFWの `GLFW_NO_API` ウィンドウに、現行Reskiaで描いたCPUバッファを `CGImage`／`CALayer` で表示する。最初の画面で日本語ラベル、矩形、曲線、SVGを描き、YogaでProject Tree、文書領域、Properties、Transportの配置を決める。論理pt・実ピクセル寸法・表示倍率と、Timelineの座標変換を共通にする。 | GLES無効のReskiaで通常起動できる。Retina 2倍の900／1280 ptで、リサイズ、スクロール、ツールバーの行送り、Splitterと入力位置を確認できる。 |
| 3. 既存C ABIとProject操作 | Rust試作のネイティブブリッジのCMake定義をCargo起動・Rustバンドル処理から分け、両アプリで共用する。既存のJUCE出力を比較用に使い、`EditPosition` のProjectを開く、1音をドラッグ、Undo／Redo、再生・停止、保存、別起動を接続する。 | 現行Releaseと移動後のtick・音高・長さ・Velocity・保存内容が一致し、Undoで元に戻る。別起動で編集結果を再読込して再生できる。 |
| 4. 2文書・IME・プラグイン | `Close Study` で前面、Project Tree、Properties、保存、編集履歴、Transportの対象を管理する。Ultimate EditorのP1を参考に、AppKitの `NSTextInputClient` を実装するビューとCの入力欄をつなぐ。既存JUCEホストを通じて、利用できるVST3／AUを通常の入口から試す。 | 両文書の切替・閉鎖、保存／破棄／取消し、文書別の履歴、再生中の別文書編集を確認できる。名前欄と複数行ScriptでOSの日本語IMEの候補、再変換、確定・取消しと別起動での復元を確認する。VST3／AUは発音、状態の復元、画面開閉とフォーカスを照合する。 |
| 5. Core Audio HAL＋Core MIDI | `Stage` と既存エンジンを使い、JUCEの音声出力をCore Audio HALに、MIDIの入出力をCore MIDIに順に差し替える。新しい音声経路の比較はCPU描画に固定する。 | 48 kHz／256・512 framesで再生・停止・再開、HAL出力経路の切替と復帰、仮想MIDIの送受信・消音、WAV／SMFを現行版と照合できる。出力時刻とMIDIの送出時刻を同じホスト時計で測れる。 |

1の比較資料採取とビルド準備は独立して進める。ブリッジを抽出したら、GUIを開かないCの接続試験で、Projectを開き、編集・保存して別プロセスで読み戻す。Reskiaのラスタビルドに問題が出た場合も、ブリッジの接続試験、Cの時刻・座標変換、音声機器の診断は進められる。通常GUIからの確認はCPUウィンドウで行う。HALの機器列挙・コールバックとCore MIDIの仮想送受信の診断も、複数文書画面の完成を待たずに始められる。 [Rust試作の比較入力と初回受入](rust-prototype-cpal-validation-plan.md) · [2文書試験](rust-reconstruction-plan.md#5-最初の2文書試験)

## 2. 先に決める実装の境界

- **ビルドと依存。** 現在のネイティブブリッジはCargoを必須とする `apps/rust-prototype/CMakeLists.txt` に定義され、`producer_engine` のJUCE音声・MIDI実装は既存アプリのビルド条件に連動している。共用ターゲットには必要なJUCE・再生コードだけを接続し、Cargoの実行条件と分ける。C17とObjective-Cの設定は必要なターゲットに適用する。Reskiaは第3節の採用コミットから作ったライブラリと、同じコミットの公開ヘッダーを組み合わせる。 [ルートCMake](../../CMakeLists.txt) · [Rust試作のCMake](../../apps/rust-prototype/CMakeLists.txt) · [engineのビルド条件](../../modules/engine/CMakeLists.txt)
- **描画と入力。** アプリ側は同じレイアウト矩形、文字組版、表示順と入力判定を使ってReskiaのCanvasへ描く。CPUとGPUが持つのは描画面の取得、リサイズ、表示、解放に必要な状態とする。CPU先行では、色形式と行バイト数、`CGImage` が参照するピクセルの寿命、ウィンドウを閉じる順序を確認する。GPU用の関数名や構造体は、受け取った公開APIに合わせて実装する。 [採用した描画経路](../decisions/0006-c-technology-foundation.md#描画経路とmacos連携)
- **文書とIME。** 文書・履歴・保存の正本は既存セッションに置く。C側は文書IDで前面・編集・再生対象を扱い、スナップショットの借用データはAPIの寿命に従ってコピーする。入力欄のUTF-8、選択と変換中の範囲はC側で管理し、AppKitのUTF-16範囲と相互変換する。候補位置は描画済みのキャレットを使う。IMEの確定と項目の文書への適用を区別し、それぞれのUndo単位とフォーカス復帰を確認する。 [C ABIの契約](../../apps/rust-prototype/bridge.h) · [Script Sourceの受入記録](../development/rust-reconstruction-script-viewport-2026-11-28.md)
- **音声とMIDI。** 最初は既存の外部出力APIにHALのサンプルと出力予定時刻を渡し、同じエンジンでJUCE出力との比較を行う。このAPIでの検証時は既存のJUCE MIDI経路を使い、Core MIDIへ交換した条件で送受信を再照合する。機器の変更通知と切替は制御側で処理し、コールバックには準備済みのデータを渡す。停止・機器消失時は、コールバックの終了、外部MIDIの消音、参照解放が競合しない順序を確認する。 [外部出力API](../../apps/rust-prototype/bridge.h#L913) · [MIDI時刻の基準](../development/rust-prototype-cpal-2026-11-26.md#音声と仮想midiの送出時刻の照合) · [停止時の消音の回帰](../development/rust-reconstruction-midi-teardown-2026-11-28.md)

### Clayへの移行

2026-11-28に通過。Clay v0.14 `b25a31c1` を採用し、CPU専用とANGLE統合をビルド・別展開した。Yoga版との矩形、行送り、Splitter、タブ、スクロール後の入力、AppKitの候補矩形を照合した。 [実施記録](../development/c-prototype-clay-2026-11-28.md)

現行のYoga利用箇所は `apps/c-prototype/main.c` のレイアウト計算と、`apps/c-prototype/CMakeLists.txt` のGUI依存にある。既存の画面と操作を比較基準にして、以下の順序で置き換える。 [現行のレイアウト計算](../../apps/c-prototype/main.c#L101) · [現行のビルド定義](../../apps/c-prototype/CMakeLists.txt#L49)

1. **比較基準と依存を固定する。** 現行Yoga候補から、窓寸法ごとのペインとボタンの矩形、行の境界、Splitterの操作位置を採取する。Clayの採用コミット、取得元と取得物のハッシュ、ライセンスを記録し、C版GUIのターゲットにだけ追加する。`CLAY_IMPLEMENTATION` は1つのC翻訳単位で定義し、C17のビルドで確認する。 [Clayの導入手順](https://github.com/nicbarker/clay)
2. **共通画面の配置をClayに移す。** ルートの縦構造と、Project Tree・Splitter・文書領域・Propertiesの横構造をClayで組む。ステータスバーは固定高、文書領域は残りの幅と高さに伸縮させる。ツールバーの各行と行内のボタン配置もClayが担当する。要素IDに対応する矩形を論理ptの `PrototypeRect` に変換し、ReskiaのCPU・ANGLE描画と既存のクリック判定で共有する。タブやフォームなどのペイン内の処理には、Clayで確定した親矩形を渡す。 [Clayのサイズ指定](https://github.com/nicbarker/clay#clay_layoutconfig) · [要素の矩形を取得するAPI](https://github.com/nicbarker/clay#clay_getelementdata)
3. **自動行送りと編集用の座標計算をCで扱う。** Clayのレイアウト設定にはYogaの `flex-wrap` に相当する子要素の自動行送りがないため、Reskiaで測ったボタン幅と既存の余白・間隔から収まる範囲をCで順番に行へ分け、Clayに各行を宣言する。Splitterのドラッグ中の幅、狭い窓での幅の制約、Timelineのtick・拍・ズームとスクロール・ドラッグの座標変換、ScriptとIMEのキャレット・候補位置はアプリ側のC・AppKit処理で扱う。ほかにClayの行・列で既存の操作や表示を再現しにくい箇所が見つかった場合も、該当部分の矩形だけをCで計算し、Clayが決めた親領域内に配置する。 [Clayのレイアウト設定](https://github.com/nicbarker/clay/blob/main/clay.h)
4. **Yogaの依存を外して影響範囲を確認する。** レイアウトの初期化から解放までをClayへ切り替え、Yogaのinclude・ノード操作・FetchContent・`yogacore` へのリンクをC版GUIから取り除く。既存の900／1280 ptと最小幅600 ptで、Retina 2倍の表示、ツールバーが行をまたぐ幅の前後、Splitter、タブ、スクロール後のクリック位置を照合する。CPU・ANGLEで共通の矩形が描画と入力に使われることを確認し、候補位置など矩形の変更が直接影響するIME操作を試す。変更前後の比較を実施記録に残し、広範な回帰は第8節の監査で行う。 [変更ごとのテスト](#変更ごとのテスト)

## 3. Reskiaの採用版とANGLE Metal接続

2026-11-28に確認したReskiaの上流 `main` の先端 `b7e15639ead362c657bc63224b20539c536ae0b5` を採用コミットとして固定する。Ganesh GLESの公開C APIを追加したコミットで、ProducerのANGLE統合候補とCPU専用候補が検証に使った版と一致する。Skiaはこの版が指定する `92b1f4ed4c32e0d52ef09690da4d7c015d74dace` を使い、ANGLEのヘッダーとランタイムは統合候補で固定した組み合わせを使う。 [Reskiaの採用コミット](https://github.com/dolphilia/reskia/commit/b7e15639ead362c657bc63224b20539c536ae0b5) · [ANGLEの固定構成](../development/c-prototype-angle-2026-11-28.md#固定依存と展開候補) · [CPU専用Releaseの実施記録](../development/c-prototype-clean-release-2026-11-28.md#gles無効のcpu専用release)

ANGLE統合では `RESKIA_DEPS_MODE=source`、`RESKIA_ENABLE_GPU_GANESH=ON`、`RESKIA_ENABLE_GPU_GLES=ON`、`RESKIA_ENABLE_SKPARAGRAPH=ON` を基準に、SVGも同じビルドに含める。CPU専用では同じソースからGaneshとGLESを無効にしたライブラリを用いる。ProducerはGLFWウィンドウの `CAMetalLayer` とANGLEのEGLを管理し、`Reskia_GaneshContext_MakeGLES` に関数ローダーを渡し、`Reskia_GaneshSurface_WrapGLFramebuffer` で既定FBO 0を描画面にする。実ピクセル寸法の変更に合わせてSurfaceを作り直し、終了時はSurfaceとGaneshのコンテキストをEGLより先に解放する。 [Reskiaのビルドと公開C API](https://github.com/dolphilia/reskia/blob/b7e15639ead362c657bc63224b20539c536ae0b5/docs/ja/guides/angle-ganesh.md)

同じ依存・ビルド構成と試験条件の合格結果を参照し、Reskia側のpbuffer試験とProducerのGLFWウィンドウでの試験をそれぞれ引き継ぐ。将来Reskiaを更新するときは、採用時点の上流リビジョンを確認してコミットを固定し、構成、公開ヘッダーとライブラリの対応、取得元を記録する。ビルドや描画経路に変更がある場合は、影響に応じてANGLE Metalの実レンダラー、FBO・Surface再生成、文字・SVG・クリップ、明示CPUまたはGPU初期化失敗後のCPU起動の該当項目を確認する。共通GUI・音声の一式の組み合わせは第8節の統合監査で行う。 [既存のpbuffer・GLFW試験](../development/c-prototype-angle-2026-11-28.md#描画とgui) · [変更ごとのテスト](#変更ごとのテスト)

## 4. 試作の判定とC移植への接続

第1・3節の試作受入では、固定依存で作ったmacOS arm64 Releaseを別展開し、CPU専用とANGLE統合を確認した。その結果を第7節の比較基準に使う。比較では現行Release、Project作業コピー、音源、機器、表示倍率をそろえ、候補のコミット・必要なソース差分・入力と実行ファイルのSHA-256、操作、保存物、計測と判定を `docs/development/` に記録する。外部ディスクの手順に沿って、比較入力と候補を既存の作業領域へ配置する。 [開発環境](../development/building.md) · [外部ディスクの手順](../development/external-storage.md) · [現行の統合受入](../development/wgui-17-01-2026-11-21.md)

### 変更ごとのテスト

差分から、変わる処理とその処理を通る入口・確認結果を特定し、直接影響するテストだけを実施する。既存のビルド構成を再利用し、必要なターゲットとCTestのケースを選ぶ。GUI・描画・音声経路の変更は、影響する操作・構成・出力条件を選んで確認する。たとえばSMFの読み書きなら関連するCTestと保存バイトの比較を行い、取り込み・書き出しの入口に影響する場合はその操作を確認する。クリーンReleaseの作成・別展開は、構成・配布・起動そのものに影響する変更と第8節の監査で行う。 [ビルドとテストの入口](../development/building.md#c版プロトタイプ)

合格済みのテストは、対象の処理・入口・依存や比較入力・期待値に直接影響があるときに限って監査前にやり直す。変更の直接の影響範囲外にあるテストは、元の候補・入力での合格結果を参照する。そこで生じた失敗を修正した場合も、失敗したケースと修正が直接影響するケースを再試験する。通常の移植では選んだテストと結果を記録し、全件のCTest、描画・音声経路をまたぐ一式の比較、共通のGUI・IME・音声回帰は終盤の統合監査にまとめる。 [受入条件と照合先](#6-受入条件と照合先) · [終盤の統合監査](#8-終盤の統合監査)

各項目の通過条件を満たせば、実機試験が延期中でも次へ進める。第2節のClay移行、第7節のC移植、第8節の監査を通過した時点でソフトウェア段階を完了とする。試作全体の受入は、第8節と第6節の実機受入の両方の結果がそろった時点で判定する。 [C移植の通過条件](#7-機材を待たずに進めるc移植) · [後続の実機受入](#後続の実機受入)

C移植は、既存のfixtureとC++版の結果を使って保存バイト・イベント時刻・PCMを段階ごとに照合する。PortAudioの導入は他OSで共通音声I/Oが必要になった段階に進める。 [依存方向](../architecture/repository-layout.md) · [C移植と音声I/Oの採用方針](../decisions/0006-c-technology-foundation.md#採用技術と理由)

## 5. 実装の進捗と再開点

2026-11-28。C17の任意ターゲットと共用ブリッジを追加し、macOS arm64の現行C++ Release、比較Project 3組、Cの接続プローブを確保した。固定版Reskia `b7e15639` のGLES公開APIをGLFWウィンドウにつなぎ、ANGLE Metalの実レンダラーと、900→1280 ptのリサイズに伴うSurface更新を確認した。展開候補 `relocated-03` では、明示GPU、明示CPU、EGL初期化失敗後のCPUで `EditPosition` の編集・履歴・保存・別起動・再生・停止を照合し、保存SGPが3経路とも現行C++ Releaseと全バイト一致した。 [初回の実施記録](../development/c-prototype-cpu-start-2026-11-28.md) · [ANGLE接続と展開試験](../development/c-prototype-angle-2026-11-28.md)

`relocated-06` はLaunchServicesからの通常起動と、明示CPU・GPU両方でRetina 2倍の900→600→1280 pt、ツールバーの行送り、Splitter、スクロールと移動後の入力位置を確認した。

`Close Study` は展開候補 `relocated-05` の明示CPUと明示GPUで、Treeとタブの対象、Alpha再生中のBravo編集、文書別Undo／Redo、閉鎖時の保存・破棄・取消しとフォーカス復帰を照合した。`relocated-10` で名前欄の候補位置、再変換、文書別の保存対象、日本語名による別起動を照合した。`relocated-08` のCPU 1280 ptとGPU 900 ptで、複数行Scriptの候補位置、変換・再変換の取消し、Undo／Redo、保存、CRLFと別起動を照合した。 [Script Sourceと名前欄の実施記録](../development/c-prototype-script-ime-2026-11-28.md)

`relocated-10` でVST3とAUv2のスキャン、PChannel割り当て、エディター開閉、フォーカス復帰、音量変更とProjectへの状態保存を通常GUIから行った。GPU＋JUCEとCPU＋HALの別起動で状態復元とコールバック上の発音・停止を照合した。HALで演奏開始前に記録した外部レンダラー欠落2件は、再生中に増えなかった。 [プラグイン音源の実施記録](../development/c-prototype-plugin-instruments-2026-11-28.md)

`Stage` は展開候補 `relocated-05` で48 kHz／512 frames、`relocated-06` で48 kHz／256 framesの通常GUI収録を照合した。各候補のCPU＋JUCE、CPU＋HAL、GPU＋JUCEで演奏SMFと1,152,000 framesの演奏PCMが一致し、現行C++ Releaseの範囲WAVとも照合した。 [StageのGUI収録と比較](../development/c-prototype-angle-2026-11-28.md#stageのgui収録と現行releaseの範囲wav) · [256 framesの追試](../development/c-prototype-angle-2026-11-28.md#stageの256フレーム追試)

`relocated-11` でC版をCore MIDIへ切り替え、CPU＋HALの48 kHz／256・512 framesで仮想ポートの送受信、再生・停止・再開、ポート削除と同じIDでの再接続、全16チャンネルの消音を確認した。Stage先頭のNote Onのパケット時刻は、HALコールバックのPCM出力予定時刻から0.826～1.165 ms後（256）と0.811～1.202 ms後（512）だった。 [Core MIDIの実施記録](../development/c-prototype-core-midi-2026-11-28.md)

`relocated-12` のCPU＋HALで、48 kHz／512 framesの集約装置の削除・再作成による出力復帰と、macOSの既定出力変更への追従を確認した。機器変更で停止・MIDI消音し、復帰後に同じプロセスでStageを再演奏した。VST3とAUv2の割り当てと状態を引き継ぎ、再保存値と再演奏のWAVを照合した。 [HAL切替・プラグイン復帰の実施記録](../development/c-prototype-hal-recovery-2026-11-28.md)

クリーン構成のmacOS arm64 Release `relocated-13` を別展開した。CTestは157件成功。CPU＋HAL、GPU＋HAL、CPU＋JUCEを48 kHz／256・512 framesで通常GUIから実行し、6試行でStageのWAV／SMFと仮想Core MIDIの68イベントを基準と照合した。同じ候補で、ウィンドウの1倍・2倍切替、両描画とGPU初期化失敗後のCPUでのEditPosition、2文書の操作、名前欄と複数行Scriptの実機IME、HALの出力復帰とプラグイン状態、仮想MIDIの送受信・出力時刻・消音を確認した。Close Studyは現行C++ ReleaseとCPU・GPUの3組で、閉鎖時の保存・破棄後のSGP、日本語名の保存と別プロセスでの復元を照合した。 [クリーンReleaseの実施記録](../development/c-prototype-clean-release-2026-11-28.md)

同じ候補でHDMI接続のEV2785をHAL出力に指定し、48 kHz／256・512 framesでStageの再生・停止・再開と仮想MIDIの時刻を追試した。最初の256 framesでは再生前に期限超過1件、再試行では両フレーム条件とも0件だった。実機ループバックの手順は仮想ポートで予行済み。 [追試結果と再開手順](../development/c-prototype-clean-release-2026-11-28.md#15時台のhdmi出力追試と実機ループバックの準備)

同候補のCPUとANGLE MetalをRetina 2倍の900／1280 ptで画素照合し、配色、SVG、日本語ラベル、曲線の向き、ノートのクリップを確認した。実音試験の録音補助ツールはWAVの終端処理と変換を自己試験済み。 [画素照合と実施記録](../development/c-prototype-clean-release-2026-11-28.md#ウィンドウ文書日本語ime)

GLES無効の固定版ReskiaでCPU専用Releaseを別に作り、展開後の既定起動、明示CPU、900→600→1280 ptのレイアウトと入力位置、`EditPosition` の編集、保存と別起動、HALコールバック上の再生・停止を確認した。保存したSGPは現行C++ Releaseと全バイト一致した。C ABIの2文書回帰試験を追加し、CPU専用とANGLE有効のRelease構成でCTestが各158件成功した。この回帰試験と統合候補の比較素材を文書・音楽処理のC移植へ引き継ぐ。 [CPU専用Releaseの実施記録](../development/c-prototype-clean-release-2026-11-28.md#gles無効のcpu専用release) · [C移植への引継ぎ](../development/c-prototype-clean-release-2026-11-28.md#文書音楽処理のc移植への引継ぎ)

同じCPU専用候補のRetina 2倍・900／1280 ptで `relocated-13` のCPU描画と画素照合した。`Stage` は48 kHz／256・512 framesで、WAV・SMFと仮想Core MIDIの68イベントを基準と照合した。 [画素とStageの実施記録](../development/c-prototype-clean-release-2026-11-28.md#gles無効のcpu専用release)

実機試験の予行として、48 kHz／256・512 framesの仮想MIDIポートで、演奏中に入出力が同時に消失した際の停止・消音、同一プロセスでの再接続、手動再開後の送受信を確認した。音響試験用のStageはHAL・JUCEのアプリ内収録を基準WAVと照合し、収録後の解析を既存録音と異常を入れた複製で確認した。これらの結果はソフトウェア検証と実機試験の準備の証拠として引き継ぐ。 [後続の実機受入](#後続の実機受入)

## 6. 受入条件と照合先

| 計画の条件 | 照合結果 |
| --- | --- |
| 第1節のビルド入口と比較基準 | C試作単独、および既存デスクトップ・Rust試作の互換構成を確認。ANGLE統合候補を再展開し、署名、基準ソースとの差分と追加ソース、26件の比較入力、現行C++ ReleaseのSHA-256を照合した。 [統合Release](../development/c-prototype-clean-release-2026-11-28.md) · [再展開](../development/c-prototype-clean-release-2026-11-28.md#angle統合候補の再展開) |
| 第1〜3節の描画と `EditPosition` | CPU専用とANGLE統合の両Releaseで確認。ANGLE Metal実ウィンドウの描画・表示倍率、CPU切替と確定した保存物を照合した。Reskiaのpbuffer試験も記録済み。 [CPU専用Release](../development/c-prototype-clean-release-2026-11-28.md#gles無効のcpu専用release) · [ANGLE Metalとpbuffer](../development/c-prototype-angle-2026-11-28.md#描画とgui) |
| 第1節の `Close Study`、IMEとプラグイン | 文書の切替・閉鎖・フォーカス、実機IMEと保存、VST3／AUv2のGUIと状態復元を統合候補で照合した。Alpha再生中に名前欄のIMEを操作し、CPUとANGLE Metalで候補位置、演奏と編集の対象、保存結果を照合した。 [ウィンドウ、文書、日本語IME](../development/c-prototype-clean-release-2026-11-28.md#ウィンドウ文書日本語ime) · [演奏中の名前欄](../development/c-prototype-clean-release-2026-11-28.md#演奏中の名前欄と日本語ime) · [機器復帰とプラグイン](../development/c-prototype-clean-release-2026-11-28.md#機器の復帰と共通ホスト時計) |
| 第1・3節の `Stage` と音声・MIDI | 48 kHz／256・512 framesでWAV／SMF、HALと仮想MIDIの時刻、停止時の消音と復帰を照合した。 [Stageの比較](../development/c-prototype-clean-release-2026-11-28.md#stageの描画出力比較) |
| 第4節のC移植への引継ぎ | C ABIの2文書試験で保存失敗後の再試行と欠落参照の復帰、混在拍子のグリッドとスナップを確認した。編集・履歴・保存データと `Stage` のイベント時刻・PCMを移植後の照合基準に使える。 [C移植への引継ぎ](../development/c-prototype-clean-release-2026-11-28.md#文書音楽処理のc移植への引継ぎ) · [混在拍子のTimelineとスナップ](../development/c-prototype-clean-release-2026-11-28.md#混在拍子のtimelineとスナップ) |

### 後続の実機受入

以下の2項目は、ユーザーから対象項目の再開指示を受けるまで「未検証・延期」とする。実機試験のための機材確認や予備確認は、対象項目の再開時に行う。再開した項目は展開候補 `relocated-13` と保管済みの入力・手順を使い、機材・入出力経路、候補の署名、実行ファイルと入力のSHA-256を照合してから実施する。各項目の状態は、その項目の試験結果に基づいて更新し、試験した候補と条件を記録する。 [保管先からの復元](../development/c-prototype-clean-release-2026-11-28.md#保管先からの復元)

| 実機試験 | 状態 | 再開して確認する内容 |
| --- | --- | --- |
| 物理MIDIの送受信・切断復帰 | 未検証・延期 | MIDI OUTをINへ戻す配線で、Stageを48 kHz／256・512 framesで演奏する。入出力とその時刻、演奏中の切断時の停止、再接続と手動再開後の送受信、停止時の消音を記録する。 [実機のループバックと切断・復帰の手順](../development/c-prototype-clean-release-2026-11-28.md#midi入出力が同時に消失する試験の予行) |
| 実音の録音・聴取 | 未検証・延期 | 音響試験用Stageを同じ出力装置と音量でHAL・JUCEから演奏し、マイクで録音する。録音とログを照合し、再生・停止・再開の前後と解析で検出した箇所を聴取する。 [音響録音・解析・聴取の手順](../development/c-prototype-clean-release-2026-11-28.md#音響試験用stageの収録と解析の準備) |

Release候補、比較入力と実機試験の補助ツールはCT2000X8に保管済み。保管したZIPを別の作業領域に復元し、C版の署名と256 framesの仮想MIDI予行、録音補助ツールの自己試験を確認した。 [保管先からの復元](../development/c-prototype-clean-release-2026-11-28.md#保管先からの復元)

## 7. 機材を待たずに進めるC移植

移植前の比較基準は現行C++ ReleaseとANGLE統合候補 `relocated-13`。検証済みの入力・保存物・PCMを再利用し、移植で変更した処理を小さく差し替える。移植中の候補には個別に実行ファイルと出力のハッシュを記録する。 [保管先からの復元](../development/c-prototype-clean-release-2026-11-28.md#保管先からの復元) · [比較素材と移植の引継ぎ](../development/c-prototype-clean-release-2026-11-28.md#文書音楽処理のc移植への引継ぎ)

| 順序 | 次に行う作業 | 通過条件 |
| --- | --- | --- |
| 1. 時刻・拍子（通過） | `music` の時刻・拍子を扱う処理から、Timelineのグリッド境界とスナップに使う範囲をC17へ移す。`prototype_grid_lines` と `prototype_snap_sequence` を通じてCアプリの通常の表示・編集経路につなぎ、同じ入力を既存C++処理と比較する。 | 4/4と6/8、拍子の切替前後、グリッド・拍・小節境界で時刻とスナップ結果が一致する。GUIなしのC ABI回帰に加え、`EditPosition` と `MixedRulers` のドラッグ、Undo／Redo、保存・別起動を照合した。 [時刻・拍子の移植と検証](../development/c-prototype-c17-meter-2026-11-28.md) |
| 2. 和声（通過） | コードによるVariation分類と、Music ValueとMIDI音高の相互変換をC17へ移し、通常の編集・再生経路につないだ。 | 対象の和声変換・生成結果とイベント時刻、固定Seedでの再生成を照合した。ヘッドレスの編集後のSTPと、展開候補 `c17-music-value` のGUI再生で得たSMFとPCMを移植前と照合した。 [Variation分類の移植と検証](../development/c-prototype-c17-harmony-2026-11-28.md) · [Music Valueの移植と検証](../development/c-prototype-c17-music-value-2026-11-28.md) |
| 3. 形式・文書・再生（進行中） | `formats`、`project`、`engine` の順に移植範囲を広げる。展開候補 `c17-riff` でRIFFのチャンク境界とパディング、`c17-smf` でSMFの可変長整数、`c17-wav` でWAVのヘッダーとステレオPCM、`c17-atomic` で一時ファイル処理と原子的置換、`c17-references` でProject参照と欠落参照の復旧、`c17-history` でUndo／Redoと保存チェックポイント、`c17-playback-clock` でMusic TimeとClock Timeのフレーム変換を照合した。展開候補 `c17-event-order` で同じフレームの制御・Note Off・Note Onの順序、Music TimeとClock Timeが混在する再生とSegmentRefの配送、起動・ループ境界での再演奏を照合した。展開候補 `c17-shared-clock` で共有テンポを受けてテンポ区間をまたぐ再生位置とMusic Time・Clock Timeの時計の更新を照合した。展開候補 `c17-loop-boundaries` で有限・無限ループの境界、子Segmentの復元、ループ後のTransitionと元の演奏を停止したあとのEndingの起動時刻を照合した。展開候補 `c17-channel-routing` でMuteとPChannel再割り当ての検索、重なるグループと同時刻の変更順、共有Muteの配送先とNote Offを照合した。展開候補 `c17-automation-curves` でMIDIコントローラーの種類・値域、CC・Parameter曲線の形状と端点、Velocity Toolの発音とAudioPathのEchoを照合した。展開候補 `c17-midi-controller-events` で曲線のサンプリング時刻、Reset、RPN／NRPNのデータ順、SMFの書き出しと再生のMIDI・PCMを照合した。展開候補 `c17-smf-events` で、SMFトラックのランニングステータス、メタイベント・SysEx、End of Trackと不正入力の境界、GUIからの取込み・保存と再書き出しを照合した。展開候補 `c17-smf-writing` でSMFトラックのイベント書き出しとPPQ換算を照合した。展開候補 `c17-smf-container` でSMFの `MThd`／`MTrk` ヘッダーと未知チャンクの範囲、通常GUIでの取込み・再書き出しと回帰を照合した。`c17-sequence-records` で `evtl`／`curl` のstride、ノートとMIDI、オフセット、release velocity、曲線、未対応値と不正レコードの読み取りを照合した。`c17-sequence-writing` で同じレコードの書き込みを移し、拡張バイト、論理時刻とオフセット、編集後のSGP・SMF・PCMを照合した。次はTempoの `tetr` とTime Sigの `tims` を移し、同時刻の優先順位、拍子切替後のグリッド、保存と再生時刻を照合する。 | RIFF／SMF／WAVの保存内容、文書の履歴・参照・保存と再読込、保存失敗後の再試行、再生のイベント時刻とPCMを、変更した範囲に応じて照合する。 [RIFFの移植と検証](../development/c-prototype-c17-riff-chunk-2026-11-28.md) · [SMFの移植と検証](../development/c-prototype-c17-smf-vlq-2026-11-28.md) · [WAVの移植と検証](../development/c-prototype-c17-wav-encoding-2026-11-28.md) · [保存処理の移植と検証](../development/c-prototype-c17-atomic-save-2026-11-28.md) · [Project参照の移植と検証](../development/c-prototype-c17-project-reference-2026-11-28.md) · [編集履歴の移植と検証](../development/c-prototype-c17-document-history-2026-11-28.md) · [再生フレーム変換の移植と検証](../development/c-prototype-c17-playback-clock-2026-11-28.md) · [再生イベントの順序と配送の移植・検証](../development/c-prototype-c17-playback-event-order-2026-11-28.md) · [共有テンポによる再生位置の移植・検証](../development/c-prototype-c17-shared-clock-2026-11-28.md) · [ループ境界とPlay Markerの移植・検証](../development/c-prototype-c17-loop-boundaries-2026-11-28.md) · [MuteとPChannel再割り当ての移植・検証](../development/c-prototype-c17-channel-routing-2026-11-28.md) · [MIDIコントローラーとParameter曲線の移植・検証](../development/c-prototype-c17-automation-curves-2026-11-28.md) · [MIDIコントローラーイベントの移植・検証](../development/c-prototype-c17-midi-controller-events-2026-11-28.md) · [SMFトラックのイベント読み取りの移植・検証](../development/c-prototype-c17-smf-events-2026-11-28.md) · [SMFイベントの書き出しとPPQ換算の移植・検証](../development/c-prototype-c17-smf-writing-2026-11-28.md) · [SMFコンテナの移植・検証](../development/c-prototype-c17-smf-container-2026-11-28.md) · [Sequenceレコード読み取りの移植・検証](../development/c-prototype-c17-sequence-records-2026-11-28.md) · [Sequenceレコード書き込みの移植・検証](../development/c-prototype-c17-sequence-writing-2026-11-28.md) |

各項目は実装、必要なビルド、直接影響するテストと操作の確認、結果の記録まで進める。表の通過条件は今回の結果と引き継いだ合格結果を使って判定する。ある項目に必要なソフトウェア依存や比較素材がそろわない場合は、未検証の範囲と再開条件を記録し、独立して進められる次の項目に着手する。 [変更ごとのテスト](#変更ごとのテスト)

節目では通過した段階、候補、実施したテスト、参照した過去の結果、次の作業を実施記録に残し、計画書の再開点を更新する。第2節のClay移行と第7節の全段階を通過したら第8節へ進む。着手できる項目をすべて進めても未完了のソフトウェア項目が残る場合は、その項目と再開に必要な条件を記録する。物理MIDIと実音の「未検証・延期」は第6節の残件として引き継ぐ。 [後続の実機受入](#後続の実機受入)

## 8. 終盤の統合監査

第2節のClay移行、第7節のC移植と、それぞれの変更に直接関係するテストがそろった時点で、監査候補のソースと依存を固定する。macOS arm64のCPU専用・ANGLE統合Releaseをクリーン構成でビルドし、別展開して起動する。合格済みのケースも含め、以下を監査候補でまとめて確認する。

- CPU専用・ANGLE統合の構成、ビルドと全件のCTest。C ABIの編集、保存失敗後の再試行、欠落参照の復帰を含める。
- `EditPosition` と `Close Study` の編集・履歴・保存・別起動、Retina 2倍の900／1280 ptの表示と入力位置、ANGLE MetalとCPUへの切替、日本語IME、VST3／AUの発音・状態復元・フォーカス。
- `Stage` の48 kHz／256・512 framesで描画・音声経路を一条件ずつ替え、HALコールバック上の発音と出力復帰、音声と仮想MIDIのホスト時刻、処理期限超過・欠落、停止時の消音、WAV／SMFと仮想MIDIの送受信・切断復帰を照合する。 [受入条件と照合先](#6-受入条件と照合先)

候補と比較入力・条件・判定を実施記録に残す。監査で修正が入ったら、失敗項目と修正が直接影響する項目を修正候補で確認し、影響のない結果は監査で実行した候補にひも付けて引き継ぐ。ソフトウェアの受入条件がそろった時点で監査を通過とする。物理MIDIと実音の試験は第6節の再開条件に従う。 [後続の実機受入](#後続の実機受入)
