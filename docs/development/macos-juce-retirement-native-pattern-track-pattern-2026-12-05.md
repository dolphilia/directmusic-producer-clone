# 内蔵Pattern TrackのPatternタブをAppKitへ直接接続

2026-12-05。段階4・6b。Pattern名、Length、Time Signature and Grid、Variation Resetを浮動PropertiesのAppKit窓へ直接載せた。名前と設定の変更は既存の編集履歴に接続し、Lengthと拍子のシートの親をAppKit本文にした。Tabは名前・長さ・拍子・Variation Resetを巡回する。[AppKit本文](../../apps/desktop/src/editors/NativePatternTrackPatternProperties_mac.mm) · [文書への接続](../../apps/desktop/src/editors/ProducerProperties.cpp)

再展開した署名済みarm64実行ファイルは `6b125dbdec62d8e655bb403a92e3491e53463401cd6c28fbf5b2d6ecfcb454f3`、ZIPは `9af9edd51b8f42b939c1160f53da1ce69b628cc7eb15487e03203e59a2b890e4`。標準160件と比較159件のCTestが通過した。再リンクの `__TEXT,__text` は候補と一致し、描画専用139オブジェクトのJUCEヘッダー参照は0件、標準リンクは `juce_graphics` 18入力と `juce_gui_basics` 5入力だった。[候補とCTest](../../local/juce-retirement-dec01/appkit-native-pattern-track-pattern-signed.XbOC21/) · [リンク監査](../../local/juce-retirement-dec01/appkit-native-pattern-track-pattern-signed.XbOC21/linkage/linkage/summary.json)

- `Project2.pro` の `Segment1.sgp` を開き、英語2×と日本語1×で名前のEsc、TabとShift＋Tab、拍子シートの表示・取消し、Undo／Redo、保存と別起動を比較した。日本語IMEで「日本語」を変換・確定して別起動で復元した。各試験でPattern本文の埋め込みpeerは0件だった。[英語](../../local/juce-retirement-dec01/appkit-native-pattern-track-pattern-proof.C468t6/signed-pattern-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-native-pattern-track-pattern-proof.C468t6/signed-pattern-ja1/) · [IME](../../local/juce-retirement-dec01/appkit-native-pattern-track-pattern-proof.C468t6/signed-pattern-ime-retry-ja1/)
- 日英の `Pattern Track Proof` を保存したSGPは先行と `a7d28b2081ba0bdf3bb6fff25ffe9238283ba0a44689376f16be052a7be91412` で全バイト一致し、独立RIFF検査で内蔵Patternの `UNAM` だけが変わった。日英とIMEの範囲WAVは先行版と全バイト一致し、48 kHz・ステレオ203,689フレームだった。実機Core Audioで最初の演奏の発音19,596フレーム、二度のStop後のピーク0を確認した。[保存RIFFと範囲WAV](../../local/juce-retirement-dec01/appkit-native-pattern-track-pattern-proof.C468t6/verified-audio/results.json)

署名済み候補と検証資料をCT2000X8へ保管した。[保管台帳](../../local/external-storage/juce-retirement-native-pattern-track-pattern-2026-12-05.tsv)
