# 音符の配色ダイアログをReskiaで描画

音符の配色ダイアログの内容を、既存の色見本、プレビュー、色相と彩度・明度、RGB欄ごとReskiaのサーフェスで描けるようにした。JUCEのコンポーネントがレイアウト、入力、フォーカス、再描画の範囲を管理し、クラシック部品と標準のColourSelectorの描画命令をReskiaへ渡す。切替は `PRODUCER_RESKIA_CONTROLS` を使う。[描画経路](../../apps/desktop/src/editors/NoteColourDialog.cpp#L19)

通常構成とReskia構成のarm64 Releaseを構築し、CTestは各159件成功。署名済み実行ファイルのSHA-256は `4e5f1b39faa1b38c67944dbe36516d262f1189e066dfb93e0981b9b012300162`。ログ、スクリプト、候補・画素・RIFFの比較は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/remaining-note-colour/`、Projectと実機操作の証拠は `local/reskia-note-colour.qgMBCz/` に保存した。

英語・Retina 2倍・1280 ptのAppKit窓で、`local/evidence/wgui-9ceedcdd/WGUI-14-01/inputs/` の `Part Study.pro` と参照文書を別々に複製した。`ColorStudy.sgp` の入力SHA-256は `bdc1ed94c861b4e7a458e612a962b589ebde0af8a5e76c37d0db27a6fa17a32b`。2段目のPChannel 11のヘッダーからF11、Part、Unselectedを開いた。配色窓でDefine Custom Colorsを選び、色相 `(1419,345)` と色面 `(1320,315)` をクリックすると、両方式ともプレビューが `52CD6A`、RGBが `52`、`CD`、`6A` になった。Add to Custom Colorsで1番目に保存し、OKで音符に適用した。Undoでその色の選択が外れ、Redoで選択に戻った。保存して別プロセスで開くとカスタム欄のプレビューに `52CD6A` を復元した。[原版比較に使った素材と操作](wgui-14-01-2026-11-20.md)

両方式の保存SGPは全バイト一致し、SHA-256は `e456ecf9fd6b5488ba666dabdfeaa984c0485739e98bce85af3cb02743cd3dfe`。RIFF比較では2番目の表示の `pprc` 内にある未選択色の3バイト `0A0AFF`→`52CD6A` だけが変わり、他の文書は入力と一致した。Projectファイル間の差は参照更新時刻。`riff.json` に記録した。

通常のReskia表示では `Note color dialog: Reskia CPU raster` を記録した。比較した色見本の範囲133,400画素とプレビューの塗り5,920画素が一致した。グラデーション、色位置のマーカー、スライダー、文字の輪郭に画素差が出た。両方式のプレビューとRGB値、クリック座標、操作結果は一致した。`pixels.json` に比較領域と結果を保存した。生成失敗を強制して展開画面を比較すると、対象の659,936画素はJUCEの基準と一致した。初期素材の別コピーでも生成失敗を強制し、色変更・Undo／Redo・保存を行ってJUCEと全バイト一致するSGPを得た。通常の描画と強制失敗時の切替は `runtime.log`、強制失敗中の編集は `segment-reskia/fallback-edit/` に記録した。

次の候補でRGBスライダーのクラシック外観とキーボード入力を比較した。狭幅・別倍率と、アプリの画面への最終合成は引継ぎ項目。[RGBの追試](macos-reskia-batch-warnings-2026-11-29.md#rgbの入力と復元) · [残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
