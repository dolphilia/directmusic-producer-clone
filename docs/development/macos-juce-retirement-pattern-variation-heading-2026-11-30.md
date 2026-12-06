# Pattern Variation Compatibility表の見出し

2026-11-30。PatternのVariation Compatibility表で、上半分の白地、下半分の勾配、列罫線、太字の見出し、押下色を固定ReskiaとSkParagraphから専用NSViewに描くようにした。既存の表から列位置とポインター状態を受け取り、表の水平移動に追従する。標準ビルドのこの見出しからJUCEの `LookAndFeel` 描画を外した。32行のセルとスクロールバーの描画、入力・AXを担う表と親のJUCE peerは残る。[Variation表の実装](../../apps/desktop/src/editors/StyleEditor.cpp) · [専用ビュー](../../apps/desktop/src/appearance/NativeTableHeader.h)

## 候補と素材

先行の展開実行ファイルは `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。新しい標準Reskia Releaseの展開arm64は `83861ab5f5bb27284d1daa06a5a205f81516df836fe756539678e57fa8ec71bf`、アドホック署名ZIPは `c8e18a9d383f6b41475ebde95be3524598f617eac3743326f549c0dfb8ecb2c3`。空の場所へ展開し、arm64、`codesign --verify --deep --strict`、全160 CTest成功を確認した。固定Reskiaライブラリは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。

`Style Designer Study.pro`（SHA-256 `7f7735bb09569e1bf9aec6b373c615599fc91c233fd85a81f7b741f5d74dad4b`）と `Heartland Study.stp`（`2d1c4368c5be835773bffe3cd9fdb11c01f381c40a8a4c5dbc76a1a68313c685`）を含む一式を候補ごとに複製した。英語1280 pt・同じ物理画面の2×で、設定SHA-256は `392c993607ce41fa92bd6143e517144c077777987e886e4b46cda648fe05251a`。両候補で `PRODUCER_APPKIT_WINDOWS=1`、`PRODUCER_APPKIT_RESKIA_FRAME=1`、`PRODUCER_RESKIA_CONTROLS=1`、`PRODUCER_RESKIA_EDITORS=1`、`PRODUCER_RESKIA_TRACE=1` を指定した。機器列挙が応答しない間は検証プロセスにのみ `external-audio-diagnostic/no-hardware.dylib` を注入し、実機再演奏は通常起動できる環境へ引き継ぐ。[先行の横スクロール採取](macos-juce-retirement-style-signpost-headings-2026-11-30.md#次の操作)

## 通常表示・診断・初回作成失敗

1. Treeから `Heartland Study.stp` を開き、PatternsのAをダブルクリックした。`Expand Pattern Part` → `Variation Choices` で表を開き、Variation 1の選択、見出しとセルの境界を比較した。
2. 水平つまみを右へ動かし、左端がVariation→M VIIに移動することを照合した。つまみを戻すとVariationへ復帰した。縦ホイールで32行目まで送り、先頭へ戻した。32行目のAX矩形は両候補とも `(236, 746, 1441, 24)` pt。見出しのVariation列を押した状態と解放を比較した。
3. 1188×56画素の比較域で、通常は66,528画素中13,922画素、横スクロール後は14,093画素でRGBに差があった。最大チャンネル差が12を超えたのはそれぞれ4,205と4,394画素。通常時の比較域における文字と線の濃色画素の水平範囲は同じだった。文字の上端周辺に最大2画素の位置差を観測した。列の開始位置、罫線と勾配領域、押下による着色を写真で照合した。
4. `PRODUCER_TABLE_HEADER_SURFACE_FAILURE=initial` を指定し、最初に表を開いたときに `Pattern variation heading surface creation failed (initial), AppKit status` をログで確認した。復旧後にスクロール、選択と編集を実行し、全窓PNGを `--snapshot` で採取した。PNGは2560×1580画素、SHA-256は `8a80801f21dfd8c0f5ba391e76deccd7375f416feec9eeb969cb7a4eb0d2e2c0`。状態表示はログ、復旧後の表示は画像で確認した。

## 編集・保存と別起動

先頭へ戻った後、Variation 2のM Iセルをクリックし、Compatibility Flagsが `ffffffff` から `7ffffffe` になった。保存後、Undoで `ffffffff` と入力STPへの全バイト一致、Redoで `7ffffffe` と変更後STPへの全バイト一致を確認した。先行と新候補の保存STPも一致し、SHA-256は `3042ba0370ca7157212bb22feba5b72bdfd7a3f33894ac45891e741b5bc879a6`。別々に起動し直し、同じTree・Pattern・PartからVariation 2を選んで `7ffffffe` と保存STPの維持を確認した。演奏エンジンとワードを編集するコマンドの接続は従来のまま。[Variation適合条件の編集仕様](reconstruction-r5-pattern-roll-2026-11-11.md)

採取先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/table-heading-tests/` の `style-{ref,variation}-var-{accept,reopened}/`。実行手順は `variation-accept.zsh`、候補ハッシュ、全CTest、展開時の署名は隣接する `pattern-variation-heading/`。次の台帳行はSettingsのKeyboard ShortcutsとToolGraphの割当セル。
