# DLS Conditionsの操作面とAppKit浮動窓

2026-12-04（日本時間）。DLS Conditionsの試聴先一覧と追加・削除・編集をAppKitの操作部に移し、Reskiaで枠とアイコンを描く。ドックでは既存の配置を使い、浮動時はSynth Statusと同じAppKit窓に載せる。浮動本文の埋め込みJUCE peerを外した。短い浮動窓を画面下端に置くとシートの影響で位置がずれたため、編集シートは主窓に付け、確定・取消し後に浮動窓の編集ボタンへフォーカスを戻すよう修正した。[DLSの操作面](../../apps/desktop/src/appearance/NativeDlsAuditionControls_mac.mm) · [試聴先の保存](../../apps/desktop/src/appearance/DlsConditionsToolbar.cpp) · [浮動窓](../../apps/desktop/src/appearance/NativeFloatingPalette_mac.mm)

展開arm64実行ファイル `f08a108c858a29174b0bf2e050bd6e53abef98a3643eb85983cefe18a5bd44a3` で、英語2×と日本語1×の試聴先切替、一覧のEsc、無効・有効、浮動化、フォームの取消しとフォーカス復帰、ドラッグの取消し、別起動と再ドックを確認した。299×55 ptの浮動窓は画面下端付近の位置を保ち、別起動でも同じ位置へ戻った。削除後は内蔵シンセを選び、試聴先が空の設定を確認した。標準160件と比較159件のCTestが通過した。同実行コードの描画専用77オブジェクトにJUCEヘッダー参照は0件。リンクには `juce_graphics` 18と `juce_gui_basics` 5がある。[日英の実画面](../../local/juce-retirement-dec01/appkit-native-output-status-focus-proof.5QBlj8/dls/) · [出荷形式候補・CTest・監査](../../local/juce-retirement-dec01/appkit-native-output-status-palette-signed.lTBOBu/)

先行試作 `8128c382…` で英語2×の32 kHz／Level 1への編集、重複名と範囲外・小数の警告、日本語1×の「試聴 Fixture 32k」／Level 2の追加と別起動を照合した。その日本語設定を使い、候補 `f08a108c…` と先行 `55eb4227…` で固定範囲を書き出した。48 kHzの96,000フレームと44.1 kHzの88,200フレームは各々全バイト一致した。実機Core Audioの48 kHz試聴ではDLSが候補46,494フレーム、先行47,006フレーム出力され、各試聴の停止後は無音、ピークは先行と一致した。素材のファイルは全試行で操作前後に一致した。[フォームと別起動](../../local/juce-retirement-dec01/appkit-native-dls-audition-palette-proof.50YxR7/forms/) · [範囲WAVと試聴](../../local/juce-retirement-dec01/appkit-native-dls-toolbar-audio-proof.ISOTfI/dls-target-form-audio/report.json)

候補2種と実画面・音声の検証資料をCT2000X8へ保管し、各ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-dls-toolbar-2026-12-04.tsv)
