# 和声鍵盤、Chord InversionとChordMapのSignpost表

段階3で、共有の和声鍵盤とInversion鍵盤をReskiaに接続した。ChordMapのSignpost表の見出しと行の背景にも適用した。既存の白鍵・黒鍵の重なり、ヒット判定、表示音高、状態と編集方法を利用した。[鍵盤](../../apps/desktop/src/editors/HarmonyKeyboard.cpp) · [ChordMap](../../apps/desktop/src/editors/ChordMapEditor.cpp) · [既存の鍵盤受入](reconstruction-r5-chord-keyboard-2026-11-11.md)

通常とReskiaのarm64 Releaseをビルドし、CTestは各159件成功した。署名済み候補の実行ファイルSHA-256は `832c8277bfa569ae6008781c6e155a2e141a5c1e07eef12283d92aa088f2a49d`。同じ候補、英語・1280 pt・Retina 2倍のAppKit窓、`StylePlayer Proof.pro` の別コピーで比較した。入力の `C to G.cdp` は `88d857742de89268ca45880d2544072e3895e472aa62427c3d07ff549d294ff7`、`SignPost Guide.sgp` は `5ca3f881a4ea35703743473096985cd842d28c3b7d23738308fb9e0e380d60a8`。候補・入力とソースのハッシュ、ドライバー、画像とAX、実行ログは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-harmony.ZgK8hn/` にある。

## ChordMapの音高の切替

Project Treeから `C to G` を開き、Pathの `1GM` 節点を選んでChordページを表示した。D♯をクリックするとScale Tonesが `AB5EB5` から `AB5EBD` へ変わった。UndoではD♯がオフ、保存CDPが入力と全バイト一致した。Redoのあと保存し、別プロセスでも同じ節点からD♯と `AB5EBD` を復元した。独立したRIFF検査で、節点ID 2の第1 Layerが追加したレコードを参照し、既存の音高レコードと他のLayer、Signpost、パレット、接続を保持したことを照合した。両方式のCDPは全バイト一致し、SHA-256は `6f32df4d4df29bcd8592e0af63ffa934b243c502d5ece2799ec062bf7dab6123`。[既存のChordMap画面の比較](macos-reskia-band-chord-map-2026-11-29.md)

別起動後のD♯の矩形は両方式のAXで一致し、画面の704画素は同一だった。Scale鍵盤の比較領域12,920画素では28画素に最大10の色チャンネル差があった。Reskiaの通常ログにSignpost表の見出し・セル・行の背景と和声鍵盤を確認した。

## Chord Inversionと試聴

`SignPost Guide` の最初のChordを選び、F11でPropertiesを開いてChord Inversionタブへ切り替えた。Level 1でNext inversionをクリックすると、両方式で候補の鍵盤とLegal?が変わり、固定だったチェックの状態が解除されて有効になった。元の和音と候補の鍵盤、ボタンの位置は維持され、採取画像には輪郭の差があった。Reskiaの通常ログにInversion鍵盤のCPUラスタを確認した。

同じLevelのPlay inversionで通常の試聴を行い、48 kHzのCore Audio callbackで試聴サンプル100,825フレーム、非ゼロ89,299フレーム、ピーク0.052190132439137が一致した。試聴停止後のピーク、ルーティングと監視欠落は0。試聴前後の `SignPost Guide.sgp` は入力と一致した。これは既定音色による独立した実機試聴で、DLSフレームは0。結果は `verified.json` と `pixels.json`、`harmony-juce-comparison/` と `harmony-reskia/` に保存した。

Chord／Scaleのキーボード操作、無効鍵盤、各Level、SignpostとPaletteでの鍵盤編集、画面への最終出力を台帳に残した。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
