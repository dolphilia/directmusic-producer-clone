# ツールバーとツリービューのアイコン

- `toolbar/` のSVGはボタンの絵柄。16 × 16 ptのビューを使う。
- `tree/` のSVGはプロジェクト、ファイル、フォルダー、子項目の絵柄。18 × 14 ptのビューを使う。`reference-badge.svg` は同じ座標系で参照項目のアイコンに重ねる。
- `controls/` にはSegmentのルーラー・鍵盤・ズーム・トラック開閉、子ウィンドウの操作、ChordMap、Wave、Properties、メニューやダイアログの絵柄を置く。各SVGの寸法は描画する位置に合わせてある。
- `cursors/` にはトラック選択、ペイン幅調整、ノートの移動と伸縮、Waveのループ端調整に使う絵柄を置く。アプリはSVGをカーソル用に2倍の解像度で描画する。

絵柄を変えるには対応するSVGを編集し、デスクトップアプリを再ビルドする。macOSでは `Contents/Resources/icons/` に収録したSVGを読み込む。

通常色は `fill` と `stroke` に指定する。無効時に別の色を使う要素は `data-disabled-fill` と `data-disabled-stroke`、無効時も色を保持する再生系ボタンで一部の色だけが変わる要素は `data-retained-fill` と `data-retained-stroke` で指定する。指定のない要素は通常色を使う。`object-folder.svg` の `open-flap` グループは展開時に表示する。

`controls/` の単色アイコンでは、黒（`#000000`）に指定した塗りや線に、使用側が無効・選択などの状態色を適用できる。
