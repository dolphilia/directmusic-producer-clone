# DLS試聴先の追加・編集ダイアログ

段階2で、試聴先の追加・編集をBookmarkと同じアラート描画へ接続した。本文、項目ラベル、名前・再生レート欄の背景と枠、確定・取消しのボタンラベルがReskia切替の対象になった。DLSサポート欄の枠は既存の共通描画を使う。入力の検証、保存、試聴の条件評価に変更はない。[試聴先の実装](../../apps/desktop/src/appearance/DlsConditionsToolbar.cpp) · [条件の真偽と音声の既存記録](reconstruction-gui-dls-conditions-2026-11-12.md)

通常構成とReskia構成のarm64 Releaseをビルドし、各159 CTestが成功。署名した実機候補の実行ファイルSHA-256は `1054e12da26ff877d46bebdfcc299a34ee85dccb62675e32b874421e963f9156`。同じAppKit窓、英語・1280 pt・Retina 2倍で切り替えた。従来の条件照合用 `S3 Study.pro` と素材を方式ごとに `local/` へコピーした。ビルド、候補・ソース・素材のハッシュ、設定、画像と操作手順を外部ディスクの `scratch/reskia-dls-conditions.PC1g3I/` に保存した。[比較用素材](../../local/evidence/gui05c-conditions/input/)

1. 内蔵シンセを選んだ初期状態で削除が無効。試聴先の追加を開き、名前に `Fixture 44.1k`、再生レートに `44100` を入力し、DLSサポートをNoneのまま確定した。
2. 追加した試聴先の編集を開き、`48000` に変更して取り消した。開き直すと `44100` を保持した。
3. 別プロセスで同じProjectと設定を開き、選択中の試聴先、名前と `44100`、DLSサポートのNoneを復元した。

両方式でダイアログの位置と大きさ、アクセシビリティ上の部品の矩形・値・有効状態が一致した。設定ファイルは同じ試聴先と値を保存し、Projectと素材は入力と全バイト一致した。Reskia側の通常表示に本文、入力の背景・枠、ボタンラベルとコンボボックス枠のCPUラスタを確認した。証拠は `dls-{juce,reskia}/edit/` と `reopened/`。

同じReskia候補で内蔵シンセを選んだ状態のHostの鍵盤を試聴し、MacBook Proのスピーカー、48 kHzのCore AudioコールバックでDLS出力12,719フレームを確認した。レンダー期限超過と外部コールバック欠落は0件。証拠は `dls-reskia/audition/keyboard-internal.json`。試聴先を切り替えた条件評価とPCMは従来の実機記録を参照する。

DLSサポートの候補選択とラベル、入力本文とキャレット、無効レートの警告を台帳に残す。同じ候補の音声追試には、同じ素材のMIDI鍵60で条件の真偽を切り替える。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
