# 共通通知の情報アイコンと中央揃え

2026-12-01（日本時間）。段階2。`NativeMessageBoxBody` を共通通知の生成経路に接続した。情報アイコンの円と文字、フレーム、タイトル、本文、ボタンを `ClassicWarningPaint` から専用NSViewに描く。アイコンなしのタイトルと本文はSkParagraphで行ごとに中央揃えする。情報、アイコンなし、既存の警告が同じウィンドウ配置と入力・AXを使う。比較構成に移行前の描画を保持した。[共通通知](../../apps/desktop/src/appearance/ProducerLook.cpp) · [専用描画](../../apps/desktop/src/appearance/ClassicWarningPaint.cpp) · [段落の組版](../../apps/desktop/src/sequence/SequenceRaster.cpp)

## 候補

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `5932b26333891484c37b9d0792fd2e009e583c17b153aca04c768cd836a32b9a` |
| アドホック署名済みZIP | `581b81bbb191c6161c32e8dc816d2112a102739a18cb3a7e7fd5a72ef7f1e1db` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

先行候補はDLSとSignpostの専用警告を移行した `51c2b2a7…`。新候補はZIPから空の場所に展開し、arm64と `codesign --verify --deep --strict` を確認した。標準ReleaseはCTest全160件、比較構成は全159件が通過した。専用描画と段落組版のコンパイル依存はJUCEヘッダーを含まない。[候補と依存](../../local/juce-retirement-dec01/message-box-candidate/) · [標準CTest](../../local/juce-retirement-dec01/message-box-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/message-box-compat-ctest.log)

## 実機の操作と画面

`Start Length Proof.pro` からHelpメニューのAboutを選んだ。情報アイコンと3行の本文、OKを照合した。`Project2 Study.pro` の作業コピーでは `Warning.sgp` に `Embedded Tool Order` を埋め込み、TreeからPropertiesを選んだ。中央揃えのタイトルと本文、OKを照合した。英語2×の両画面は先行候補とAX矩形、文字画素の上端が一致した。日英1×／2×で通常の入口と閉鎖後のProjectへの復帰を確認し、英語2×ではクリック、日本語2×と1×ではReturnで閉じた。両ケースでProjectと対象SGPは元の素材と全バイト一致した。[About先行](../../local/juce-retirement-dec01/application-warning-info-baseline-en/) · [About新候補](../../local/juce-retirement-dec01/message-box-info-candidate-en/) · [ToolGraph先行](../../local/juce-retirement-dec01/application-warning-plain-baseline-en/) · [ToolGraph新候補](../../local/juce-retirement-dec01/message-box-plain-candidate-en/)

日英混在の名前を持つToolGraphでも、両候補で本文が中央揃えの2行に収まり、最後の `Last gain stage` まで読めた。組版の変更で `順番` が2行目から1行目に移った。AX矩形とOKの位置は一致し、閉鎖後にProjectと対象SGPを保持した。[入力の生成](../../local/juce-retirement-dec01/message-box-long-fixture.cpp) · [先行](../../local/juce-retirement-dec01/message-box-plain-long-baseline-en/) · [新候補](../../local/juce-retirement-dec01/message-box-plain-long-candidate-en/)

`--snapshot-message-box` のPNGと画面を、境界を除いてAboutで399,520画素、ToolGraphで184,368画素照合した。RGB差は最大1だった。警告の診断には既存の `--snapshot-warning` も使用できる。回帰として既定生成の3ボタン警告でCancel・Return・EscとDiscard、親付きの単一ボタン警告でDLS Conditionsの閉鎖を確認した。[Aboutの画素比較](../../local/juce-retirement-dec01/message-box-info-candidate-en/diagnostic-comparison.json) · [ToolGraphの画素比較](../../local/juce-retirement-dec01/message-box-plain-candidate-en/diagnostic-comparison.json) · [3ボタン](../../local/juce-retirement-dec01/message-box-generated-warning-discard/) · [単一ボタン](../../local/juce-retirement-dec01/message-box-generated-warning-dls/)

`PRODUCER_WARNING_SURFACE_FAILURE=initial` を英語1280 ptのAboutで実行し、AppKitの状態表示から復旧した後でOKを押せた。ToolGraphでは `resize` で同じ画面の2×→1×→2×を実行し、前フレームを保持した。復帰後、境界を除いた184,368画素は切替前と一致し、OKで閉じた。元の画面倍率へ戻した。倍率の異なる物理ディスプレイ間の移動は統合試験へ引き継ぐ。[初回失敗](../../local/juce-retirement-dec01/message-box-info-candidate-initial/) · [倍率変更](../../local/juce-retirement-dec01/message-box-candidate-resize/) · [表示倍率](../../local/juce-retirement-dec01/message-box-scale.log)
