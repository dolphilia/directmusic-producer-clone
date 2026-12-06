# 単一ボタンの共通通知をAppKitへ移行

標準macOS Releaseでは、About、埋め込みToolGraphのProperties、文書エラー、MIDIの入出力とStylePlayerの通知をAppKitの `ClassicMessageWindow` へ渡す。既存のReskia描画を使い、本文の組版幅、AppKitのモーダルとAX、OK・Return・Escの入力を接続した。独立通知はディスプレイの可用領域、親付き通知は親窓に合わせる。他の警告と代替経路は `ProducerLook` のJUCE警告を使う。[通知の実装](../../apps/desktop/src/appearance/ClassicMessageWindow_mac.mm) · [製品の入口](../../apps/desktop/src/Main.cpp:8135)

署名済み展開候補の実行ファイルSHA-256は `51263f946df86adea2a2ea487e359c1959024376d0bca5750b0af0c4dff84975`、ZIPは `9ba57713c4d83b0941379dc4ec29186a04ed52362c00fc7ca82f60d3370349fd`。標準ReleaseのCTest 160件と比較構成159件が成功した。展開候補と再リンクの実行コードは一致した。`ClassicMessageWindow_mac.mm.o` と描画用55オブジェクトはJUCEヘッダー0件で、通知の未解決JUCEシンボルも0件だった。標準の `AppKitWindow` の `TopLevelWindow` 直接参照を外し、標準でJUCE `DesktopWindow` を直接参照するソース単位は2から1になった。製品リンクには `juce_graphics` 18、`juce_gui_basics` 5オブジェクトがある。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-classic-message-signed.mF7uKi/)

`Meter Study.pro` からHelpのAbout、`Project2 Study.pro` のTreeから埋め込み `Embedded Tool Order` のPropertiesを開いた。Aboutは日英で `(725,400)` の470×232 pt、ToolGraphは `(510,358)` の350×150 pt。先行 `a2941e0d…` と位置・寸法が一致し、英語About 436,160画素、日本語About 109,040画素、英語ToolGraph 210,000画素が全て一致した。日英の操作と文書への復帰を確認し、Project一式を保持した。[AboutとToolGraph](../../local/juce-retirement-dec01/appkit-classic-message-proof.74Ov4SqH/) · [位置と画素](../../local/juce-retirement-dec01/appkit-classic-message-proof.74Ov4SqH/comparison.txt)

`Meter Study.pro` から作業用の `Malformed.sgp` を開き、RIFF警告をEscで閉じて文書に戻った。先行と同じ `(760,416)` の400×200 ptで、320,000画素のうち7,647画素に差があり、最大チャンネル差は9だった。日本語1×でAboutの初回サーフェス失敗、英語ToolGraphで同じEV2785を2×→1×→2×に変更した際の失敗から復旧した。診断PNGはAboutが940×464と470×232 px、ToolGraphが700×300 pxだった。[破損文書の警告](../../local/juce-retirement-dec01/appkit-classic-message-proof.74Ov4SqH/final-error-en2/) · [初回復旧](../../local/juce-retirement-dec01/appkit-classic-message-proof.74Ov4SqH/final-info-ja1/) · [倍率往復](../../local/juce-retirement-dec01/appkit-classic-message-proof.74Ov4SqH/final-plain-en2/)

候補264件と検証資料341件をCT2000X8に保管し、ハッシュと展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-classic-message-window-2026-12-04.tsv)
