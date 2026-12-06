# ステータスバーからJUCEラベルを外す

標準のステータスバーは、本文、選択状態、経過時刻、位置、Bandの値をAppKit面へ直接描く。読み取り専用のAX値とツールチップは既存の表示内容を引き継ぐ。日本語の位置欄の幅は描画と同じReskiaの書体で決める。[実装](../../apps/desktop/src/Main.cpp)

署名済みarm64展開候補 `a65892562adc6bd69985adbfc0bca0604f1ea29570e2e70ccc1ac6d9ea9447bb`。ZIPは `7dc2460f359939f099f6b953f566dc750a214d3e67ed6598a58665e024e7b00e`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトのJUCEヘッダー参照は0件、標準リンクの `juce_graphics` は18入力、`juce_gui_basics` は5入力だった。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-status-readouts-signed.qtUTxZ/) · [外付け保管台帳](../../local/external-storage/juce-retirement-status-readouts-2026-12-04.tsv)

英語2×で `Transport Proof` の停止・有限ループ後と、ステレオWaveの拡大前後を照合した。比較したステータス欄のAX値と寸法は先行と一致した。198,832画素のうち44画素に差があり、各チャンネルの最大差は2階調だった。Waveのズームは `1:64` から `1:32` へ変化し、`48000 Hz 16 bit Stereo, 48000 samples` を表示した。[先行との比較](../../local/juce-retirement-dec01/appkit-status-readouts-proof.c8Fp5C/comparison.txt)

48 kHzの実機再生で3回の有限ループを通過し、11.001625秒で自然停止した。再演奏、Stop後のピーク0、外部コールバック欠落とレンダー期限超過0件を確認した。日本語1×では初回の描画面作成失敗から復旧した後、再生と停止を照合した。[英語の試行](../../local/juce-retirement-dec01/appkit-status-readouts-proof.c8Fp5C/candidate-status-loop-en2/) · [日本語の復旧](../../local/juce-retirement-dec01/appkit-status-readouts-proof.c8Fp5C/candidate-status-fault-ja1/)
