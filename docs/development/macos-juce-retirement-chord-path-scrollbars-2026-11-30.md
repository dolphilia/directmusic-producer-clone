# ChordMapのChord PathとMap Detailsのスクロールバー

2026-11-30。Chord Pathの横バーと、Chord Path／Map Detailsで使うグラフのビューポートの縦横バーを共用Reskiaビューへ移した。Chord Pathでは横位置をグラフとルーラーへ、縦位置をグラフとPaletteへ同期する。グラフの大きさが変わった直後と通知なしで範囲を変えた直後にも、専用面に新しい位置と範囲を反映する。操作とAX値は既存のChordMap入力ホストが管理する。[ChordMapでの接続](../../apps/desktop/src/editors/ChordMapEditor.cpp)

## 候補と入力

比較基準は展開arm64 `5a29d135ca8d499ea70d814e1fd740856f61b5536ca5a51c3b7a971b908a2281`。今回の展開arm64は `8d3d72522d3cd5425b1368245e446f10888d04932e8b068fb4f4553013fa4cb5`、アドホック署名ZIPは `7868bcebea4ce33efbaab0b8e93c50eef48d7308673033277d87be3b76c1a3cb`。固定Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。空の場所へ展開し、arm64と署名を照合した。標準Releaseの全160 CTestが成功した。

`EditMap.cdp` のSHA-256は `a32143fc657d703e944b5533f44a83af3e9a6292fbe6ab2423ae015127d2859a`。先行するSignpost見出しの作業コピーと英語設定を使い、候補別に複製した。`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を各1。機器列挙を省く診断用ライブラリを試験プロセスの起動にだけ指定した。

## 表示・操作と復旧

通常の文書入口から開き、1280 pt・2×で右矢印、ページ送り、つまみ押下とドラッグ、縦矢印・ドラッグを送った。横位置は両候補で `0 → 24 → 460 → 637` pt、縦は `0 → 33 → 82` pt。左右と上下のAX領域も一致した。900×610 ptに縮めた後にも位置637／82を保持した。ChordmapメニューのMap Detailsを選択すると横位置36 pt、Chord Path and Signpostsへ戻ると横36／縦0 ptになり、先行候補と一致した。素材一式のハッシュは全試行で操作前後が一致した。

1280 ptの横36,244画素、縦40,324画素、900 ptの横22,508画素、縦28,220画素を比較した。初回の試行では開始状態の縦つまみに最大8のRGB差があった。ポインターをバーの外の同じ位置へ移して開き直すと、縦の40,324画素は一致した。操作後・狭幅・復帰と、Map Detailsに表示された横23,800画素も全画素一致した。`PRODUCER_SCROLLBAR_SURFACE_FAILURE=initial` でPathとMap Detailsの初回作成失敗、状態表示と復旧後の操作を照合した。通常試行の新候補では `Scrollbar track` と `Scrollbar buttons` の旧経路ログは出なかった。`ChordMap graph` の旧描画ブリッジとSignpostの表セルは別項目に残る。

証拠は外部ディスクの `scratch/juce-retirement.ve8TlH/`。候補・CTest・画素集計は `chord-path-scrollbars-native/`、試験手順は `chord-path-scrollbar-accept.zsh`、画像・AX・診断PNG・ハッシュは `chord-path-scrollbars-{ref,final,initial}/`。開始状態の再試験は `chord-path-scrollbar-neutral.zsh` と `chord-path-scrollbars-neutral-{ref,new}/`。[Signpost表の先行試験](macos-juce-retirement-style-signpost-headings-2026-11-30.md)
