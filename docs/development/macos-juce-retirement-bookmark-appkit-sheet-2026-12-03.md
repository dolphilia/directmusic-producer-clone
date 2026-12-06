# Bookmarkの名前入力をAppKitシートへ移行

標準macOS版のAdd Bookmarkは親窓のAppKitシートとして開く。フォーム専用のJUCE peerと `enterModalState` を外し、AppKitが親窓の操作を抑止し、シートを閉じて結果を返す。共用のReskia面とAppKit入力を使い、確定済みの文字列を既存のBookmark保存コマンドへ渡す。シート完了後に親窓がキーウィンドウならAdd Bookmarkへフォーカスを戻す。[入力の実装](../../apps/desktop/src/appearance/TextEntryContent_mac.mm) · [Bookmarkの入口](../../apps/desktop/src/Main.cpp) · [AppleのシートAPI](https://developer.apple.com/documentation/appkit/nswindow/beginsheet(_:completionhandler:))

署名済みarm64展開実行ファイルのSHA-256は `4ed73138d6383ffb2f7f763db6656f0de3e8ac39e222a098dbc7725176466ac6`。ZIPは `d2b152580933157f5dfc156a81384591664e3ef0f481e3a85aa7ad668579b376`。標準160件と比較159件のCTest、保管先の署名、パッケージ253件と実行資料389件を照合した。[保管台帳](../../local/external-storage/juce-retirement-bookmark-appkit-sheet-2026-12-03.tsv)

- `Secondary Slots.pro` のAdd Bookmarkを英語2×で開いた。全体350×154 pt、Xは先行と同じ510 pt。Yは356から342 ptへ移動し、AppKitのシートの角丸が付く。名前欄、Add、CancelへのTabと逆方向、押下と取消し、Add Bookmarkへのフォーカス復帰、専用PNGを照合した。取消し前後のProject一式は一致した。[英語の取消しと診断](../../local/juce-retirement-dec01/appkit-bookmark-name-sheet-proof.DGW33r/return-en2-cancel/)
- 日本語1×で初回サーフェス失敗から復旧して、IMEで「あ」を変換中にEscで取り消し、次のEscでシートを閉じた。フォーカスはAdd Bookmarkへ戻り、素材と入力ソースを元に戻した。[日本語の入力と取消し](../../local/juce-retirement-dec01/appkit-bookmark-name-sheet-proof.DGW33r/return-ja1-ime/)
- 日英で名前の前後の空白を除いて確定し、以前の4枠と新しい3枠を切り替えた。保存・別起動で同じ呼び出しを再現した。英語のProjectは先行と全バイト一致し、SHA-256 `b47108250dce6e54fa1c9e69163fa86d6c4aaf5ed4c36704b2447c30dee6f3c3`。日本語のProjectは `dd9d1cb89ef09e31b1676b334f6b04bcc169abf587a6631d567ecffbdcacdfce`。他の素材は全件が入力と一致した。[英語の保存](../../local/juce-retirement-dec01/appkit-bookmark-name-sheet-proof.DGW33r/return-en2-save/) · [日本語の保存](../../local/juce-retirement-dec01/appkit-bookmark-name-sheet-proof.DGW33r/return-ja1-save/)
