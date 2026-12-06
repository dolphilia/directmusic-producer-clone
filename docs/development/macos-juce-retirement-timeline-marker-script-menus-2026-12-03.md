# 横TimelineのMarkerとScriptの親子メニュー

2026-12-03（日本時間）。MarkerのMark Allなどの親子メニューと、Script TrackのPasteのMerge／Overwriteを、独立した前面ウィンドウのReskia面から提示する。見出しとショートカット、無効状態、区切り、ハイライト、子メニューの矢印を直接描画する。既存のメニューホストがアクセシビリティ、選択、サブメニューの開閉、文書のコマンドを扱う。項目幅の算出とキー処理は既存ホストに残る。[メニューホストと操作](../../apps/desktop/src/editors/Timeline.cpp) · [直接描画](../../apps/desktop/src/appearance/ProducerLook.cpp)

## 候補と比較

先行候補は `6899e84701693e00feb1fe6acac86b5055057f9eb05e27e907db1e6992c75638`。先行の通常構成では、AXで表示中の親子メニューを操作できるのに実画面では横Timelineが一部を覆った。独立ウィンドウで従来描画を行う試作を、表示領域と保存結果の比較基準にした。標準の展開候補はarm64 `ec816b8fe0a8097e3540815b33eecb7f1a70182b2d92e42bd8282c2796ebcc1e`、ZIPは `fb73c0f94bc1a8855403393537904f436cdb88d8d9783d2fcbc80db7e02bed48`。標準160件と互換159件のCTestが通過した。別ディレクトリに展開して実行ファイル・Reskiaのハッシュと署名を照合した。[先行の重なり](../../local/juce-retirement-dec01/timeline-popup-retirement-proof.ZdqsHS/prior-marker-en2/submenu.png) · [直接描画後の親子メニュー](../../local/juce-retirement-dec01/timeline-popup-retirement-proof.ZdqsHS/final-apply-marker/submenu.complete.png) · [候補のハッシュ](../../local/juce-retirement-dec01/timeline-popup-signed.npowJs/sha256) · [標準CTest](../../local/juce-retirement-dec01/timeline-popup-signed.npowJs/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/timeline-popup-signed.npowJs/compat-ctest.log)

`Event Track Study.pro` の `Segment1.sgp` で、MarkerのMark AllからMeasures／Beats／Gridsを開いた。`Timed Event Proof.pro` の `Trigger Score.sgp` ではScriptイベントをCopyし、PasteのMerge／Overwriteを開いた。両方で最初のEscが子メニューを閉じ、次のEscが親を閉じた。取消し後の保存値を維持した。BeatsとMergeを確定し、Undo／Redo後のSGPが先行試作の保存値と全バイト一致した。独立RIFF検査でMarkerは `MARK/play`、Scriptは `scrt/scrl` に追加された参照付きイベントに変更を確認した。[先行と候補の操作](../../local/juce-retirement-dec01/timeline-popup-retirement-proof.ZdqsHS/menus.py) · [独立RIFF比較](../../local/juce-retirement-dec01/timeline-popup-retirement-proof.ZdqsHS/edit-report.json)

英語・日本語の1×／2×でメニューの表示とEscを確認した。英語2×で比較した親・子のAX項目と矩形はすべて一致した。開いている子メニューの診断PNGは専用Reskiaサーフェスから出力し、実画面の同じ領域との差は最大RGB1階調だった。初回作成失敗後にメニューを開き、子と親のEscを再試験した。[AXと診断の比較](../../local/juce-retirement-dec01/timeline-popup-retirement-proof.ZdqsHS/menu-comparison.txt) · [日本語のMarker](../../local/juce-retirement-dec01/timeline-popup-retirement-proof.ZdqsHS/final-marker-ja1/) · [日本語のScript](../../local/juce-retirement-dec01/timeline-popup-retirement-proof.ZdqsHS/final-script-ja2/) · [初回失敗のログ](../../local/juce-retirement-dec01/timeline-popup-retirement-proof.ZdqsHS/final-popup-initial/runtime.log)

BeatsとMergeを保存した各Projectを別プロセスで開き、0〜6,144 tickの範囲WAVを書き出した。48 kHz・192,000フレームの2本がそれぞれ先行試作と全バイト一致した。[編集後の範囲WAV](../../local/juce-retirement-dec01/timeline-popup-retirement-proof.ZdqsHS/edited-audio-report.json)

署名済み候補257ファイルと検証資料730ファイルをCT2000X8へ保管し、転送元とハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-timeline-marker-script-menus-2026-12-03.tsv)
