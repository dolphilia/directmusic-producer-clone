# Signpost Group PropertiesのAppKit本文

2026-12-05。段階4・6b。Signpostイベントを選んだときに表示するGroupのタブ、候補一覧とCadenceを共用のAppKit窓へ直接配置した。共用窓は実際にJUCE本文を選んだときにpeerを用意する。既存のイベント編集、合成結果でのCadenceの表示切替、履歴と保存値を使う。[本文と候補](../../apps/desktop/src/editors/NativeSignpostProperties_mac.mm) · [イベントの読込みと変更](../../apps/desktop/src/editors/ProducerProperties.cpp) · [共用の浮動窓](../../apps/desktop/src/Main.cpp)

受入候補は展開済みarm64実行ファイル `99ca6e6f05f94bc1d6baf063dbfbb1c54033f33a2755ade349418f2e76c2347d`。同じ候補でWave項目も受け入れ、署名、標準ReleaseのCTest全160件、比較構成全159件、リンク監査を確認した。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-wave-corner-signpost-signed.gZOyH6/) · [Wave項目と同候補の記録](macos-juce-retirement-native-wave-item-2026-12-05.md) · [外部保管台帳](../../local/external-storage/juce-retirement-wave-item-signpost-group-2026-12-05.tsv)

`S4 Integration.pro` の `Embedded.sgp` でGroup Fのイベントを選んでF11を押した。英語1280 pt・2×と日本語900 pt・1×で、候補をEscで閉じ、Fを保持した後にEを選んだ。Cadenceはグループの変更後も有効で、チェックを外して保存した。別起動とUndo／Redoを照合した。続けて共用窓をSignpost Trackへ切り替え、Track Group 1→2、Activity Bypass→Medium Highを確認した。イベント本文表示中の埋め込みpeerは0件だった。[英語の操作と候補の診断PNG](../../local/juce-retirement-dec01/appkit-native-signpost-pane-proof.VPy3oX/final-en2/) · [日本語の操作と初回復旧](../../local/juce-retirement-dec01/appkit-native-signpost-pane-proof.VPy3oX/final-ja1/)

英語2×では先行と同じ391×200 ptの窓、70×18 ptの入力欄、72×90 ptの一覧を確認した。閉じた欄の5,040画素は一致し、8行のクリック領域も一致した。本文ではタブの幅が4 pt小さく、CadenceのAX領域は上下左右に1 ptずつ広がった。日本語では本文と候補一覧それぞれで初回サーフェス作成失敗の後に通常操作へ復帰した。[矩形・クリック領域・画素差](../../local/juce-retirement-dec01/appkit-native-signpost-pane-proof.VPy3oX/signpost-choices-report-en2.json)

独立RIFF照合で、Signpostのフラグが `0x8020 → 0x10`、Track Groupが `1 → 2`、Activityが `1` になり、tick 3,072と小節値1を保持した。イベントとTrackの編集後の保存SGPは日英・先行・別起動で全バイト一致した。SHA-256は `08b1d2119fc08368f85f6ab4d581757fb785c1158756342ee863720f5847f8b2`。[保存履歴と独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-signpost-pane-proof.VPy3oX/signpost-choices-report-en2.json)

48 kHz、16 bit、ステレオ、192,000フレームの範囲WAVは先行と全バイト一致した。SHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。通常の先頭再生は48 kHzのCore Audioで自然終了し、先行と同じDLS 384,000フレーム、非ゼロ1,590,287フレーム、ピーク0.141311884を確認した。音声コールバック欠落、締切超過、ルーティング欠落は各0件だった。[範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-native-signpost-pane-proof.VPy3oX/final-audio/report.json)
