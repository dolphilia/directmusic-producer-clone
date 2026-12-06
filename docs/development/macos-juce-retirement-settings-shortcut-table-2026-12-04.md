# Settingsのショートカット表からJUCEの表を撤去

SettingsのKeyboard Shortcutsで、行の選択とスクロールを製品の一覧へ移した。列の配置、見出し、セルの文字、選択背景をReskiaへ渡し、右クリックの既存項目はAppKitで表示する。AXはCommandとShortcutの見出しと、`New Files...`・`⌘N` のようにコマンドと割当を個別のセルとして公開する。[Settingsの実装](../../apps/desktop/src/appearance/ApplicationSettings.cpp) · [共用一覧と表のAX](../../apps/desktop/src/appearance/NativeSelectionList.h)

最初のarm64署名済み実行ファイルは `3b7ba1688d80d05a7342d754f273afa3affb4c80b4e0209fd314495a4e2b27a4`。ZIPは `adde20a64271c653238f21bee522cdaca2ce106a8c8d93f8344d64c557cc497a`。標準160件と比較159件のCTestが通過した。標準の `TableListBox` 直接生成は7翻訳単位から6に減った。リンク入力は `juce_graphics` 18件、`juce_gui_basics` 5件。[署名候補と監査](../../local/juce-retirement-dec01/appkit-settings-shortcut-table-signed.J7Z5Wy/)

英語2×でクリック、上下キー、Home／End、縦ホイール、列メニューのEscと2項目の実行、分類切替からの復帰を先行 `9198fe92…` と照合した。日本語1×では列メニューの初回描画障害から復旧して同じ操作を行った。277,492画素の表領域は、静止、選択、縦移動など12状態で132画素に差があり、横バー右端の操作後は11,330画素に差があった。この差は共用表での列幅とスクロール範囲の再照合に引き継ぐ。英語の設定診断PNGも採取した。[試験と画素](../../local/juce-retirement-dec01/appkit-settings-shortcut-table-proof.cj93uo/) · [表と行の画素比較](../../local/juce-retirement-dec01/appkit-settings-shortcut-table-proof.cj93uo/col-and-row-comparison.txt)

署名候補265ファイルと試験資料215ファイルをCT2000X8に保管し、ハッシュと展開後の署名を検証した。[保管台帳](../../local/external-storage/juce-retirement-settings-shortcut-table-2026-12-04.tsv)
