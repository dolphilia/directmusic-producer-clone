# New ProjectのAppKitシート

標準macOS版のNew ProjectをBookmarkと同じAppKitシートで表示する。親窓のモーダル管理をAppKitに任せ、入力と確定・取消しを既存のProject作成・保存へ渡す。New Projectの専用JUCE peerを外した。[入口](../../apps/desktop/src/Main.cpp) · [共用シート](../../apps/desktop/src/appearance/TextEntryContent_mac.mm)

署名済みarm64展開実行ファイルのSHA-256は `351a0f39c1369b12eee8da44620085c330189f55ca53fe774fe26ccbdc6ac228`。ZIPは `a91d8c719397d3a9f42b04fdadebe470ab6c15ff3a185ad21082915645abfddd`。標準160件と比較159件のCTest、保管先の署名、パッケージ253件・実行資料268件を照合した。[保管台帳](../../local/external-storage/juce-retirement-new-project-appkit-sheet-2026-12-03.tsv)

- `Start Length Proof.pro` を日英で開いた。英語2×ではTabとShift+Tab、Cancelの押下、空欄の警告を照合した。日本語1×では初回失敗から復旧し、IME変換をEscで取り消して元のProjectへ戻った。両言語とも元のPROとSGPのハッシュは一致した。英語でBookmarkの取消しも再試験した。[英語](../../local/juce-retirement-dec01/appkit-new-project-sheet-proof.ywQSyf/verified-project-en2-cancel/) · [日本語](../../local/juce-retirement-dec01/appkit-new-project-sheet-proof.ywQSyf/verified-project-ja1-ime/)
- 入力の前後の空白を除いて `Project Name Proof.pro` と `名前入力の確認.pro` を作った。AppKitの保存パネルで保存し、別起動で名前を確認した。独立RIFF検査で生成GUIDとファイル名を照合し、両ファイルのGUID以外の内容が一致した。[保存の独立検査](../../local/juce-retirement-dec01/appkit-new-project-sheet-proof.ywQSyf/saved-project-verification.json)
