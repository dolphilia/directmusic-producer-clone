# 独立子文書の描画同期を復元

2026-12-05。段階6b。独立子文書の編集本体を新しいAppKitの外枠へ載せた際、以前の親にあった、子ビューの非同期描画を無効にする処理が編集本体へ届かなくなっていた。新しい親でも同じ設定を適用し、表示更新の区間を再計測した。[以前の親ビュー](../../apps/desktop/src/appearance/AppKitWorkspaceView_mac.mm) · [独立子文書の親ビュー](../../apps/desktop/src/appearance/AppKitDocumentHost_mac.mm)

署名ZIPは `7c28483895fd4f74df3527275030be526e41acaeb270bd68771a8eeaa32750b2`。新規展開したarm64実行ファイルは `f4342eddc1b3e90e530904b2d77f4f59021ff76b0c81aefc2a61d467d4a7dfa7`。標準ReleaseのCTest全160件、比較構成全159件が通過した。再リンクの実行コードは展開候補と一致し、描画専用109オブジェクトのJUCEヘッダー参照は0件だった。標準には `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-workspace-synchronous-display-signed.DRYB25/)

英語2×の独立方式で2文書の移動・リサイズ、最小化・復元、閉鎖、48 kHz再生中のズームと停止を再試験した。ピッチは矢印で57→58→57、Muteは0→1→0になり、クリック領域とAX矩形は前回と一致した。[操作と音声](../../local/juce-retirement-dec01/appkit-workspace-synchronous-display-proof.U4rrdV/candidate-separate-en2/) · [スクロールバー](../../local/juce-retirement-dec01/appkit-workspace-synchronous-display-proof.U4rrdV/candidate-rails-en2/)

EV2785の2×、`Vertical Integration.pro` の独立方式で、ビルド停止中に先行 `1ede4c56…` と候補を各方向2回、計8回比較した。各試行でスクロール24回とズーム14回が画面に反映し、48 kHz再生は24,576 tickで自然終了した。経路欠落、外部コールバック欠落と期限超過はいずれも0件だった。[操作・画面反映と音声](../../local/juce-retirement-dec01/appkit-workspace-synchronous-display-proof.U4rrdV/timing/comparison.json)

| 入力から画面反映までのp95 | 先行の2試行（ms） | 移行候補の2試行（ms） |
| --- | --- | --- |
| 横スクロール | 45.825〜46.332 | 51.675〜54.917 |
| 横ズーム | 58.276〜62.653 | 64.547〜65.982 |
| 縦スクロール | 47.369〜47.935 | 46.638〜46.642 |
| 縦ズーム | 54.059〜54.762 | 54.748〜57.550 |

縦ズームの提示から画面反映までのp95は、今回の比較で29.254〜35.991 msから28.483〜32.819 msになった。別の8試行で独立子文書を初めて移行した `a819de09…` の縦ズームは画面反映まで62.713〜66.410 msだった。横方向の差と縦ズームの差は統合候補でも比較する。[描画と提示の区間](../../local/juce-retirement-dec01/appkit-workspace-synchronous-display-proof.U4rrdV/timing/display-stages.json) · [先行の計時](macos-juce-retirement-workspace-document-peer-2026-12-05.md#独立方式の横縦timeline) · [外部保管台帳](../../local/external-storage/juce-retirement-workspace-synchronous-display-2026-12-05.tsv)
