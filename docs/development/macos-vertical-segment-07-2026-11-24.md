# VSEG-07 縦型Waveの列と配置の途中受入

2026-11-24（日本時間）。WaveのPart・Layerを縦型列にし、既存の時間変換、Variationの可視条件、波形キャッシュと選択を使った。Waveの移動と終端ドラッグ、Wave子ウィンドウへの入口、Treeからの配置を縦型に接続した。

通常Releaseは `local/evidence/vertical-segment/VSEG-07/Current.app`、実行ファイルSHA-256は `2837db3581392ad65e97a4690513307e91e0a9f5f9bad3f9d75a2310217d279c`。VSEG-00で構成した外部ディスクのビルド先からコンパイルし、CTest 157件が成功した。同じ候補をVSEG-02・03・04の通常GUI確認にも使った。

1280 ptで `S3 Study.pro` の作業コピーを開き、HostのWave項目を同じLayerのまま61 pt上へ移動した。独立RIFF読取でClock Timeの開始が7,500,123から12,500,000（100 ns単位）になり、duration 1,000,000とsource offset 0を保持した。初回の保存では既存のWave Loop参照更新による履歴が追加されたため、保存して参照をそろえたコピーから再試験した。移動して保存した後にUndoすると、そのコピーの移動前のSGPへ全バイト一致した。[比較素材の出自](reconstruction-r7-s3-2026-11-12.md)

編集後のSGPを別プロセスで開き、縦型復元から通常の先頭再生で自然終了まで確認した。48 kHzのCore Audio callbackでWave 4,800 frames。短時間の診断引数による試行は0.6秒で停止し、配置されたWaveに達しなかったため、通常再生のログを判定に使った。縦型と横型で同じ0〜3,072 ticksを範囲書き出しし、WAVは全バイト一致した。SHA-256は `a995280b2651e819371d7ec9796a4e48da75b2fd1ad8641114b71fac1527f9c2`。

候補、入力、`wave/` の画像・設定・保存物・モニター、比較用の `verify-columns.py` と `read-controls.cpp`、`final-build.log`、`final-ctest.log` は `local/evidence/vertical-segment/VSEG-07/` にある。音響録音・聴取、物理MIDIは未実施。

## 900 ptのProject TreeとLayer

通常Release `VSEG-06/References.app` を使い、[横型のTree受入](reconstruction-gui-wave-tree-2026-11-12.md) と同じ生成方法で `Layer Study.pro` の空の配置素材を作った。Project Treeの `Chime.wvp` をTimeSig列へドロップしてもWaveは追加されなかった。PChannel 1のWave Layer `a` の第2拍へドロップすると、0.5秒に1秒のWaveが追加された。次に `Pulse.wvp` を同じPartの空のLayer `b` の第3拍へドロップすると、1秒に0.5秒のWaveが追加された。どちらも保存値はClock Time、Variation 1と2（マスク3）、source offset 0。横型に切り替えて2回Undoすると空のSGPと全バイト一致し、Redoで両配置が戻った。縦型に戻して別起動後も配置を確認した。

別プロセスで縦型から先頭再生し、6144 tickで自然終了した。内蔵出力の48 kHz Core Audio callbackの診断はWave 48,000 frames、stream miss 0件だった。ケース領域の `tree-input/` と `tree-layer-900/` に素材、画像・保存物、`verify-tree-layers.py`、`read-wave.cpp` に操作と保存値照合、`tree-play-900/` と `tree-play.log` に再演奏を記録した。候補のビルドとCTestは [VSEG-06](macos-vertical-segment-06-2026-11-24.md) と共通。Music Timeの配置移動と横型との出力比較は統合用の別素材でも行った。[VSEG-08](macos-vertical-segment-08-2026-11-24.md)

## 900 ptのVariationとLayer間移動

通常Release `Variation.app` でLayer `a` のヘッダーに `Var` を加え、横型と共通のVariation選択とWave項目メニューに接続した。実行ファイルSHA-256は `b3b9fe6d677cf71642fe5274fa2358ef76c810adb7e7492559385eb8804bad6c`。同じ外部ビルド先のコンパイルとCTest 157件を `variation-build.log` と `variation-ctest.log` に記録した。

横型の受入素材 `Layer Study.pro` の既存配置を `variation-input/` に複製した。縦型の `Var` でPChannel 1のVariation 2を非表示にし、Partの対象マスク3、Wave項目の所属と配置値を保ったまま表示マスクが1になることを保存・別起動で照合した。Chimeを同じPartのLayer `a` から `b` へ移し、開始5,000,000、長さ10,000,000、source offset 100,000（いずれも100 ns単位）と所属Variation 1を独立RIFF読取で確認した。同じLayerで非表示のPulseとPChannel 2のChimeも元の保存値を保持した。横型でUndoすると移動前のSGPと全バイト一致し、Redoで移動が戻った。縦型のWave項目メニューの `Open Wave` からChimeの子ウィンドウを開いた。

`verify-variation.py`、`inspect-variation.cpp`、`variation.log` と `variation-900/` に操作、保存値、表示設定、画像を置いた。

## Part間移動と欠落参照

900 ptの `PartMove.app` で同じ素材を使用した。ChimeをPChannel 1のLayer `a` からPChannel 2のLayer `a` に移し、開始・長さ・source offset・Variation・参照先を保持した。Variation 2だけに属するPulseを、Variation 1だけのPChannel 2へドロップしても文書は変更されなかった。横型のUndo／Redoは移動前後のSGPと全バイト一致し、縦型の別起動後に移動先からChimeを開けた。CTestの `wave_clipboard` では、Clock TimeからMusic Timeへ移す場合の参照、予約領域、拡張チャンク、Undo／Redoも確認した。

`PartMove.app` の実行ファイルSHA-256は `5b518a115a167091515369fbf7adb077f4941ec3b61111516f61d5395148eb71`。`part-build.log`、`part-regression-build.log`、`part-regression-ctest.log`（157件）、`verify-part-move.py`、`part.log`、`part-move-900/` にビルドと保存物、画面を置いた。

1280 ptではMusic TimeのWave Trackを加えた素材を作り、ChimeをClock TimeのPChannel 1からMusic TimeのPChannel 3に移した。開始0.5秒と長さ1秒を768 tickと1,536 ticksに変換し、source offset 100,000（100 ns単位）、Variation 1と参照を保持した。終端を縦型で伸ばすと開始768 tickを保ち、長さは2,304 ticksになった。PChannel 1へ戻すと、Clock Timeの開始0.5秒と長さ1.5秒を確認した。横型での3回のUndo／Redoは移動前と最終結果のSGPに全バイト一致し、別起動後に `Open Wave` で参照を確認した。`part-clock-music.cpp`、`part-clock-music-input/`、`verify-part-roundtrip.py`、`part-roundtrip.log`、`part-roundtrip-1280/` に素材・保存物と画面がある。

欠落確認には、未解決GUIDを含む `S3 Study.pro` の既存比較素材を複製した。900 ptで縦型のWaveイベントを右クリックして `Open Wave` を開くと、`Referenced Wave is not owned by this Project` と表示された。警告を閉じるまで元のSGPは全バイト一致した。同じイベントの `Properties` から参照をToneに変更して保存した。開始5,000,000、長さ1,000,000（100 ns単位）、Layer `a`、Variation 2を保持した。横型でUndoして編集メニューの `Redo Change Wave Source` を実行すると、修復後のSGPと全バイト一致した。別起動して再生用のVariation 2を明示選択すると、48 kHzのCore Audio callbackで4,800 frames、stream miss 0件、3,072 tickで自然終了した。縦型から同じイベントの `Open Wave` でToneを開いた。再生のVariationがAutoの試行では対象を発音しなかったため、Variation 2を選択した試行を受入に使った。[欠落素材の出自](reconstruction-gui-wave-properties-2026-11-12.md)

このケースの通常Releaseは `WaveRows.app`（実行ファイルSHA-256 `52bb480d4ed162510362c513197c28daa8e193ff79189d3630ef712a644d8d2a`）。縦型のLayer表示と選択に使うVariation絞り込みは、横型の表示行スクロール位置から独立させた。`wave-rows-build.log`、`wave-rows-ctest.log`（157件）、`recovery-input/`、`verify-recovery.py`、`recovery-900/` に候補と操作・保存値・画像を置いた。
