# DLSとSignpostの専用警告

2026-12-01（日本時間）。段階2。`ProducerWarningDialog` の3レイアウトの背景、警告記号、本文、ボタン帯とOKを `ClassicWarningPaint` で専用NSViewへ描画した。本文は固定ReskiaのSkParagraphで組み、既存の矩形内で縦中央に配置する。既存のウィンドウがモーダル状態、AX、マウスとキー入力を仲介し、タイトルバーはmacOSが描画する。比較構成には移行前の描画を残した。[警告の接続](../../apps/desktop/src/Main.cpp) · [専用描画](../../apps/desktop/src/appearance/ClassicWarningPaint.cpp)

## 候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `51c2b2a7a705d110895c4bd107d720ce00401a8fa126fcc8e60a53d09fa2dd5f` |
| アドホック署名済みZIP | `c8763384ebc7bdbf5582d4e9add76bda2610d417fdefc4aab43f28d6fdb56082` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| DLSの入力 `Start Length Proof.pro` | `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204` |
| 参照不足の `Project2 Study.pro` | `d437633006d81cd6efe8d4ae3d861547121cc133a74d48c3082fcc1fc3491a5f` |
| 一致する和音がない入力 `Project2 Study.pro` | `0ff38d55d90e56a15a017648d30c166a145df727fc78c3f7e91e0c26084f8c02` |

先行候補はFileOutputの警告を移行した `188e8132…`。新候補はZIPから空の場所に展開し、arm64と `codesign --verify --deep --strict` を確認した。標準ReleaseはCTest全160件、比較構成は全159件が通過した。専用描画の依存記録にJUCEヘッダーはなかった。[候補と描画依存](../../local/juce-retirement-dec01/application-warning-candidate/) · [標準CTest](../../local/juce-retirement-dec01/application-warning-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/application-warning-compat-ctest.log)

## 操作と画面

| 入口 | 照合結果 |
| --- | --- |
| 空のDLS CollectionのInstrumentsからInsert Instrument | 410×140 ptの本文とOKを表示した。閉じるとProject Treeへフォーカスが戻った。ProjectとSegmentは試験前と全バイト一致し、DLPは生成されなかった。[先行](../../local/juce-retirement-dec01/application-warning-dls-baseline-en/) · [新候補](../../local/juce-retirement-dec01/application-warning-dls-candidate-en/) |
| Chordmap／Style／Patternの前提を満たさない `Warning.sgp` のCompose Chords | 391×165 ptの警告に不足する参照とAudition (Design) Onlyの案内を表示した。[先行](../../local/juce-retirement-dec01/application-warning-signpost-baseline-en/) · [新候補](../../local/juce-retirement-dec01/application-warning-signpost-candidate-en/) |
| Group AのSignpostに対してChordmapがGroup Fのみを持つ `Warning.sgp` のCompose Chords | 391×126 ptの警告に一致する和音がない旨を表示した。両Signpost試験で閉じるとCompose Chordsへフォーカスが戻り、Projectと `Warning.sgp` は試験前と全バイト一致した。[入力の生成](../../local/juce-retirement-dec01/application-warning-mismatch-fixture.cpp) · [先行](../../local/juce-retirement-dec01/application-warning-mismatch-baseline-en/) · [新候補](../../local/juce-retirement-dec01/application-warning-mismatch-candidate-en/) |

日英の各1×／2×で3件とも通常の入口から開いた。英語2×ではOKの押下と解放、日本語2×ではReturnとEscを照合した。先行候補とAX上の本文・OK・タイトルの矩形は全件一致した。折返しはそれぞれ4行、6行、3行で一致し、2×で文字画素の上端は最大2画素上に移った。`--snapshot-application-warning` のPNGと画面のクライアント領域は、OS枠の境界を除く領域でRGB差が最大1だった。[英語1×](../../local/juce-retirement-dec01/application-warning-dls-candidate-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/application-warning-dls-candidate-1x-ja/) · [日本語2×](../../local/juce-retirement-dec01/application-warning-signpost-candidate-ja/)

`PRODUCER_APPLICATION_WARNING_SURFACE_FAILURE=initial` では英語1280 ptでAppKitの状態表示から復旧し、DLS警告のクリックとフォーカス復帰を確認した。`resize` ではSignpost警告を開いたまま同じ画面で2×→1×→2×と切り替え、前フレームを保持した。復旧後はOS枠の境界を除く229,500画素が切替前と一致した。表示倍率は元の2×に戻した。倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[初回失敗](../../local/juce-retirement-dec01/application-warning-dls-candidate-initial/) · [倍率変更と復旧](../../local/juce-retirement-dec01/application-warning-candidate-resize/)
