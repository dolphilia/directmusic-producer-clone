# 浮動窓・SecondaryとDesignerボタンの入力型

浮動ツールバーの閉じるボタン、Secondaryの枠番号、Band・DLS・Wave・Style・ChordMapの操作ボタンを共用入力型に移した。標準のボタン面は先行と同じReskiaとAppKitが描く。標準で `TextButton` を直接生成する翻訳単位は9から4へ減った。[共用入力型](../../apps/desktop/src/appearance/EditorControlButton.h)

署名済みarm64展開候補のSHA-256は `566c88806d241eb4994d315551a9bfd6d2281149f77e5b3dfc840143780b3e69`、ZIPは `92cffb219ea7c0e5d95c0ad40c37e4bd1421fabafb6890e2f4899a4b17dae2cc`。標準Release160件と比較構成159件のCTestが通過した。描画専用63オブジェクトにJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名・CTestとリンク監査](../../local/juce-retirement-dec01/appkit-button-input-hosts-signed.0CXuvx/)

日本語1×でStandardを浮動化し、キーと閉じるボタン、ドラッグの取消し、主窓への復帰と初回描画障害からの復旧を照合した。英語2×のSecondaryではBookmarkからCue AとChimeを呼び出し、枠番号から設定を開いて取消しとAfter Prepare Timeの確定を行った。待機中の取消し、同時再生と個別停止、浮動化と再ドックを行い、5枠を別起動から復元した。[浮動ツールバー](../../local/juce-retirement-dec01/appkit-button-input-hosts-proof.FnxKe6/floating-standard-ja1/) · [Secondaryと別起動](../../local/juce-retirement-dec01/appkit-button-input-hosts-proof.FnxKe6/cues-reskia/)

Secondaryの48 kHz実行は1,668 callback、Wave 48,000フレーム、Motif DLS 115,712フレームだった。停止後ピーク、外部callback欠落と期限超過は0だった。別プロセスでCue Aを0〜30,720 tickぶん書き出した48 kHz・16-bitステレオWAVは960,000フレーム、ピーク3,878で、先行と全バイト一致した。SHA-256は `ffcec9b994066538215185843d2c50180e42819ffa27659ac55bd2a7c9a844da`。[再演奏とWAV](../../local/juce-retirement-dec01/appkit-button-input-hosts-proof.FnxKe6/secondary-audio.json)

署名候補265ファイルと検証資料175ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-button-input-hosts-2026-12-04.tsv)
