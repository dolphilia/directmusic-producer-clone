# Output Statusの改名欄

標準Output Statusの改名窓をAppKitが所有する。PChannel番号と背景をReskiaで描き、名前はAppKitのフィールドエディターへ渡す。既存の右クリック・F2の入口、OKとCancel、PChannelごとの設定、元のチャンネルへのフォーカス復帰へ接続した。[実装](../../apps/desktop/src/appearance/OutputStatusToolbar.cpp)

先行は `51030193…`。署名展開候補の実行ファイルは `6623337e012ef0c8f12dab33775c77efc6e6834d9d33dc43d697dbbe974a5dab`、ZIPは `29362923afb7e9ef1a498163780280273b4ca04440e9839f2e3aa14972651c0c`。標準160件と比較159件のCTestが通過した。候補一式と検証資料51ファイルのSHA-256、展開アプリの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-output-rename-2026-12-03.tsv)

- 英語2×のPChannel 5で右クリックとF2を試した。`Before` からの入力をEscで取り消し、`Left Keys` をTabとSpaceで確定した。チャンネルへ戻ったフォーカスからF2で再表示し、別起動でも名前を確認した。
- 日本語1×ではKotoeriの実際の変換を使った。変換途中の取消しで `Before` が残り、次の試行では最初のReturnで「日本語」を変換確定し、次のReturnで改名を確定した。元のチャンネルへのフォーカス、別起動の名前、背景とキャプションの初回作成失敗からの復旧を照合した。入力ソースと表示倍率を試験前の状態へ戻した。

## 改名窓のJUCE peerを撤去

候補 `0ddb1a6352ba937bca5d0f0e27650e965973fd78cea526c9942b12812c5d3cfd` では、窓内のJUCE peerを外し、共用AppKitのモーダル、入力、ボタンとアクセシビリティへ接続した。タイトルバーを含め385×94 ptの英語2×の窓は先行と同じ770×188 pxで撮れた。標準ReleaseのCTest 160件と比較構成159件が通過し、署名済みZIPのSHA-256は `4734908680612b3b0095f7e8e22aebdd05a0f4b0aac8cf28258bd0eaa47cbe38`。[AppKitの実装](../../apps/desktop/src/appearance/OutputChannelNameWindow_mac.mm) · [候補のハッシュ](../../local/juce-retirement-dec01/output-name-appkit-window-signed.EKvXZF/sha256)

英語2×のPChannel 5で右クリック・F2・Esc、TabでOKへ移動してSpace、チャンネルのフォーカス復帰、別起動の `Left Keys` を照合した。日本語1×の初回障害から復旧し、Kotoeriの取消し、最初のReturnで変換確定、次のReturnで「日本語」の改名を保持した。別起動の英語試行は48 kHz Core Audioで非ゼロ141,309フレーム、経路・外部コールバック欠落と描画期限超過は各0だった。[英語2×](../../local/juce-retirement-dec01/appkit-output-name-window-proof.uZjJjzZ0/candidate-en2/) · [日本語1×とIME](../../local/juce-retirement-dec01/appkit-output-name-window-proof.uZjJjzZ0/candidate-ja1-initial/)

CT2000X8の保管先で候補253ファイル、試験資料75ファイルのハッシュと展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-output-name-appkit-window-2026-12-03.tsv)

共用のモーダル処理を更新した候補 `947f7885…` でも英語2×の改名とフォーカス復帰、日本語1×の初回復旧と改名を確認した。日本語の連続試験では再表示後の入力が英字になった試行があり、Kotoeriを選んだ状態で再表示し、入力ソースのIDを確かめて変換・取消し・確定・別起動を追試した。[英語2×](../../local/juce-retirement-dec01/appkit-output-modal-single-proof.Avg8BD13/candidate-en2/) · [日本語1×の追試](../../local/juce-retirement-dec01/appkit-output-single-kotoeri-proof.uA6KB3CA/candidate-ja1-kotoeri/)
