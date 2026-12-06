# FileOutput警告のAppKitモーダル

既存のReskia警告面をAppKitが所有するモーダルに移し、FileOutputのJUCE peerを外した。警告文が長いときは表示範囲を270 ptに保ち、ホイール、Home、Page Up、つまみのドラッグを同じ位置に反映する。スクロールバーの名前と現在位置をアクセシビリティに公開する。警告を閉じると、失敗状態を解除するボタンに戻る。[AppKitの警告窓](../../apps/desktop/src/appearance/FileOutputWarningWindow_mac.mm) · [先行の警告面](macos-juce-retirement-file-output-warning-2026-12-01.md)

arm64の展開実行ファイルは `f0f4386c432f1fd31dce1a9452c7ab5be269ba47d456e1a98ceadde389838426`、ZIPは `2f23a327d3d56568cb6fa06b75f5d4e1c0f4ed23ea27e98cecf3136cf7d6b6e2`。標準ReleaseのCTest 160件と比較構成159件が通過した。[候補とCTest](../../local/juce-retirement-dec01/appkit-timeline-controls-file-output-signed.2FIOe3/)

- 出力先に既存の `Stems1.wav` を置き、短文と長文の両方を通常のWAV Captureから開いた。英語2×の診断PNGは先行と全バイト一致した。ホイール、Home、つまみのドラッグ、Page Upによるスクロール位置の遷移はAXで0→1→0→1→0だった。クリックとEscで閉じ、既存のWAVを保持したまま失敗を解除した。[短文](../../local/juce-retirement-dec01/appkit-file-output-warning-proof.ZooSKRpK/current-short-en2/) · [長文と操作](../../local/juce-retirement-dec01/appkit-file-output-warning-proof.ZooSKRpK/current-long-complete-en2/)
- 解除後に別名で再収録し、Core Audioの48 kHzで発音と停止を確認した。経路・外部コールバックの欠落と描画期限超過は各0件、停止後のブロックピークも0だった。2本のWAVは各117,760フレーム、ステレオ16 bit PCMで有音だった。[再収録](../../local/juce-retirement-dec01/appkit-file-output-warning-proof.ZooSKRpK/current-retry-en2/)
- 英語・日本語1×の初回描画失敗から復旧した。同じ画面で2×→1×→2×と切り替え、リサイズ時の前フレーム保持からの再描画と操作を照合した。[英語1×](../../local/juce-retirement-dec01/appkit-file-output-warning-proof.ZooSKRpK/file-output-warning-candidate-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/appkit-file-output-warning-proof.ZooSKRpK/file-output-warning-candidate-1x-ja/) · [倍率の往復](../../local/juce-retirement-dec01/appkit-file-output-warning-proof.ZooSKRpK/file-output-warning-candidate-resize/)

同じ候補で横Timelineの定規、トラック選択、ヘッダー、音色、Waveレイヤーの旧描画を比較構成へ分離した。縦表示中は背後にある横の操作面を隠し、再生中に縦→横→縦と切り替えても同じ演奏が続いた。横へ戻ったときの定規と縦表示中のアクセシビリティ、48 kHzでの音声欠落0件と停止を確認した。[切り替え試験](../../local/juce-retirement-dec01/appkit-timeline-counterbalanced-proof.VPViF2Z6/toggle-candidate/)

再リンクの `__TEXT,__text` は展開候補と一致した。標準の `Timeline.cpp` にJUCE Graphicsの直接参照は0件。JUCE Graphicsのシンボル行は872件から853件に減り、描画専用42オブジェクトでJUCEヘッダーの参照は0件だった。標準の最終リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[リンク監査](../../local/juce-retirement-dec01/appkit-file-output-warning-proof.ZooSKRpK/current-audit/linkage/summary.json) · [コンパイル単位ごとの参照](../../local/juce-retirement-dec01/appkit-file-output-warning-proof.ZooSKRpK/current-audit/linkage/direct-juce-gui-imports.json)

CT2000X8へ候補253件、FileOutputの検証資料647件、Timelineの検証資料968件を保管し、全ファイルのハッシュと展開バンドルの署名を照合した。FileOutputの資料は長い衝突試験パスを保持するためtarに収めた。[保管台帳](../../local/external-storage/juce-retirement-timeline-file-output-2026-12-04.tsv)
