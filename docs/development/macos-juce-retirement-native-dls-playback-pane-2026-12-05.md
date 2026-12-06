# DLS RegionのSample/PlaybackをAppKitへ直接接続

2026-12-05。段階4・6b。浮動PropertiesのSample/Playback本文をAppKitへ直接載せた。Wave設定を継承する状態、上書き、切り詰めと圧縮、ループ方式・開始・長さを既存のDLS編集に接続した。Waveとリージョンの設定の解決、文書コマンドと履歴を共用する。[AppKit本文](../../apps/desktop/src/editors/NativeDlsPlaybackProperties_mac.mm) · [文書への接続](../../apps/desktop/src/editors/ProducerProperties.cpp)

再展開した署名済みarm64実行ファイルは `4f711242dfbc6e011b60b3037acf3ab43c117de6fdce36b3f885c754b54e4100`、ZIPは `e06f2d909cada293a25dad977172183edf3ab41b9d26fe3ed5af36187fdd9f89`。標準160件と比較159件のCTestが通過した。再リンクの `__TEXT,__text` は候補と一致し、描画専用136オブジェクトのJUCEヘッダー参照は0件、標準リンクは `juce_graphics` 18入力と `juce_gui_basics` 5入力だった。[候補とCTest](../../local/juce-retirement-dec01/appkit-native-dls-playback-pane-signed.RekCt5/) · [リンク監査](../../local/juce-retirement-dec01/appkit-native-dls-playback-pane-signed.RekCt5/linkage/linkage/summary.json)

- `BandProject.pro` のMac Toneで、日英それぞれ継承時の無効なLoop、ラジオとスピン、入力中のTab・Esc、Regionへのタブ往復、矢印によるLoop and Release選択、Undo／Redo、保存・別起動を確認した。英語の倍率変更、日本語の初回の面生成を失敗させ、操作と診断画像の復旧を確認した。候補のSample/Playbackでは日英とも埋め込みpeerは0件だった。[英語](../../local/juce-retirement-dec01/appkit-native-dls-playback-pane-proof.ZAsoXE/candidate-en2-dls-direct/) · [日本語](../../local/juce-retirement-dec01/appkit-native-dls-playback-pane-proof.ZAsoXE/candidate-ja1-dls-direct/)
- 日英と先行版のDLPは `7e99d9899308c8f12fbe43baee9f77309dbaf66e66d1776b6bdec3d84e933c7c` で全バイト一致した。変更は対象リージョンの `wsmp` と `prlp` に限られ、Loop and Release、開始501、長さ1,200を独立RIFF検査で確認した。0〜6,144 tick、48 kHzの範囲WAVは `3b68676a9d2b6f10a45ed51d643d905bee8f375d2b5c5fb089a6b287841b7e73` で全バイト一致した。候補のCore Audio callbackでは最初の再演奏にDLS発音20,624フレームがあり、二度のStop後のピークは0だった。[RIFF](../../local/juce-retirement-dec01/appkit-native-dls-playback-pane-proof.ZAsoXE/playback-riff.json) · [範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-native-dls-playback-pane-proof.ZAsoXE/audio/)
- 782 × 408 pxの診断画像は日英とも先行版から319,056画素中4,163画素が異なった。両ループ数値欄の幅が先行版より15 pt短いことをAX座標から特定した。幅を先行版に戻し、Regionとの統合候補で再照合する。[診断画像の画素差](../../local/juce-retirement-dec01/appkit-native-dls-playback-pane-proof.ZAsoXE/diagnostic-pixels.txt)

署名済み候補と検証資料をCT2000X8に保管し、ハッシュと展開バンドルの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-dls-playback-pane-2026-12-05.tsv)
