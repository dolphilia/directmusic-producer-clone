# ToolGraphの列見出しとドラッグ像

2026-11-30。ToolGraphの割当表で、列見出しの背景、罫線、文字、ホバー、押下、並べ替え中の半透明像を固定Reskiaの専用 `NSView` に移した。ドラッグ開始時は文書のリビジョンと元の列を保持して列順をプレビューする。確定で既存のMove Toolを呼び、Esc、見出しから離れたドロップ、文書の再表示ではプレビューを戻す。列幅調整、割当セルの入力・AXとレイアウトは既存の表を使う。標準ビルドの列移動をJUCEのスナップショット生成から外し、ドラッグ像はReskiaのアルファ付きレイヤーで同じ見出しの描画を再利用する。空の割当表に出るTool Paletteへの案内も専用面で描く。[ToolGraphの見出しと入力](../../apps/desktop/src/editors/ToolGraphEditor.cpp) · [Reskiaのレイヤー](../../apps/desktop/src/sequence/SequenceRaster.cpp)

## 候補と素材

先行候補は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。試作 `77323bca…` で列操作、画素、共用面の回帰を比較し、照合候補 `36f2bab88d4732bdafdcbf9fe1c1ad2447bcf76258fc705b65ba49fd0dcf6141` で空表の案内の左端を先行候補に合わせた。ad hoc署名arm64 ZIPは `c8a9bc5ac95a42c53567de7d03bfb5807684edf37e1be3916876272930f8bc40`。固定ライブラリは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。空の場所に展開し、署名と標準Releaseの全160 CTestを確認した。Reskiaなしの比較ビルドは159 CTestが成功した。

入力は `Container ToolGraph Proof.pro`（`6aebb1dced38a4d164833eb03b2f507edd99b41a1ac4e3111462f2956713312a`）の `Velocity Order.tgp`（`ed2ae6ff33b669035cbfad286624f18d42186f03b11272a8950fea1aaffb5682`）。Project一式を候補ごとに複製した。AppKit窓・外枠とReskia部品・エディターを有効にし、英語1280 pt（設定 `392c993607ce41fa92bd6143e517144c077777987e886e4b46cda648fe05251a`）と日本語900 pt（設定 `2bbb65eb0791a16225ce52971d6db0381974108c84b46e86f5f83fe59186f2ed`）を同じ物理画面の2×で試験した。Core Audioの機器列挙が応答しないため、両候補に機器照会を省く外部の診断ライブラリを適用した。

証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。照合候補は `toolgraph-heading-empty-inset/`、操作は `document-info-tests/toolgraph-heading-migration.zsh`、採取結果は `*toolgraph-heading-inset*/`。先行候補の操作、画像と保存値は `reference-en-toolgraph-heading-baseline/`。[先行候補の手順](macos-juce-retirement-settings-header-2026-11-30.md#次のtoolgraph見出し)

## 通常操作と編集

1. Projectを開き、Treeから `Velocity Order.tgp` を開く。Velocity Tool 2の見出しを押し、Tool 1より左へ動かす。ドラッグ像の下で通常の見出しが抜け、セルのTool名とOn／Offの状態が列順に追従することを確認する。
2. Escまたは見出しから離れた位置でプレビューを取り消し、元の列順を確認する。通常のドロップで確定する。Undoで旧順序、Redoで新順序を照合し、Command＋Sで保存する。
3. 別起動で2、1の順序と割当セルを確認する。先行候補の保存TGPは `d7639b61b65bc2b4fa55aa590bd5653759d0b59d0e39dfd2b2cd276509059814`。英語・日本語、初回の失敗から復旧した試作で同じ保存バイト列を照合した。試作 `77323bca…` の列幅の比較では、Tool 1の右端を35 ptドラッグし、表示幅118→153 ptを確認した。空一覧は2列をフォームから削除して比較し、Undoで復元した。

英語1280 pt・2×で、`Script Audition Proof.pro`（`0c9d700f4ce75c58f59303c3f9c264ce9e091513d9eb4d6e911bc12114f3cc01`）のTreeから `Scene Arrangement.sgp`（`1c3b5f851b360f358574c93ec8a9a27c9a9d0635f8e57c2bcf4b79bc3c6e1060`）を展開し、組み込みの `ToolGraph: Scene Velocity` を開いた。Velocity Tool 2、Velocity Tool 1、Unsupported Tool 1の3列と割当のAXは先行と一致し、操作前後でProject一式のハッシュを保持した。試作のPNGは `5ff060494ae7af6f06b83551f21090b176341140830f26673c433512e1dea08c`、証拠は `document-info-tests/*-en-toolgraph-heading-embedded-tree/probe/`。組み込みToolGraphの編集・保存とAudioPathから開く入口は後続で照合する。

## 配置と診断

試作 `77323bca…` で同じ20,768画素の見出しの比較域を測った。通常のRGB差は1,340画素、押下は1,342画素。通常と押下のサンプル色は一致し、字形幅133 pxのTool名の差は最大1 pxだった。ドラッグ中は10,575画素が異なり、RGBの最大成分差が12を超える画素は901。背景の代表色は先行RGB `220,217,212`、試作 `220,216,211`。押下・ドラッグ時の割当セルの座標と値はAXで照合した。切り抜きは `heading-verified-crops/`、数値は `heading-verified-pixels.json` に記録した。

専用Reskiaオブジェクトの依存と未stripのシンボルにJUCE参照は0件で、`SkCanvas_saveLayerAlphaf` がある。ToolGraphのホストオブジェクトに `createComponentSnapshot` の参照はなく、対象の通常ログと診断ログに旧 `Table header background`・`Table header columns` は出なかった。証拠は `heading-raster-deps.txt`、`heading-raster-symbols.txt`、`heading-host-undef-symbols.txt`。

`--snapshot` でVelocity Tool 2を押したまま保持し、AppKitの提示にドラッグ像を含む2560×1580 pxのPNGを採取した。SHA-256は `f7ccb80298c824087b6df3eff50830ca832051858b08a79186b53aab7fc77f4c`。照合候補で空の案内を採取したPNGは `38270f055d28274e47a046232f871184837956d1673c9a589be81fe67561d667`。

`PRODUCER_TOOLGRAPH_HEADER_SURFACE_FAILURE=initial` でAppKitの状態表示を採取した。SHA-256は `72bd817c3ca45d552f0c4894ff518866b56a22a80037d274185f5c1ca64fc7f2`。復旧後にEscと範囲外ドロップで取消し、通常のドロップを確定して保存したTGPは通常試験と全バイト一致した。照合候補の0〜3072 tickのWAVは、両候補と編集前後の4本とも48 kHzステレオ、96,000フレームで全バイト一致した。SHA-256は `12ad8f006c36f7022b2f629fa9354696828a592d22ed2a31bb9777617093bf6e`。証拠は `toolgraph-heading-inset-wav/comparison.json`。機器を使う通常起動と再生は後続へ引き継ぐ。

組版・ラスタを共用する横SequenceとSettingsを試作 `77323bca…` で再試験した。日本語900 pt・2×の `EditPosition` を開いてPartの折りたたみと再展開、専用PNG `643dbc88e3aee3392e14081505688ef43b7e3d5b54e13f217b7543a343f11fcd` を照合した。Settingsはホバー、押下、横スクロールとカテゴリー切替を確認した。いずれもProjectの入力を保持した。証拠は `toolgraph-heading-regression-sequence/` と `settings-header-tests/toolgraph-heading-regression/`。

## 次のBand見出し

先行候補の日本語900 pt・2×で `BandProject.pro` のTreeから `Standalone Band.bnp` を開いた。PCh Nameの通常・ホバー・押下・解放と元ファイルの保持を採取した。通常PNGは `43c2579810afc942499d82addab0682a29c52c6dd91391ba0f1ce6c44eecad3d`、押下は `b9f241fabcb1e4734f1fb99f79488bbe2ca4bb36d70ebeee06977fb6097c7c0f`。証拠は `pchannel-shared-tests/band-reference-heading-baseline/`。再開時は見出しの専用面を接続し、狭い文書で列幅の変更・スクロールとPChannel選択を照合する。[Bandの入力とハッシュ](macos-juce-retirement-pchannel-choices-2026-11-30.md#bandとmuteの共用経路)
