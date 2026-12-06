# ToolGraphのPChannel Group一覧

## 描画と候補

ToolGraphのPChannel Group一覧は、背景・枠・行の選択と文字を固定Reskiaで描き、AppKitの専用NSViewへ提示する。縦スクロールバーは `NativeScrollbar` と既存のReskia矩形・SVGを使う。行位置、クリック・キー選択、行のAXとツールチップの内容、割当表とのスクロール同期は既存ホストから受け取る。文書を更新したとき、選択が変わったとき、スクロールしたときに専用面を更新する。親窓の診断PNGは同じAppKitビューを撮影する。[一覧の実装](../../apps/desktop/src/editors/ToolGraphEditor.cpp#L96) · [行のReskia描画](../../apps/desktop/src/appearance/ChoiceListPaint.cpp) · [バーの提示](../../apps/desktop/src/appearance/NativeScrollbar.cpp)

比較候補の実行ファイルは `e214fadb5d03b924d17b7af530a1eec286c6b6b43fbcb246b44951a804f5fd50`。標準Releaseから作成したad hoc署名済みarm64 ZIPは `44a68ee3d307849bc7e7113e38d3235a21d65b30b1051642fd922811768dc2f8`、空の場所へ展開して起動した実行ファイルは `3750e32cc1a394dabbb82d699734af1deca5d4b23a048bba6388f9d6eee8acf7`、Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開後に `codesign --verify --deep --strict` を実行した。標準Releaseの全160 CTestとReskia無効の比較構成の全159 CTestが通過した。[展開候補・署名・ハッシュ・CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/toolgraph-pchannel-groups-native/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/toolgraph-pchannel-groups-compat-ctest.log>)

標準Releaseではグループ行のJUCE描画コールバックが空になり、旧グループ一覧の行を描く経路の文字列は実行ファイルに0件。通常ログに出る `ToolGraph palette rows` は別の一覧に対応する。行・バーの独立ラスタのコンパイル依存にJUCEは0件。ホストの未stripシンボルと動的依存も採取した。[候補の静的監査](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/toolgraph-pchannel-groups-native/>) · [通常ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/groups-verified-new-en-toolgraph-visual/visual/runtime.log>)

## 素材・入力と画素

比較素材は `Container ToolGraph Proof.pro`（`6aebb1dced38a4d164833eb03b2f507edd99b41a1ac4e3111462f2956713312a`）と、48グループを登録した `Velocity Order.tgp`（`cfc79d9bf9d6299c3a6602897cc5d111f002ac4ef987950e76dc2f880e83a035`）。別々の作業コピーを `--open`、`--ui-settings`、`--monitor-probe` で起動した。英語1280 ptの設定は `392c993607ce41fa92bd6143e517144c077777987e886e4b46cda648fe05251a`、日本語900 ptは `2bbb65eb0791a16225ce52971d6db0381974108c84b46e86f5f83fe59186f2ed`。画面比較では両候補に機器照会を省く外部の診断ライブラリを適用した。[全素材のSHA-256](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-group-scroll-material.json>) · [通常操作と再現スクリプト](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-groups-accept.zsh>)

Treeから `Velocity Order.tgp` を開き、All PChannelsの選択、下キー、Shift＋下キー、Command＋Aを比較した。ホイールで一覧から下へ、割当表から上へ戻し、End／Homeも確認した。英語2×のAXでは、先頭が両方ともy座標192 pt、一覧を下へ移したときのグループ6が216 pt、末尾のグループ48が741 ptで一致した。48のダブルクリックからAdd/Remove PChannelsを開き、Escで元の一覧に戻ると、Project一式のハッシュが一致した。[先行候補の画面・AX・同期座標](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/groups-verified-old-en-toolgraph-visual/visual/>) · [移行候補の画面・AX・同期座標](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/groups-verified-new-en-toolgraph-visual/visual/>)

英語2×の一覧は163×573 pt、表示行143×22 pt。初期のAll PChannelsの文字幅は両候補133 px、高さは16→17 px。初期の行領域326,612画素中3,981に差があり、最大RGB差は192だった。バー領域41,112画素は初期、複数選択、ホイール、末尾、先頭復帰で差が0件だった。[画素・文字幅・選択色の計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/groups-en2-initial-metrics.json>)

バーの下矢印のクリックと長押し、つまみの押下とドラッグも比較した。長押しの解放後はグループ16が両ペインでy座標236 pt、つまみを末尾に移すとグループ48が741 ptで一致した。矢印ホバーとクリック、つまみ押下・ドラッグ・解放の各バー領域の画素差は0件。長押しで繰り返し移動するため、押下の撮影を含む手順では、解放後に表示された行の位置を照合した。[先行候補のバー操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-groups-bar-retry-old-en-toolgraph-visual/visual/>) · [移行候補のバー操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-groups-bar-retry-new-en-toolgraph-visual/visual/>)

日本語900 pt・2×の一覧は139×406 pt。先頭の文字幅は133 pxのままで、行領域192,304画素中2,748に差があった。1×の同じ文字幅は日英とも67 pxで、差のある行画素は英語1,625、日本語1,127。全倍率で、グループと割当ボタンのAX位置、選択と往復スクロールを照合した。ツールとグループが0件のTGP（`13bde9a09b763f281279eeaf377abf0bd3f2c065b7468a5272fd2a8ef6d6825f`）でも一覧の空欄と枠を表示した。[日英と倍率別の全画面・AX計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-groups-matrix-pixels-and-ax.json>) · [空一覧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-groups-matrix-new-empty-en-toolgraph/empty/>)

## 保存・別起動と診断

候補ごとの作業コピーでグループ48を開き、Addで49を加えてOKを押すと、一覧と割当表に48–49が表示された。Undoで元のTGP、Redoで編集後TGPとそれぞれ全バイト一致し、別プロセスで48–49を再表示した。保存TGPは両候補とも `87cd725e91440af9ef0e567866690656fccfa433bc5d1720356af6b91f4650cf`。独立RIFF照合では、48番目のグループの値だけが変化した。[編集とUndo／Redo](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-groups-matrix-new-edit-en-toolgraph/edit/>) · [別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-groups-matrix-new-restored-en-toolgraph/reopen/>)

末尾を表示して採取した `--snapshot` のAppKitコンテンツPNGは2560×1580 px、SHA-256は `3e2e9fd11e8be5eb538eda6d867e760594efc4f50aa8f1e17bc3fb366ba6e300`。通常の画面画像と同じ一覧領域を切り出して比較したときの最大RGB差は15。初回の強制失敗では一覧にAppKitの状態表示「!」が出た。Reskiaの再描画後に編集して保存し、通常時と同じ診断PNGとTGPを得た。同じ画面の2×→1×→2×の強制失敗では前のReskiaフレームを保持し、復旧後はAXと一覧373,596画素が往復前と一致した。復旧後の編集・保存でもTGPは通常時と一致した。[診断と通常画像の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/groups-diagnostic-metrics.json>) · [初回失敗の画面と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-groups-matrix-initial-en-toolgraph/edit/>) · [倍率往復のログと保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-groups-matrix-resize-en-toolgraph/edit/>)

0〜3,072 tickを48 kHzステレオ・96,000フレームで書き出した。両候補の編集前後4本のWAVは全バイト一致し、SHA-256は `12ad8f006c36f7022b2f629fa9354696828a592d22ed2a31bb9777617093bf6e`。MacBook Proのスピーカーの実機Core Audioでは、移行候補で48 kHz、257コールバックと有音53,716フレームを計測した。停止後のピークは両候補とも2回とも0だった。物理ディスプレイ間の移動と音響録音は統合試験で追う。[RIFF・WAV・実機Core Audioの結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-groups-matrix-audio/summary.json>)

## 2026-12-05の独立PChannel Group一覧

独立ToolGraphのPChannel Group一覧をAppKitの子文書に直接載せた。選択、削除キー、文脈メニュー、縦スクロールの位置を割当表の既存入力と接続した。48グループの `Velocity Order.tgp` で一覧側のホイールの移動量は英語・日本語の独立と先行 `752a123b…` で108 ptだった。割当表側から先頭への復帰とEnd／Homeの行位置も両ペインで一致した。日本語900 pt・1×では一覧の初回描画失敗から復旧した。空の一覧で右クリックからInsert PChannel Groupを開き、Esc後に一覧へ戻ることを確認した。通常のグループ編集の取消し後もAXフォーカスは一覧へ戻った。[一覧と割当表の実装](../../apps/desktop/src/editors/ToolGraphEditor.cpp) · [日英・共有の操作記録](../../local/juce-retirement-dec01/appkit-native-toolgraph-groups-proof.2TBgjk/)

英語1280 pt・2×の初期、複数選択、全選択、両方向のホイール、EndとHomeで、一覧本文326,040画素ずつが先行と一致した。スクロールバー領域43,320画素の差分は3,314〜4,958画素だった。グループ48へ49を加えて保存したTGPは先行と全バイト一致し、Undo／Redoと別起動も照合した。SHA-256は `87cd725e91440af9ef0e567866690656fccfa433bc5d1720356af6b91f4650cf`。同じ保存状態から0〜3,072 tickの96,000フレームを48 kHzのWAVへ書き出し、先行と全バイト一致した。候補のCore AudioコールバックでDLS 21,504フレームと、2回とも停止後のピーク0を確認した。[画素差](../../local/juce-retirement-dec01/appkit-native-toolgraph-groups-proof.2TBgjk/group-pixel-comparison.tsv) · [範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-native-toolgraph-groups-proof.2TBgjk/audio/report.json)

arm64実行ファイルのSHA-256は `edbca810b50400e9faf64833471feaddaa15e212f20f7c48e46db5834229da84`、ZIPは `0fc8da9960bffc255d1cebf4c07afe04fc4acdf26b1d72b0c1e26e683c375218`、実行ファイルの `__text` は `7e0c29ef551f5c52a49b7c0afa46dea8f48937e942097be7c9f60f444f35a78c`。標準160件と比較159件のCTestが通過した。製品74オブジェクトのJUCE描画・文字・画像への直接参照、描画140オブジェクトのJUCEヘッダー依存、製品81オブジェクトの旧コマンド型参照は各0件。標準の `juce_graphics` 18入力と `juce_gui_basics` 5入力を引き継ぐ。候補268ファイルと資料335ファイルをアーカイブし、ハッシュと展開アプリの署名を照合した。[署名候補と監査](../../local/juce-retirement-dec01/appkit-native-toolgraph-groups-signed.NHCjDX/) · [保管台帳](../../local/external-storage/juce-retirement-native-toolgraph-groups-2026-12-05.tsv)

## Tool Paletteの比較基準

次のTool Paletteは、48グループを追加する前の `Velocity Order.tgp`（`ed2ae6ff33b669035cbfad286624f18d42186f03b11272a8950fea1aaffb5682`）をTreeから開く。候補 `3750e32c…`、英語1280 pt・2×で、PaletteのVelocity Toolを割当表のTool 1／PChannel 1へドラッグした。行のドラッグ像を163×22 ptの別窓で採取した。枠外でのリリースとEscでは元の2ツールと入力ハッシュを保持し、割当表内で放すと先頭列にVelocity Tool 3が追加され、PChannel 1はOnとなった。保存TGPのSHA-256は `4252000392d348f332979db1654b9b8d055d41c43a47ce40bbe98f9a9f2d2030`。[ドラッグ像・取消し・確定と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-palette-baseline-en-toolgraph-visual/visual/>) · [再現スクリプト](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-palette-baseline.zsh>)

## Track Surveyの起動

同じ展開済みの候補で `Producer Research.pro` の作業コピーを開き、セグメント窓とPrimary SegmentにTrack Surveyが表示されることを確認した。[起動記録と実行ファイル・素材のSHA-256](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/current-track-survey.XlGpwXn3/>)
