# DLSとFile Detailsの表示ラベル

DLS InstrumentのラベルとCollectionの通知、共用File Detailsの見出し・日付・容量のラベルを共用のラベル状態とAXへ移した。入力欄、選択範囲、コピー、通知の条件は既存の処理を使う。標準Releaseで `Label` を直接生成する翻訳単位は7から5へ減った。[DLSの実装](../../apps/desktop/src/editors/DlsEditor.cpp) · [共用ラベル](../../apps/desktop/src/appearance/NativePropertyControls.h)

展開候補の実行ファイルSHA-256は `fd6dc86dce5ee6846d865167d61f0e9fa00cd162752025bc19d6a61dd0efe36c`、ZIPは `b6ab2e540f5ec057e53b3bac4dbe3e5e2ce44274fba2993f6b70ad099e010c53`。arm64の署名を照合し、標準Release 160件、比較構成159件のCTestが通過した。標準リンクは `juce_graphics` 18入力と `juce_gui_basics` 5入力で、描画専用63オブジェクトのJUCEヘッダー参照は0件だった。[署名候補と監査](../../local/juce-retirement-dec01/appkit-dls-file-details-labels-signed.Cy0wkj/)

DLSは日英でInstrument、Region、Envelope、SampleとPCMを確認し、日本語1×で初回描画失敗から復旧した。英語2×ではループ360フレームを設定し、履歴と別起動で復元した。保存DLPは先行と同じ `783f86b304c0a9f4f438638816ea2da5a23d37a4c8a8d4512f2062326243d6ce`。48 kHzの鍵盤試聴でDLS 19,968フレームと非ゼロ19,912フレームを確認し、停止後のピーク、配送欠落、外部callback欠落と期限超過は0だった。先行との画素比較では上記5状態の各4,034,560画素中12,322画素が異なり、最大RGB差は4だった。[DLSの操作と監査](../../local/juce-retirement-dec01/appkit-dls-file-details-labels-proof.GFZn1i/collection/) · [画素と48 kHzの比較](../../local/juce-retirement-dec01/appkit-dls-file-details-labels-proof.GFZn1i/display-comparison.txt)

File DetailsはSegmentの日英とContainer参照の英語で照合した。パス選択とクリップボードが元の文字列と一致し、直接入力とDeleteでパスを変更できないことを確認した。設計用・実行用とCacheの表示を開き、外部ランタイムファイルが欠ける場合の値も確認した。英語2×の3比較状態では各672,400画素中5,259画素が異なり、最大RGB差は6だった。試験でProject内の全ファイルを保持した。ContainerのAppKitシートは主窓からAXを取得して再試験した。[File Detailsの画面・コピー・保存値](../../local/juce-retirement-dec01/appkit-dls-file-details-labels-proof.GFZn1i/)

候補265ファイルと検証資料435ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-appkit-file-details-dls-labels-2026-12-04-2026-12-04.tsv)
