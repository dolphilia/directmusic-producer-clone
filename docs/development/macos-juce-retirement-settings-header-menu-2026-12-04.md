# Settingsのショートカット表とDLSスライダー

Settingsのショートカット表の列見出しを `LookAndFeel` の描画フックから専用AppKit面へ移した。右クリックの「Auto-size this column」と「Auto-size all columns」はAppKitのメニューを使い、既存の表の操作を呼び出す。DLSのスライダーから専用の旧 `DlsSliderLook` を外し、標準のReskia面と既存のドラッグ範囲を使う。[Settingsの実装](../../apps/desktop/src/appearance/ApplicationSettings.cpp) · [DLSの実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名済みarm64展開候補 `8bddddb5c36f48d90aeebc3d056da5d16b078408dc0b0ad4d1d838d99504262f`。ZIPは `a30fb2fb0e3925705115e29dafea58df51bd61c78b24547718433fe9e340770f`。標準160件と比較159件のCTestが通過した。標準の署名候補に旧見出しとDLSの専用LookAndFeelのシンボルはなかった。メニュー関連のJUCE直接参照を含む製品ソース単位は5から4。再リンクでは `juce_graphics` 18入力、`juce_gui_basics` 5入力が残った。[署名候補とテスト](../../local/juce-retirement-dec01/appkit-settings-header-menu-signed.2ojfjx/) · [再リンクと参照元](../../local/juce-retirement-dec01/appkit-settings-header-menu-signed.2ojfjx/linkage/linkage/) · [外付け保管台帳](../../local/external-storage/juce-retirement-settings-header-menu-2026-12-04.tsv)

英語2×で両項目のメニューを開き、Escとマウスでの実行、横スクロール、分類を切り替えた後の復帰を確認した。この表のモデルは自動幅を返さないため、実行後の行範囲は先行と同じだった。各メニュー項目の高さ22 ptは先行と一致し、候補は幅が2 pt増え、表示位置が3 pt下がった。英語の設定診断PNGは1,228×620 px。日本語1×ではメニューの初回サーフェス作成失敗を注入し、再度開いて両操作を確認した。項目の文言は日英とも既存の英語名が表示された。[Settingsの操作とAX](../../local/juce-retirement-dec01/appkit-settings-header-menu-proof.Sycblx/) · [メニューの座標](../../local/juce-retirement-dec01/appkit-settings-header-menu-proof.Sycblx/menu-geometry.json)

`BandProject.pro` のDLS Regionで同じ位置をドラッグし、候補と先行とも減衰0.00→66.69 dB、149×18 ptのスライダーを確認した。減衰を12.30 dBに設定し、Fine Tune、Root Note、Wave Link、Undo／Redoを操作した後のDLPは先行と全バイト一致した。SHA-256は `09b646b7af783a890c13dfc753ad167c82b8a08de944689310f0e60c2bc6119d`。[ドラッグと保存](../../local/juce-retirement-dec01/appkit-settings-header-menu-proof.Sycblx/dls-slider.NM15HL/)
