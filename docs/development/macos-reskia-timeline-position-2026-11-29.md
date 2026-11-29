# 横Timelineの位置線とReskia描画面の復旧

横Timelineの編集位置・再生位置を描くとき、従来と同じ1 pt幅の列に背景と子ビューを描き、青と緑の色チャンネルを反転する。Reskia設定では列の背景の生成をReskiaに切り替えた。背景採取中は位置線自身の描画を止め、二重反転を防ぐ。位置線を画面に重ねる経路は現行ウィンドウでの比較に使う。AppKitへの最終提示は段階6で確認する。[位置線の実装](../../apps/desktop/src/editors/Timeline.cpp#L4105) · [ルーラーと鍵盤の既存比較](macos-reskia-timeline-ruler-2026-11-29.md)

通常構成とReskia構成のarm64 Releaseで、CTestは各159件成功した。比較で使った署名済み候補の実行ファイルSHA-256は `4cce48a00f105e63d762e0baabc38e032aff1bdb07fd4bbb7dccaadf5b9e5d9b`。英語・1280 pt・Retina 2倍の同じAppKit窓で、`EditPosition.sgp` と `S4 Integration.pro` の別コピーを開いた。候補と入力・ソースのハッシュ、手順と画像・AX・実行ログは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-timeline-position.7my1Oi/` にある。

## 位置と重なり

- `EditPosition` の `(551,342)` から白鍵・黒鍵へクリックを送った。通常の両方式とも編集位置7,520 tick、白鍵と黒鍵の試聴2回、空白部の位置線がスクリーンx551 ptで一致した。ルーラー、ピアノロール、トラック下の位置線で、抽出した色チャンネル値が一致した。`position-pixels.json` に色と座標を記録した。
- S4の `Embedded` でPattern Trackを展開し、ルーラーとCommandをクリックした。編集位置は両方式で2,208／2,240 tick。ルーラー、Pattern子ビュー、トラック下の背景で比較した色が一致し、Commandの選択セル上ではシアン系の色に変わった。`pattern-pixels.json` に結果を保存した。通常の実行ログで位置線の背景とPattern子ビュー境界のReskia CPUラスタを確認した。この比較でReskia描画失敗のログは0件。通常のPlay From StartとStopも実行した。停止時刻と累積出力は各試行の監視ログに残した。

## 描画面の強制失敗

`PRODUCER_RESKIA_TEST_SURFACE_FAILURE=1` でReskiaの描画面を強制的に失敗させた。位置線のログは `using JUCE after Reskia failure: test surface failure`。位置線と鍵盤の試聴を確認し、2番目の音符を時刻3,648→4,800 tick、音高62→63へドラッグして保存した。失敗設定を外して同じ作業コピーを別プロセスで開き、通常ログの `Timeline position background: Reskia CPU raster` を確認した。カーソル操作を再開でき、続けて同じ音符を5,758 tickへ移して保存した。

独立したRIFF読取で先頭の音符と他のチャンクを保持したことを確認した。強制失敗中の保存SHA-256は `8b33b81a033111b6db9eb7aa27cdc599be6fc9dcd24b2b06b0613054be7f9315`、復旧後は `934e5ddae3008a3809cbd840dc15c67bc1c2729355352961d259333b18ea3bdc`。結果は `verified.json`、保存前後のSGPは `position-reskia-failure/continued/` にある。

位置線を含む描画時間、狭幅・等倍・倍率往復、他のレーンとの重なり、縦表示と最終提示を後続候補で照合する。強制失敗の試験範囲は横Timelineの比較候補で、展開した配布候補の全体は統合受入で再試験する。[台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
