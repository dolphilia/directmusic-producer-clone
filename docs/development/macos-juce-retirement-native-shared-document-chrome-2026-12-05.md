# 共有子文書のタイトルと外枠をAppKit主窓に配置

2026-12-05。段階6b。共有方式も、タイトル、境界とボタンの位置をAppKit主窓の配置用ビューから求める。タイトルのドラッグと枠によるサイズ変更は、同じ窓の座標で判定する。重なって見えなくなる領域は文書順から計算する。編集本体と文書順は既存のコンポーネントに残る。[共有子文書の外枠と入力](../../apps/desktop/src/appearance/Workspace.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `571585d06fd14a24e6366675ce270d1fe7cb526fb614616596bf48083e5b498a` |
| 署名済みZIP | `b322c286f9cbb92a39429acdd5c7dc11473413176df7fda60d63fb7a94984713` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

英語2×で `Windows Focus Baseline.pro` の `DenseStrips` と `Velocity` を使い、移動、リサイズ、重ね順、最小化・最大化と復元、ボタンとCommand＋Wによる閉鎖を確認した。共有方式では各タイトルボタンのAX位置・有効状態が先行 `36ff9613…` と一致した。移動・サイズ変更・重なりの各画面でタイトル付近を比較し、計155,344画素が全て一致した。独立方式でも同じ2文書の操作を照合した。[先行](../../local/juce-retirement-dec01/appkit-native-shared-document-chrome-proof.nhF22B/reference-shared-en2/) · [共有方式](../../local/juce-retirement-dec01/appkit-native-shared-document-chrome-proof.nhF22B/candidate-shared-en2/) · [独立方式](../../local/juce-retirement-dec01/appkit-native-shared-document-chrome-proof.nhF22B/candidate-independent-en2/) · [画素の比較](../../local/juce-retirement-dec01/appkit-native-shared-document-chrome-proof.nhF22B/chrome-pixels.txt)

共有・独立方式では再生を続けながらズームし、48 kHzで非ゼロ出力と停止後のピーク0を照合した。外部コールバックの欠落と描画試験中の音声期限超過は各試行とも0件だった。英語2×で外枠の初回描画失敗からの復旧、日本語1×で倍率往復時の前フレーム保持と復旧後の入力を確認した。[初回復旧](../../local/juce-retirement-dec01/appkit-native-shared-document-chrome-proof.nhF22B/candidate-initial-en2/) · [倍率往復](../../local/juce-retirement-dec01/appkit-native-shared-document-chrome-proof.nhF22B/candidate-resize-ja1/)

標準ReleaseはCTest全160件、比較構成は全159件が通過した。再リンクした実行コードは展開バイナリと一致し、描画専用140オブジェクトのJUCEヘッダー参照と、アプリ側73オブジェクトの直接描画・組版・画像参照は各0件だった。JUCEの静的入力は `juce_graphics` 18、`juce_gui_basics` 5が残る。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-native-shared-document-chrome-signed.gLhreZ/)

候補267件と検証資料405件のハッシュ、展開バンドルの署名をCT2000X8の保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-native-shared-document-chrome-2026-12-05.tsv)
