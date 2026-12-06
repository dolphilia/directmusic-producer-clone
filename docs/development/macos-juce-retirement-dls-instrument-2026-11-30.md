# DLS Instrumentの鍵盤・Region・エンベロープ

2026-11-30。DLS Instrument内の鍵盤、Regionの範囲と選択、レイヤー名、Vol Envelopeのグラフを固定版Reskiaで描画し、それぞれの専用NSViewで提示する。入力座標、Region選択、EG1の編集コマンドと履歴は既存の文書エディターを使う。専用ビューは親文書と各祖先ビューの可視範囲を重ねてクリップする。文書の背景、Instrumentパネル、その他のコントロールとDLSの他タブは残存台帳で追う。[専用描画](../../apps/desktop/src/sequence/DlsInstrumentPaint.cpp) · [親の可視範囲](../../apps/desktop/src/appearance/NativeEditorCanvas.h) · [DLS文書エディター](../../apps/desktop/src/editors/DlsEditor.cpp)

## 候補と素材

下表は空の場所に展開したarm64候補のSHA-256。試作は `PRODUCER_NATIVE_DLS_INSTRUMENT=1` で起動した。既定候補は同変数を削除し、標準のReskia Releaseでこの2面の旧描画をコンパイル対象から外した。既定候補のad hoc署名を `codesign --verify --deep --strict` で確認した。CTestは標準構成160件、Reskia無効の移行用構成159件が成功した。

| 候補 | 実行ファイル | ZIP |
| --- | --- | --- |
| 先行Reskia | `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` | `bd990008e3c7c1e287e515d0450f7106ed53ca0aaddd6e7ec66a3f5beca88028` |
| 親クリップを追加した試作 | `0ef5971fe59fdc76349283d0db6807da8674d7a9728593a746ae78cdb6a49b7c` | `ea9b415e27f57cca00805e81d9d433e77af5a0f203f545f2b34ba11c0ab00d29` |
| 既定経路 | `040592bcff5d1decb1366f34c5a70414412f5f133989dcf874232d4d44608bdf` | `fa1b6cfa0a04dec38353130b1b3768be258974871c02cebbd0a8ef497b82856f` |

`S3 Study.pro` は `9ffee4cff5fbeac5b57e8e60c772f98826a62245b5c5bca040ba017b201b30c3`、`S3 Collection.dlp` は `c1f75cdb568db07e63ee5ff72aa58d09b704a032612b326c719bd0d14a6ab5be`、英語1280 pt用の `dls.settings` は `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`。Reskiaは `b7e15639ead362c657bc63224b20539c536ae0b5`、同梱ライブラリは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。macOS 15.8.3の物理2×で候補ごとに独立した素材コピーを使った。AppKit窓・Reskia部品・エディター・外枠・経路ログを有効にした。Core Audioの機器列挙が応答しないため、同じ診断用dylib（`c44a72deccb6fa96cff2cbb46620397f5ad3ebe9e2e5cfa4d442b457a794f8d7`）を両候補の試験プロセスにだけ指定した。

## 画面、保存と別起動

1. Treeで `S3 Collection.dlp` → Instruments → Instrument 1 → Regions → C5 to E5を開いた。幾何の照合では鍵盤上段の38,336画素とSustainの水平部74,480画素が一致した。鍵盤のオクターブ文字を含む領域では86,400画素中841画素、レイヤー名は5,208画素中443画素、Regionの線と文字を含む領域は100,800画素中248画素に差があった。
2. Sustainを100.0%から80.0%に変え、Undoで100.0%、Redoで80.0%に戻した。グラフ領域の先行候補との差は初期61／164,016画素、確定・別起動90／164,016画素。最大RGB成分差79は輪郭付近に出た。描画計測では鍵盤・Regionが631×78 pt、グラフが402×102 ptだった。
3. 保存したDLPは先行と試作・既定経路で全バイト一致した。SHA-256は `1512c2f031a06e9f1018a80b06e082219036eb26f834a5833671c93aa5d6e840`。Undo後のDLPは入力と一致し、SampleのPCMと形式を独立したRIFF検査で照合した。確定後はEG1 Sustainの接続が保存され、別起動で80.0%を復元した。別起動の全窓診断PNGは試作と既定経路で一致し、SHA-256は `148de24e35dfd9951923597cb922b393472df3967c6b7dbbf23d767a385e2459`。
4. 720 ptの窓で同じRegionを開き、実際のスクロール入力でSustainの入力位置が画面y549→461→549 ptとなった。先行候補と試作で、上部95,472画素と右スクロールバー周囲11,648画素が一致した。グラフの比較領域では99,960画素中30画素に差があった。既定候補でもこの操作を再実行した。実行ログには親の背景・Instrumentパネルの旧ブリッジだけが出て、鍵盤・Regionとエンベロープの旧経路は出なかった。

0〜3,072 tickのオフラインWAVは48 kHz・16 bitステレオでそれぞれ96,000フレームだった。入力は `7a9c6c3c66517cd2a24e077373cb1495e37c65c7f8ad057aae1f7ccf6ba5b8cd`、保存後は `bc2b63a25814bf833fdb2673b000929c812698515e3d63dfaa4868a1ee5556ba` で、各時点で先行候補と試作が一致した。機器列挙が応答する環境で、診断用dylibを外して白鍵と黒鍵の試聴、押鍵・解放、選択Regionの再生をCore Audio callbackと実音で再確認する。日英の他倍率、サーフェス障害と復旧、および他Region・別タブの表示は引き継ぐ。

証拠の起点は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。候補は `native-dls-instrument-fixed/` と `dls-instrument-default/`。操作スクリプトと画像・実行ログは `dls-instrument-tests/` と `dls-instrument-narrow-tests/`、既定候補の再試験は `dls-default-dls-instrument-tests/` と `dls-default-dls-instrument-narrow-tests/`。 `pixels.json` は部位別の画素差、`riff-analysis.json` は保存値、`dls/wav.json` と `offline-output.json` はWAV照合。両候補・素材・設定は各実行の `input.sha256`、保存後は `final.sha256` と対象DLPを参照する。

## 共用描画の再試験

以下は既定候補 `040592bc…` で確認した。起動設定・素材ハッシュ、画像、AX、実行ログは同じ外部ディスク上の各試験フォルダーにある。

| 対象・入口 | 操作と結果 | 証拠 |
| --- | --- | --- |
| 英語1280 pt・2×のWave文書 `Stereo.wvp` | `PRODUCER_NATIVE_WAVEFORM=1`。波形の選択とズーム、ループ端のドラッグとEsc、Undo／Redo、保存・別起動、専用PNGと全窓PNGを照合した。ループ長5,144サンプルのWVPは先行試験と同じ `fd491a8d8a8d3bd5cb4dc7df49785eeb38298a55fb43d35926fac5aac5cd9b46`。 | `dls-default-wave-document-tests/wave-doc-candidate/` |
| 英語1280 pt・2×の縦Timeline `Vertical Integration.pro` | `00 Integrated Segment.sgp` を開いてVerticalを選び、Wave配置をドラッグして保存し、別起動した。先行の同操作と全バイト一致し、SGPは `2dbb62e62431047452119734672865bca64d3758e9f188e0a5be52f59011079f`。 | `dls-default-vertical-samples-tests/vertical-candidate/` |
| 日本語900 pt・2×の横Sequence `Windows Focus Baseline.pro` | Treeから `EditPosition.sgp` を開き、白鍵・黒鍵、音符のドラッグ・Esc・Undo／Redo、拡大とスクロールを照合した。移動・編集後のSGPは先行試験と同じ `9c839bff6406e8508cca74c0d2b77df0dbf5bbe0e13d17ea000663bb39706387` と `2f0937e9e4d6f6d4264bf36f45c96de3b845e35a0fe873d6973d91ac390a3351`。 | `dls-default-sequence-ja-2x/` |

縦Timelineの見出し、Velocity／Echo、和声・Mute・Pattern列の受入範囲と、処理時間・可視更新の未確認条件は縦Timelineの記録を引き継ぐ。[縦Timeline](macos-juce-retirement-vertical-timeline-2026-11-30.md)
