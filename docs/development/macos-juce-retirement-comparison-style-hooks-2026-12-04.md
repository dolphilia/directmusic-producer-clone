# 旧メニューと入力欄の共用描画フック

AppKitへ移行済みのメニューとテキスト入力について、`ProducerMenuLook` と旧テキスト欄の枠を描く `ProducerLook` のフックを比較構成でコンパイルする。標準でリンクした製品オブジェクト70件を確認し、`juce::PopupMenu` のコンストラクターと表示関数の直接参照は0件だった。`LookAndFeel` の継承に伴うメニュー型への参照は `ProducerLook.cpp` と `ProducerProperties.cpp` に残る。[実装](../../apps/desktop/src/appearance/ProducerLook.cpp) · [シンボル照合](../../local/juce-retirement-dec01/appkit-comparison-style-hooks-signed.vQcAdf/linkage/old-style-hooks.json)

署名済みarm64展開候補 `e140f4570ef17e7bc4e2dc4458b14c6a1f31778a4c5d14f3a3564136a9976fc5`。ZIPは `1aa0cefe5a90c5409ddab7c0dd614019ee9017c49d97fc8966381656ebb8b581`。標準160件と比較159件のCTestが通過した。描画専用オブジェクト59件のJUCEヘッダー参照は0件。製品の再リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残った。[ビルドと署名](../../local/juce-retirement-dec01/appkit-comparison-style-hooks-signed.vQcAdf/) · [再リンク](../../local/juce-retirement-dec01/appkit-comparison-style-hooks-signed.vQcAdf/linkage/linkage/summary.json) · [外付け保管台帳](../../local/external-storage/juce-retirement-comparison-style-hooks-2026-12-04.tsv)

- 主窓内のメニューからmacOSメニューへの切替を英語2×と日本語1×で再試験し、項目の一括閉鎖と終了を照合した。[日英のメニュー操作](../../local/juce-retirement-dec01/appkit-comparison-style-hooks-proof.Bo9Syz/)
- 狭いWave Trackで隠れたPerformanceをキー、Variationsをマウスで選択した。再度開いた一覧で選択印が移り、枠を広げると両タブが並んで一覧ボタンが消えた。Projectの入力ハッシュは変わらなかった。[タブ一覧のキーとマウス](../../local/juce-retirement-dec01/appkit-comparison-style-hooks-proof.Bo9Syz/menu-key-mouse-en2/)
- 内蔵Scriptの変数メニューをキーで開き、数値フォームの取消し後に `Count: 7` を確認した。ルーチンメニューから実行すると `Count: 12` になり、48 kHzのCore AudioでDLS 42,496フレームを確認した。ルーティング・外部callbackの欠落と期限超過は0件だった。Project一式は変化しなかった。[Scriptのメニューと再生](../../local/juce-retirement-dec01/appkit-comparison-style-hooks-proof.Bo9Syz/script-verified-en2/)
