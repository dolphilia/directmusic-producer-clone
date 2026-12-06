# 横Timelineの位置線・ドラッグと再生中の画面更新

横Segmentのルーラーから下端のスクロール欄までを専用Reskia面に接続した。イベント行・空白行・選択を合成したバッファで位置線の画素を反転し、再生・移動・停止では旧列と新列だけを無効化する。旧来の下地描画とJUCE画像の採取は比較構成に残る。Markerなどの移動先のプレビュー、矩形選択、Waveドロップの可否は、同じReskia面で描く。

先行の実行ファイルは `425ac10f0e3c002c36b0d76d16d4c333507e9ba0ad2c11f32904d7ab429282c2`。署名済みZIPから展開した候補は `6c06888682aa74034e4463f72bef5499061182c0edd178d4419afadaa585cf24`、ZIPは `7e5bc30e54dd4d1a84f74165a8492643e09d176f9ad9e1fdb8368d9edc5b2555`。標準160件と比較159件のCTestが通過した。両ディスクで候補257ファイルと証拠640ファイルを照合し、保管した展開候補の署名も検証した。[候補](../../local/juce-retirement-dec01/horizontal-native-position-signed.t0U1DU/) · [保管台帳](../../local/external-storage/juce-retirement-horizontal-native-position-2026-12-03.tsv)

## 編集と表示

- 英語2×の `Meter Groups.sgp` で、空白領域の位置線は先行と同じ物理列542・543から1158・1159へ移動し、旧列が消えた。署名候補の48 kHz再生で有音58,267フレームを採取し、即時停止後の無音、コールバック欠落・締切超過・ルーティング欠落各0件を確認した。比較したHarmonyの時刻行331,200画素、内蔵Patternの要約75,600画素、空白864,000画素は、選択前後とも先行と一致した。[画面と再生](../../local/juce-retirement-dec01/horizontal-native-position-acceptance.VOKzRPkA/signed/meter-candidate-position/) · [比較画像](../../local/juce-retirement-dec01/horizontal-native-position-acceptance.VOKzRPkA/matrix/)
- `Event Track Study.pro` のMarkerは、ドラッグ中に移動先を青で表示し、Esc後に元の選択へ戻った。浮動Treeから `Vertical Integration.pro` にChimeをドラッグし、有効・対象外のバッジ、取消しと確定、Undo／Redo、保存と別起動を確認した。保存SGPは既受入の `65fe79ddcf30122c9d4a58749e78aaeff72f89180f4d71589114d5b465b7b6bd` と全バイト一致した。日本語1×では専用面の初回障害の表示後にトラック選択へ復帰した。[ドラッグと復旧](../../local/juce-retirement-dec01/horizontal-native-position-acceptance.VOKzRPkA/signed/)

## 横・縦の入力から画面まで

同じ `Vertical Integration.pro` のコピーを、英語2×の1280 pt窓で候補ごとに開いた。横は3段階拡大して横方向へ移動できる状態、縦は3段階縮小して比較した。向きごとに両候補へ同じ入力列を投入し、CGEventの時刻から、ScreenCaptureKitで画面の変化を観測した時刻までを測った。1フレームの変化判定には再生中の位置線と区別できるよう横で3,000サンプル、縦で350サンプルの閾値を使った。[入力列と計時](../../local/juce-retirement-dec01/horizontal-native-position-acceptance.VOKzRPkA/timing/)

| 表示と操作 | 先行の画面反映とp95 | 候補の画面反映とp95 | 専用面の描画／提示p95の変化 |
| --- | --- | --- | --- |
| 横スクロール | 24/24、80.012 ms | 24/24、47.630 ms | 4.224／1.714 → 7.565／0.969 ms |
| 横ズーム | 11/14、202.747 ms | 14/14、183.355 ms | 4.329／1.791 → 5.100／1.837 ms |
| 縦スクロール | 24/24、46.166 ms | 24/24、45.037 ms | 7.724／1.925 → 7.997／1.447 ms |
| 縦ズーム | 14/14、162.212 ms | 14/14、134.210 ms | 6.431／1.981 → 8.628／1.756 ms |

入力のp95は各入力の時間枠内に検出したフレームから求めた。描画／提示値は同じ操作期間中の専用面の全更新を含む。4回の再生は48 kHzで1回折り返して自然終了し、いずれも有音1,117,907フレーム、Wave 24,000フレーム、音声の欠落・締切超過各0件だった。試験前後で素材のハッシュは一致した。[集計と個別ログ](../../local/juce-retirement-dec01/horizontal-native-position-acceptance.VOKzRPkA/timing/comparison.json)

`Meter Groups.sgp` で高さ640 ptの更新だけを集計すると、先行の38回は全て幅1,072 pt、候補の37回は幅2 ptが11回、3 ptが26回だった。描画のp95は2.798→1.104 ms、Core Graphicsに渡す時間は1.354→0.108 msだった。下端の時間ズームと、外枠の起動・コマンド経路を引き継ぐ。[部分更新の集計](../../local/juce-retirement-dec01/horizontal-native-position-acceptance.VOKzRPkA/partial-draw.json)
