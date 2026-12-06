# ToolGraphの割当表と列操作

ToolGraphの割当表を共用の行・列とスクロールに接続した。Toolの見出し、列幅変更、ドラッグ位置の表示、PChannelの割当ボタンをReskiaで描く。割当ボタンのAX名と左右ペインの縦位置同期を維持し、Toolの並べ替えを既存の履歴と保存へ渡す。[割当表と列の実装](../../apps/desktop/src/editors/ToolGraphEditor.cpp) · [共用の列と行](../../apps/desktop/src/appearance/NativeSelectionList.h)

署名済みarm64実行ファイルのSHA-256は `ad674a1cb089cf0b3c18c0f5b5556333165a30190bca438a779fdcf160add998`、ZIPは `8286859acdefcc7d939e33a4dfc95c1560b500f30cda4001b854f7118e9503e9`。標準160件、比較159件のCTestが通過した。標準で `TableListBox` と `ListBox` を直接生成する翻訳単位は0件。描画専用61オブジェクトのJUCEヘッダー参照は0件で、リンクには `juce_graphics` 18件、`juce_gui_basics` 5件が残る。[署名候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-toolgraph-matrix-table-signed.XeXHXy/)

`Container ToolGraph Proof.pro` の `Velocity Order.tgp` で、列ドラッグの確定・Esc・枠外ドロップ・Undoと列幅118→153 ptを先行 `388e5d57…` と照合した。7状態の見出しと先頭セル各63,248画素、幅変更前後の各72,628画素が一致した。列変更後のTGPは英語2×と日本語1×で `d7639b61b65bc2b4fa55aa590bd5653759d0b59d0e39dfd2b2cd276509059814` と一致した。別起動で列順を表示し、二つのToolを削除した空表からUndoで復元した。日本語1×では見出しの初回描画障害から復旧して保存した。[画素・AX・保存の照合](../../local/juce-retirement-dec01/appkit-toolgraph-matrix-table-proof.ygmyEW/)

48グループの素材では、複数選択と全選択、左右のホイール、End／Homeで両ペインの行位置を確認した。各7状態でグループ側372,292画素、割当側560,736画素が先行と一致した。グループ6の表示位置は216 pt、グループ48は741 pt。Add/Remove PChannelsをEscで閉じると入力TGPと一致した。Tool PaletteからドラッグしてEscと枠外で取り消し、割当内に落とすとVelocity Tool 3が追加された。保存TGPは先行のPalette試験と同じ `4252000392d348f332979db1654b9b8d055d41c43a47ce40bbe98f9a9f2d2030`。この候補の音声は統合試験に引き継ぐ。[画素とTGPのハッシュ](../../local/juce-retirement-dec01/appkit-toolgraph-matrix-table-proof.ygmyEW/matrix-comparisons.txt) · [先行のPalette試験](macos-juce-retirement-toolgraph-pchannel-groups-2026-12-01.md#tool-paletteの比較基準)

署名候補265ファイルと実行資料293ファイルをCT2000X8に保管し、ハッシュと展開後の署名を検証した。[保管台帳](../../local/external-storage/juce-retirement-toolgraph-matrix-table-2026-12-04.tsv)

## 2026-12-05の独立割当セル入力

独立ToolGraphの割当セルを子文書のAppKitビューに接続した。クリック、ドラッグして別セルで放したときの取消し、Tab／Shift＋Tab・矢印での移動、Space／Returnでの変更、右クリックとAXをAppKitが扱う。列と行のスクロールは共用表に渡す。列見出し、スクロールバーと独立方式のセル配置には共用のホストを使う。[AppKitセル入力](../../apps/desktop/src/appearance/AppKitAssignmentCells_mac.mm) · [ToolGraphの接続](../../apps/desktop/src/editors/ToolGraphEditor.cpp)

ad hoc署名済みarm64 ZIPを新規展開し、署名を検証した。実行ファイルSHA-256は `c6e89c75dadf6536c30e7605e067c27d0c8a56a715d637afe69e47f6f8a620bd`、ZIPは `bbd7ac12305f5b909f33cfad66965fde8646348eb35f46b57faa53a9609868b8`、再リンクと一致した `__TEXT,__text` は `535d1daf33020ceee0d45a65dcc0811f6767848558534590c607a8f4c5721dbd`。標準160件、比較構成159件のCTestが通過した。74製品オブジェクトの描画・文字・画像への直接参照、141ラスタ依存ファイルのJUCE参照、81オブジェクトの旧描画コマンド型は各0件。リンクに `juce_graphics` 18、`juce_gui_basics` 5入力が残る。[展開候補と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-toolgraph-assignment-input-accepted.AWS1F3/package/>)

`Velocity Order.tgp` のVelocity Tool 1／PChannel 1をOffからOnにした。独立の英語1280 pt・2×、日本語900 pt・1×と共有の英語2×で、保存TGPは先行 `f77a4c13…` と全バイト一致し、SHA-256は `2e87fa8349e836eb9eb3a2e66b847e633668028c3c975bef19c1733b775566ff`。Undo／Redoと別起動で同じ値を復元した。英語の初期・変更・Undo・Redoで並んだ2セルの各10,384画素は先行と一致した。日本語では割当表の初回描画失敗後に保存まで行った。別の試行でキー操作とメニュー、Tool Propertiesから元の `AXButton Velocity Tool 1 / 1 / Off` への復帰を確認し、Project全体の入力と終了時のハッシュを照合した。[日英・共有・別起動・キーと画面の証拠](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-toolgraph-assignment-input-accepted.AWS1F3/live/>)

Partialの素材でVelocity Tool 2のPChannel 1–2をOnにした保存TGPは既存の比較値 `79e19381689c9bbe0f849cc3a54ebea4ef0a4f78bbe5ac6fa167de439f6949f1` と一致した。10列でつまみの左右移動と10列目のOn／Offを、48グループで両側からの縦移動とHome／Endを照合した。0〜3,072 tickの範囲WAVは48 kHz・96,000フレームで、SHA-256 `12ad8f006c36f7022b2f629fa9354696828a592d22ed2a31bb9777617093bf6e` が先行と一致した。48 kHzのCore Audioは274コールバック、初回DLS出力22,528フレーム、2回の停止後のピークはともに0だった。[範囲WAVとCore Audio](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-toolgraph-assignment-input-accepted.AWS1F3/live/audio/report.json>)

## 2026-12-05の独立割当セルの配置と描画

独立方式では行と列の位置をレイアウトから取得し、同じセル矩形をReskiaの描画、AppKitの操作とAXへ渡す。独立方式の共用表からセルボタンの生成を外した。列見出し、スクロール位置と共有方式のセルには共用表を使う。[配置と描画の実装](../../apps/desktop/src/editors/ToolGraphEditor.cpp)

ad hoc署名済みarm64候補を新規展開して署名検証した。実行ファイルSHA-256は `e3350b777ab10ba8f79b8f5be6b95c78533033f25eddafd82d43faa5bb1adf3f`、ZIPは `c12ceafd2e47c46c44a8ef0a5da46ea2d4b38e85c12dfe877b7051f5e6107827`、監査用再リンクと一致した `__TEXT,__text` は `0b6be13cf0380213e96fa50cb187120655f4d381b5a4e332b520a98bef84d9af`。標準160件と比較構成159件のCTestが通過した。74製品オブジェクトの直接描画参照、141ラスタ依存ファイルのJUCE参照、81オブジェクトの旧描画コマンド参照は各0件。残るGUIリンクは `juce_graphics` 18、`juce_gui_basics` 5入力。[展開候補と依存監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-toolgraph-assignment-geometry-accepted.0dVHEp/package/>)

英語2×と日本語1×、共有英語2×で割当、Undo／Redoと別起動、ドロップ、キーとPropertiesのフォーカス復帰を再試験した。初期・変更・Undo・Redoで2セルの各10,384画素が先行 `c6e89c75…` と一致し、保存TGPも `2e87fa8349e836eb9eb3a2e66b847e633668028c3c975bef19c1733b775566ff` で一致した。Partialと10列目、48グループの縦位置連動を確認し、PaletteのドロップによるTGPは `4252000392d348f332979db1654b9b8d055d41c43a47ce40bbe98f9a9f2d2030` と一致した。日本語では初回の割当面の障害から復旧して保存した。先行と同じ48 kHz・96,000フレームの範囲WAVを出力し、Core Audioでは282コールバック、初回DLS出力12,288フレーム、2回のStop後のピーク0を確認した。[画面・保存・音声の証拠](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-toolgraph-assignment-geometry-accepted.0dVHEp/live/>)

## 2026-12-05の独立割当表スクロールバー

独立ToolGraphの割当表で横・縦のスクロールバーをAppKitの直接入力へ接続した。横20 pt・縦22 ptの行送り、つまみ、AXの値を共用表の表示位置へ渡す。セルとグループからのホイールは既存の表とグループ一覧へ渡し、双方の縦位置連動を保つ。[割当表の接続](../../apps/desktop/src/editors/ToolGraphEditor.cpp) · [AppKitスクロールバー](../../apps/desktop/src/appearance/AppKitHorizontalScrollbar_mac.mm)

ad hoc署名済みarm64候補を新規展開して署名を検証した。実行ファイルSHA-256は `8694f3c21678b3e1d6410aa974a928b435b8ce58062a023c4276d2ae198b1780`、ZIPは `aec32a346c909d118447751a1acb6ba2a55373323ab14189449138a7dd609439`、監査用再リンクと一致した `__TEXT,__text` は `21b3f662ab00beed943489b64da142c7a1aaef67ccca12c0157291899125102e`。標準160件・比較構成159件のCTestが通過した。74製品オブジェクトの直接描画参照、141ラスタ依存ファイルのJUCE参照、81オブジェクトの旧描画コマンドは各0件。残るGUIリンクは `juce_graphics` 18、`juce_gui_basics` 5入力。[展開候補・署名と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-toolgraph-assignment-scrollbars-accepted.AS1M7g/package/>)

英語2×の48グループでは縦矢印で0→22→0 pt、つまみで507→0 ptを照合した。10列の横バーでは0→20→0 pt、つまみで439→0 ptを照合した。日本語1×では縦面の初回描画失敗後に矢印とつまみが復旧し、末尾の674 ptから先頭に戻った。表示位置はグループと割当表で同期した。英語2×の初期画面では縦41,112画素、横53,352画素が先行 `e3350b77…` と全て一致した。独立・共有の編集後TGPは `2e87fa8349e836eb9eb3a2e66b847e633668028c3c975bef19c1733b775566ff` で先行と一致した。範囲WAVは48 kHz・96,000フレーム・`12ad8f006c36f7022b2f629fa9354696828a592d22ed2a31bb9777617093bf6e`。48 kHzのCore Audioは275コールバック、初回DLS出力23,040フレーム、停止後のピークは2回とも0だった。[日英の画面・値と保存・音声](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-toolgraph-assignment-scrollbars-accepted.AS1M7g/live/>)

## 2026-12-05の独立列見出しと区切り線

独立ToolGraphの列見出しをAppKitに接続した。列グリップ、ドラッグ、ダブルクリック、右クリックとクリップされた列のAX範囲はAppKitで受け取り、並べ替えと履歴を既存の文書に渡す。共有方式の列ドラッグにもEscを接続した。列見出しにフォーカスを戻し、最後のToolを削除した後もUndoを受け取る。独立方式の二つの区切り線は、AppKitのポインター入力とAXの幅を既存のペイン配置に接続した。Escでドラッグ開始時の配置を復元し、確定時の幅を文書ごとの表示設定に保存する。[列見出し](../../apps/desktop/src/appearance/AppKitTableHeaderInput_mac.mm) · [区切り線と文書の接続](../../apps/desktop/src/editors/ToolGraphEditor.cpp)

署名済みarm64実行ファイルのSHA-256は `356c8760eb09efdcdb494eab8ea103a4fce2ade25d76bc428418cfdc2f23d8e4`、ZIPは `13f0733b93b370f92119ed2b315b5e6d7135251a605d0b818870a56709802f5c`。新規展開後の署名と、監査用再リンクの `__TEXT,__text` の一致を確認した。標準160件・比較159件のCTestが通過した。JUCEの描画・文字・画像への直接参照は74製品オブジェクトで0件、JUCEのヘッダーは142描画オブジェクトで0件、旧コマンド型は81製品オブジェクトで0件だった。`juce_graphics` 18、`juce_gui_basics` 5入力が残る。候補268ファイル、試験資料324ファイルのハッシュを照合してCT2000X8へ保管した。[候補・署名・リンク監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-toolgraph-header-dividers-accepted.Ep0MgQ/package/>) · [保管台帳](../../local/external-storage/juce-retirement-native-toolgraph-header-dividers-2026-12-05.tsv)

独立の英語2×・日本語1×と共有の英語2×で、列の枠外ドロップとEsc、並べ替え、Undo／Redo、保存を試験した。別起動でも列順を確認し、3条件の保存TGPは先行と同じ `d7639b61b65bc2b4fa55aa590bd5653759d0b59d0e39dfd2b2cd276509059814` だった。日本語1×では初回の見出し描画失敗から復旧した。英語2×で幅の118→153 pt、右クリックとTool Propertiesからの復帰、空表から2回のUndoで両Toolの復元も確認した。先行 `8694f3c2…` との見出しと先頭割当行の比較では、初期・押下・移動中を含む6状態で各41,536画素、幅変更後の47,696画素が一致した。解放後の4状態では各19,189画素に差があり、最大のチャンネル差は9だった。[GUI・AX・画素の照合](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-toolgraph-header-dividers-accepted.Ep0MgQ/live/>)

英語2×・日本語1×とも、区切り線のドラッグをEscで取り消す前後で、両方のAXの幅と位置が一致した。左を36 pt動かしてから右を30 pt動かし、英語では193／188 pt、日本語では166／162 ptを保存した。別プロセスで同じProjectを開くと両方の幅を復元した。幅操作前後のProject全ファイルのハッシュは同一だった。列並べ替えの範囲WAVは先行と同じ48 kHz・96,000フレーム、SHA-256は `12ad8f006c36f7022b2f629fa9354696828a592d22ed2a31bb9777617093bf6e`。48 kHzのCore Audioでは274コールバック、初回DLS出力20,480フレーム、停止後のピークは2回とも0だった。[区切り線の復元と音声の証拠](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-toolgraph-header-dividers-accepted.Ep0MgQ/live/>)
