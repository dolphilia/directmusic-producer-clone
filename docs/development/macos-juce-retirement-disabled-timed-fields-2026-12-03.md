# ScriptとSegment Triggerの無効な時刻欄

Script Routine Propertiesの複数選択とSegment Trigger Propertiesの空拍で出る5つの無効な時刻欄の枠を、標準構成でReskiaのAppKit面へ移した。比較構成は旧描画を使う。時刻の意味、入力、保存は既存のフォームが扱う。[描画と有効状態](../../apps/desktop/src/editors/TimedEventDialogs.cpp)

署名済みarm64展開実行ファイルは `b836339649998dcfc8c9c1e6b91fa853c858632b0ea81bf58b64bec42d8ae7a2`、ZIPは `dad10489d70cb5ad802acf4304e884216fda4c3f5fb2462e3f368e27938ee2cc`。標準ReleaseのCTest 160件と比較構成159件が通過した。比較の展開候補は `947f7885…`。[候補・署名とCTest](../../local/juce-retirement-dec01/timed-event-disabled-reskia-signed.IcDYYy/)

英語2×で `Timed Event Proof.pro` のScriptを複数選択し、Segment Triggerは空拍を選んだ。先行・新候補で5欄の無効状態と位置が一致し、各画面5欄分の11,760画素が全画素一致した。入力の `Trigger Score.sgp` は全試行でSHA-256 `e2f2724e0698949d4d6176e31061df712c9fc744778624d07c014daefa2970f3` を保持した。日本語1×のScriptでは初回のReskia面作成障害から復旧した。Triggerの2×→1×→2×では元の座標と無効な表示に戻った。[Scriptの画素](../../local/juce-retirement-dec01/appkit-timed-event-disabled-proof.dWwD9853/script-disabled-pixel-comparison.txt) · [Triggerの画素](../../local/juce-retirement-dec01/appkit-timed-event-disabled-proof.dWwD9853/trigger-disabled-pixel-comparison.txt) · [日本語と復旧](../../local/juce-retirement-dec01/appkit-timed-event-disabled-proof.dWwD9853/script-candidate-verified-ja1/) · [倍率往復](../../local/juce-retirement-dec01/appkit-timed-event-disabled-proof.dWwD9853/trigger-candidate-verified-resize-en2/)

再リンクと展開候補の `__TEXT,__text` は `e18ba83822d1e7f2356d86680d0c0b04488c9b6f6283d58765dc7d58bbc9cc34` で一致した。標準でGraphicsを直接参照するアプリ側のオブジェクトが8から7に減り、`TimedEventDialogs.cpp` の参照は0件だった。実画面のログには共用のLabels、Property group frames、Text field backgroundとoutlineのJUCE経路が残る。Script／Triggerのフォームと入力欄を順に移す。[リンク監査](../../local/juce-retirement-dec01/appkit-timed-event-disabled-proof.dWwD9853/linkage/summary.json) · [オブジェクト別の参照](../../local/juce-retirement-dec01/appkit-timed-event-disabled-proof.dWwD9853/linkage/direct-juce-gui-imports.json)

CT2000X8の保管先で候補253ファイル、試験資料511ファイルのハッシュと展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-timed-event-disabled-reskia-2026-12-03.tsv)
