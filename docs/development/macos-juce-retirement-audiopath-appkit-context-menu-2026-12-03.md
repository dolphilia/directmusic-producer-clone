# AudioPathセルメニューのAppKit所有

AudioPath DesignerのEffect、Mixin、BufferのメニューをAppKitの非活性パネルに移した。共用メニューで17 ptの項目と9 ptの区切りを描き、選択可能な行をキー操作とAXに結び付ける。既存のアクションと有効条件を使う。[セルの入口](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [共用メニュー](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

署名済みarm64展開実行ファイルのSHA-256は `3f66176ffe575a618916840f778f5d6ba8049e0019b7ed317fe49f00c5696660`。ZIPは `beb1164f812d10e9e5ba2dd1128f719706755e17db531b176663d5470e8e1254`。標準160件と比較159件のCTest、保管先の署名、パッケージ253件と実行資料51件を照合した。[保管台帳](../../local/external-storage/juce-retirement-audiopath-appkit-context-menu-2026-12-03.tsv)

`Path Designer Proof.pro` のEffectセルで通常行17 ptと区切り9 ptをAX座標から照合した。英語2×で下キーが区切りと無効のMove Laterを飛ばすことを確認し、Escで閉じた後にクリックでInsert Sendを開いた。日本語1×ではメニューの初回失敗から復旧し、下キー・ReturnでInsert Sendを開いた。英語の専用PNGと日英のフォームからのEscを採取し、Project一式のSHA-256は前後で一致した。この候補の実機操作はEffectセルで行った。[英語](../../local/juce-retirement-dec01/appkit-audiopath-context-owner-proof.E4hNQB/audiopath-en2-verified/) · [日本語](../../local/juce-retirement-dec01/appkit-audiopath-context-owner-proof.E4hNQB/audiopath-ja1/)
