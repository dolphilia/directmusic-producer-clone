# Output StatusとSecondaryのスクロールバー

Output Statusの水平バーとSecondaryのドック時・浮動時のバーを共用Reskia描画へ接続した。ビューポートの表示範囲を描画に反映し、入力、ホイール、つまみとAXの値は既存のスクロール処理へつなぐ。[Output Status](../../apps/desktop/src/appearance/OutputStatusToolbar.cpp) · [Secondary](../../apps/desktop/src/appearance/SecondaryToolbar.cpp)

先行は `6623337e…`。署名展開候補の実行ファイルは `68e60d6385f83bff743c8fb535ad4c5245b3da7bc4947111bca4585da9a272b0`、ZIPは `33a7ba0f4372f14ae29036cadd0877869b7d46bdcd2d987a9d9fef1a8280d917`。標準160件と比較159件のCTestが通過した。候補一式と検証資料190ファイルのSHA-256、展開アプリの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-status-scrollbars-2026-12-03.tsv)

- 英語900 pt・2×のOutput Statusで32チャンネルを表示し、横ホイールで827、PChannel 32のMuteと解除、つまみのドラッグで0まで照合した。バーのAX矩形は先行と同じ837×11 ptだった。
- 英語2×・日本語1×の浮動Secondaryでは、4件から7件に増やし、ホイールで縦の値90へ移動して7番の試聴設定を開いた。Escで閉じ、先頭0へ戻して1番を開けることを確認した。バーのAX矩形は11×120 ptで先行と一致した。日本語では初回作成失敗後の復旧を確認し、試験後に2×へ戻した。対象の旧バーと矢印の描画呼出しは署名候補のログで0件だった。
