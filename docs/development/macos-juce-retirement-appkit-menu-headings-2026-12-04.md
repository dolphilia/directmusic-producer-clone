# 主窓内メニューのAppKit見出し

主窓内の見出しに対するクリックとアクセシビリティ操作をAppKitビューに移した。見出しのサイズをReskiaで計測し、描画とAppKitの当たり判定で同じ矩形を使う。見出しから開くメニュー、キーボードとフォーカス復帰は既存の処理へ接続する。[見出しのAppKit入力](../../apps/desktop/src/appearance/AppKitMenuHeadings_mac.mm) · [主窓の見出しとメニュー](../../apps/desktop/src/Main.cpp)

署名済み展開候補のarm64実行ファイルは `f0ac6e330ca1f60158bec04e1ffbd486470b712a71a9e8a2f4c62d08d56d2a54`、ZIPは `c0796de6a20f6d084b7eb6eb5cdb6ee4d3de28e14af6b5b3cc5662f7b4306d60`。標準Releaseの160件と比較構成159件のCTestが通過した。[候補とCTest](../../local/juce-retirement-dec01/appkit-menu-headings-signed.aPnLRZ/)

英語2×の `Windows Focus Baseline.pro` で、6つの見出しの名前・AXロール・矩形が先行と一致した。AXの採取順序では見出しが本文の操作部の後になった。画面上端40 pxの102,400画素のうち104画素が変わり、最大チャンネル差は3。Viewへ `AXPress` を送って一覧を開き、Esc後にクリック、ホバー、Cmd+E、左右キーと子文書メニューを再試験した。日本語1×と独立子文書の構成でも見出しの初回作成失敗から復旧し、同様に開閉した。[先行のAX](../../local/juce-retirement-dec01/appkit-menu-headings-proof.VAo1Ct/row-before-en2/idle-menu.ax) · [候補のAX](../../local/juce-retirement-dec01/appkit-menu-headings-proof.VAo1Ct/row-en2/idle-menu.ax) · [画素の照合](../../local/juce-retirement-dec01/appkit-menu-headings-proof.VAo1Ct/menu-row-pixels.txt) · [AXPress](../../local/juce-retirement-dec01/appkit-menu-headings-proof.VAo1Ct/row-ax-en2-verified/) · [日本語と復旧](../../local/juce-retirement-dec01/appkit-menu-headings-proof.VAo1Ct/row-ja1-fault/)

英語でFileのImportとSave、Edit、Window、Add-Ins、Helpの代表操作を再試験した。見出し専用オブジェクトと描画専用57オブジェクトにJUCEヘッダーは0件。標準の `Main.cpp` から旧 `MainMenuBar::Heading` 型を外した。製品の静的リンクに `juce_graphics` 18・`juce_gui_basics` 5オブジェクトがある。[File](../../local/juce-retirement-dec01/appkit-menu-headings-proof.VAo1Ct/file-en2/) · [共用メニュー](../../local/juce-retirement-dec01/appkit-menu-headings-proof.VAo1Ct/common-en2/) · [リンク監査](../../local/juce-retirement-dec01/appkit-menu-headings-signed.aPnLRZ/linkage/)

候補265件と検証資料346件をCT2000X8へ保管し、全件のファイルハッシュと展開バンドルの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-menu-headings-2026-12-04.tsv)
