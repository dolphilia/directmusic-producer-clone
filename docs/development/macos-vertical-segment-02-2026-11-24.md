# VSEG-02 縦ルーラーと列幅の途中受入

2026-11-24（日本時間）。縦型にMusic TimeとClock Timeのルーラー、列幅の境界ドラッグ、時間と列のスクロール、タイムズームを接続した。列ごとの拍子マップを共通のtick座標に投影し、表示の設定はMacの `Timeline` の設定に記録する。

900 ptの通常Releaseで `Vertical Playback.pro` を開き、Tempo列の境界を38 pt右へ移動した。幅は92から130 ptになり、後続列が38 pt移動した。操作中の表示と、終了後のMac表示設定・別起動後の画面を確認した。幅変更だけではSGPは同じだった。確認した候補と入力、`after-width.png`、`reopen.png`、`View.settings` は `local/evidence/vertical-segment/VSEG-07/final-edit-regression/` にある。候補のSHA-256とCTestは [VSEG-07の実施記録](macos-vertical-segment-07-2026-11-24.md) に記した。

## 異なるGroupのグリッドとカーソル

900 ptの通常Releaseで、Group 1を4/4・4分割、Group 2を6/8・3分割にした `Vertical Groups.pro` を開いた。両Sequence列の同じ高さをクリックすると、診断の編集カーソルはそれぞれ768 tickを示した。縦型で上矢印を押すとGroup 1は960 tick、Group 2は896 tickへ進み、各Groupの1グリッド分と一致した。同じウィンドウでClock Timeのルーラーと横型への切り替えを操作し、画面を採取した。素材生成と保存値確認は `grid.cpp`、操作は `verify-grid.py`、照合結果と画面は `groups.log` と `groups-900/` にある。`local/evidence/vertical-segment/VSEG-02/` の候補 `Groups.app` でビルドとCTest 157件が成功した。実行ファイルのSHA-256は `df677ab4c28702c5f61aa199031725fdedf290d42ac86ebf11cdc0e892404bd7`。

## ルーラーの境界と複数トラックの範囲編集

縦ルーラーの左端にStartとSegment終端、その隣に有効なLoopの範囲を表示した。Clock TimeのStartとLoopはテンポマップで演奏のtickへ投影する。下端のセレクターはルーラー全体とトラック範囲の選択を既存の編集コマンドへ渡す。空のSegmentでも縦型のズーム・ルーラー・再生方式をMac側の表示設定に保存する。

`Shared.app` の900 ptで `Vertical Groups.pro` を開き、4/4のGroup 1と6/8のGroup 2のSequenceトラックを選択し、ルーラーの0〜1,536 tickをドラッグした。選択・保存だけではSGPは入力と全バイト一致した。2トラックの768 tickの音を一度に切り取り、横型から1回Undoして入力と全バイト一致し、Redoで2音が消えた。縦型へ戻り、2,304 tickへ貼り付けると、両音は3,072 tick、長さ384 ticksのまま、PChannel 1／2に分かれて復元した。別起動後にも同じ保存値を確認した。

初回はPChannelをイベントから推定する旧形式のGroup 2で、最後の音を切り取ると空PartのPChannelが1へ戻った。既存のPart用設計チャンクに、空になる単一PartのPChannelを記録するよう共通の削除処理を修正した。CTestのSequence Clipboardケースで単音削除と範囲削除、別読込、PChannelを使った貼り付けを追加確認した。複数PChannelがイベントにある旧形式の1トラックを丸ごと空にした場合のPart定義は追試する。

`local/evidence/vertical-segment/VSEG-02/` の `ruler-binary.sha256`、`ruler-build.log`、`ruler-ctest.log` にVSEG-01でも使用した `Ruler.app`（SHA-256 `cb0c089d8345dabc61c500ca07e845a11c08829c23ccaff022c86799d8a68efa`）の記録を置いた。PChannel修正を含む候補は `VSEG-04/Shared.app`。`verify-ranges.py`、`range.log`、`ranges-900/` に操作・保存物・画面がある。[共通候補の記録](macos-vertical-segment-04-2026-11-24.md)

## 拍子変更点とClock Time

1280 ptの `VSEG-07/WaveRows.app` で、3,072 tickに120→60 BPMの変化と、Group 2の6/8・3分割から7/8・1分割への拍子変更を置いた。Group 1は4/4・4分割。同じ高さをクリックすると両Sequence列で3,072 tickを選び、上矢印でGroup 1は3,264、Group 2は3,456 tickへ移った。各Groupの変更後の1グリッド分と一致した。

Clock Timeに切り替えると、TempoとTimeSigが切り替わる同じ高さに `0:02` が表示された。倍率2のウィンドウ画像では、`0:01` から `0:02` までの目盛り間隔が244 px、`0:02` から `0:03` までが122 pxだった。3,456 tickに置いたカーソルのOffsetは `00:00:02.500` と表示された。横型への切り替え後もSGPは全バイト一致した。

`meter-change.cpp` と `meter-change-input/` に合成条件、`verify-meter-change.py` と `meter-change.log` に手順、`meter-change-1280/` に両表示の画像と診断を置いた。[候補のハッシュとCTest](macos-vertical-segment-07-2026-11-24.md)

## 旧設定と46 ptの列

900 ptの `VSEG-04/TempoCycle.app` に、VSEG-00で保存した横型の `Timeline Gestures.pro` の設定を読ませた。作業コピーを示すパスに置き換え、横型の開始tickを768、ズームを0.55にした。縦型の設定が存在しない状態から横型で起動し、診断に両値が出た。縦型でTimeSigを92から46 ptに狭めるとヘッダーの文字が省略され、イベントをダブルクリックするとTime Signature Propertiesを開けた。横型へ戻すと開始768 tickとズーム0.55を保持し、縦型の46 ptは別の表示設定として保存した。表示操作後もSGPは全バイト一致した。

`verify-legacy-layout.py`、`legacy-layout.log` と `legacy-layout-900/` に設定、診断、画像を置いた。[候補とCTest](macos-vertical-segment-04-2026-11-24.md)
