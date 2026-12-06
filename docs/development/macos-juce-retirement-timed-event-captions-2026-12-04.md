# 時刻イベントと演奏境界のキャプション

標準のSegment TriggerとScript Routineの見出し、演奏境界の文書名からJUCEラベルを外した。時刻イベントの文字は共用の読み取り専用コンポーネントから取得し、配置・有効状態・字揃えの変更からAppKit面を更新する。親窓の描画コールバックを更新に使っていた経路を外した。[時刻イベント](../../apps/desktop/src/editors/TimedEventDialogs.cpp) · [演奏境界](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名済みarm64展開候補 `70e38252dee119e2abcf2c68cb3f7545c769dc915a59efdc586209981ec39d8e`。ZIPは `c4b42dcacf6e04222bff6386188375bc2c827db407814da76ef7cce13ea04426`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-timed-event-captions-signed.yHnLi8/) · [外付け保管台帳](../../local/external-storage/juce-retirement-timed-event-captions-2026-12-04.tsv)

英語2×でSegment TriggerのStart Time Tickを215、日本語1×でScript Routineを−16に変更した。Escで元に戻し、OK、Undo／Redoと保存を照合した。両方の保存SGPは先行と全バイト一致した。日本語ではキャプション面の初回作成失敗から復旧した。同じ候補のSegmentのBoundaryタブで、文書の演奏境界、ImmediateとStart at next markerの読み取りを確認した。[保存の比較](../../local/juce-retirement-dec01/appkit-timed-event-captions-proof.uPrY8N/saved-comparison.txt) · [日本語の復旧](../../local/juce-retirement-dec01/appkit-timed-event-captions-proof.uPrY8N/candidate-script-fault-ja1/) · [演奏境界](../../local/juce-retirement-dec01/appkit-timed-event-captions-proof.uPrY8N/performance-boundary-verified/)
