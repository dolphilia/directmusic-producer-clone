# FileOutputの出力先衝突と専用警告

2026-12-01（日本時間）。段階2。`FileOutputWarning` の本文、警告記号、背景、ボタン帯とOKを専用NSViewへ移した。固定ReskiaとSkParagraphで同じ本文を測定して描き、スクロール位置をクリップに反映する。長文の縦スクロールバーは既存の専用面を使う。入力量、表示領域、スクロール操作、AXと閉鎖結果は既存のウィンドウ・ビューポートが仲介する。タイトルバーと保存パネルはmacOSが描画する。[警告の接続](../../apps/desktop/src/Main.cpp) · [専用描画](../../apps/desktop/src/appearance/ClassicWarningPaint.cpp)

## 展開候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `188e81325000d202f8ba3cbab255cf876ee37f099d431e33a9a63a939e117797` |
| アドホック署名済みZIP | `a30907af83717a1920ce4b4561064586351b0fe324d81c09d311ad2e76020d0b` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Path Designer Proof.pro` | `6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69` |
| 既存 `Stems1.wav` | `6f177e5df868da82617d9c988e2cdea7b81d09bc2bbc2733623cece988ae5883` |

先行候補は共通警告を移行した `d1c016e1…`。空の場所への展開後にarm64と `codesign --verify --deep --strict` を確認した。標準Releaseの全160件と比較構成の全159件のCTestが通過した。専用描画のコンパイル依存はJUCEヘッダーを含まない。[候補と描画依存](../../local/juce-retirement-dec01/file-output-warning-candidate/) · [標準CTest](../../local/juce-retirement-dec01/file-output-warning-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/file-output-warning-compat-ctest.log)

## 衝突と再試行

`Path Designer Proof.pro` の作業コピーを開き、同じ出力ディレクトリに `Stems1.wav` を置いた状態で `Stems.wav` の収録を開始した。英語1280 pt・2×の共通パスでは警告は両候補とも411×181 ptで、本文の6行の折返しとOKのAX矩形が一致した。警告のOKを押下・解放するとClear failed WAV captureにフォーカスが戻り、解除すると出力先が空に戻った。日本語900 pt・2×ではReturnで閉じた。両試験で `Stems.wav` は生成されず、既存の `Stems1.wav` と入力Project一式を保持した。[先行候補](../../local/juce-retirement-dec01/file-output-warning-compare-en/) · [英語2×](../../local/juce-retirement-dec01/file-output-warning-candidate-en/) · [日本語2×](../../local/juce-retirement-dec01/file-output-warning-candidate-ja/)

英語の試験では解除後に別名を選び、WAV Captureを開始し、Play From StartでSend Arrangementを演奏して確定した。内蔵スピーカーのCore Audio callbackで発音を確認した。独立したWAV読み取りでFileOutputの2本とも48 kHz・ステレオ・16 bit PCM、各118,272フレームで有音を確認した。先に置いた `Stems1.wav` は再収録後も元と全バイト一致した。[収録中のモニター値](../../local/juce-retirement-dec01/file-output-warning-candidate-en/recording.json) · [確定後のモニター値](../../local/juce-retirement-dec01/file-output-warning-candidate-en/captured.json) · [WAVの独立読取](../../local/juce-retirement-dec01/file-output-warning-candidate-en/retry-wav.json)

936バイトの出力ディレクトリで本文の表示領域を270 ptに制限し、縦スクロールバーを表示した。組版結果の高さは先行の321 ptから288 ptに変わった。本文をホイールで末尾へ移動し、衝突ファイル名とエラーの最終行が読めること、OKの位置がスクロール前後と両候補で一致することを確認した。Escで閉じて解除した。[長文の先行候補](../../local/juce-retirement-dec01/file-output-warning-compare-long2/) · [新候補の長文](../../local/juce-retirement-dec01/file-output-warning-candidate-long2/)

## 診断と画素

`--snapshot-file-output-warning` は警告窓のAppKitクライアント領域をPNGに保存する。英語2×の画面と診断でOS枠の境界を除く222,780画素のRGB差は最大1だった。縦スクロールバーを含む長文でも541,940画素の最大差は1。先行候補との画素差は本文・警告記号・OKの輪郭を含む。[通常の診断PNG](../../local/juce-retirement-dec01/file-output-warning-candidate-en/diagnostic.png) · [長文の診断PNG](../../local/juce-retirement-dec01/file-output-warning-candidate-long2/diagnostic.png)

日英1×でも衝突、警告と失敗状態の解除を確認した。`PRODUCER_FILE_OUTPUT_WARNING_SURFACE_FAILURE=initial` でAppKitの状態表示を経由して描画が復旧し、押下と解除を再試験した。`resize` では同じ画面で2×→1×→2×と切り替え、前フレーム保持と復旧後の操作を照合した。復帰後はOS枠の境界を除くクライアント領域222,780画素が切替前と一致し、ウィンドウ全体のRGB差は最大8だった。表示倍率は元の2×に戻した。共用描画の回帰として、子文書を閉じる3ボタンの警告からCancel・Return・EscとDiscardを再試験した。物理ディスプレイ間の移動は統合試験へ引き継ぐ。[英語1×](../../local/juce-retirement-dec01/file-output-warning-candidate-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/file-output-warning-candidate-1x-ja/) · [初回失敗](../../local/juce-retirement-dec01/file-output-warning-candidate-initial/runtime.log) · [倍率変更と復旧](../../local/juce-retirement-dec01/file-output-warning-candidate-resize/) · [3ボタンの回帰](../../local/juce-retirement-dec01/file-output-warning-generated-warning-regression/)
