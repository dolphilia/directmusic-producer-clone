# 内蔵Pattern TrackのGroupとFlagsをAppKitへ直接接続

2026-12-05。段階4・6b。Track Group AssignmentとFlagsを浮動PropertiesのAppKit窓に直接載せた。共用のTrack本文に単一グループの一覧を接続し、既定状態、無効なフラグ、Transitionの読取り表示を保った。確定は既存のTrack更新と文書履歴を使う。[共用AppKit本文](../../apps/desktop/src/editors/NativeTimedTrackProperties_mac.mm) · [Pattern Trackへの接続](../../apps/desktop/src/editors/ProducerProperties.cpp)

再展開した署名済みarm64実行ファイルは `6674075f84172c98b6b5f86e5687741c0ee4cef3ff202a55db7b9a217dcdba22`、ZIPは `1fc09c997367c99c402d531b5374584237b1e5c4922845008cc989c7770b876d`。標準160件と比較159件のCTestが通過した。再リンクの `__TEXT,__text` は候補と一致し、描画専用139オブジェクトのJUCEヘッダー参照は0件、標準リンクは `juce_graphics` 18入力と `juce_gui_basics` 5入力だった。[候補とCTest](../../local/juce-retirement-dec01/appkit-native-pattern-track-group-flags-signed.PHTk96/) · [リンク監査](../../local/juce-retirement-dec01/appkit-native-pattern-track-group-flags-signed.PHTk96/linkage/linkage/summary.json)

- `Project2.pro` の `Segment1.sgp` で、英語2×と日本語1×の一覧のEsc、Group 3から2への変更、Enable Playの切替、Undo／Redo、保存と別起動を照合した。両タブで埋め込みpeerは0件だった。保存SGPは先行と `b6eb4e9fcef476e6d288fc5f0ceb3895305dbe424e561885bfa8953d799de1be` で全バイト一致した。独立RIFF検査で `trkh` のグループビットと `trkx` のEnable Playだけが変わった。[英語](../../local/juce-retirement-dec01/appkit-native-pattern-track-group-flags-proof.6rb3es/signed-groups-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-native-pattern-track-group-flags-proof.6rb3es/signed-groups-ja1/) · [RIFF](../../local/juce-retirement-dec01/appkit-native-pattern-track-group-flags-proof.6rb3es/riff-results.json)
- 設定前と保存後の0〜6,144 tickの範囲WAVを先行版、英語候補、日本語候補で照合した。48 kHz・ステレオ203,689フレームの6本は全バイト一致した。[範囲WAV](../../local/juce-retirement-dec01/appkit-native-pattern-track-group-flags-proof.6rb3es/group-wav.json)

署名済み候補と検証資料をCT2000X8へ保管した。[保管台帳](../../local/external-storage/juce-retirement-native-pattern-track-group-flags-2026-12-05.tsv)
