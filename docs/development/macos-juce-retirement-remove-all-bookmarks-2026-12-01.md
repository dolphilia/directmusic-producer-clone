# Remove All Bookmarksの確認

2026-12-01（日本時間）。段階2。Remove All Bookmarksの既存ウィンドウに共用警告の専用Reskiaビューを接続した。本文、記号、枠とボタンを `ClassicWarningPaint` が描き、既存ウィンドウが入力と編集結果を仲介する。画面を開いた直後のReturnとEscはCancelを実行する。[確認と編集処理](../../apps/desktop/src/Main.cpp) · [警告ビュー](../../apps/desktop/src/appearance/ProducerLook.cpp)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `a81387af0523fe974aa9ba3b94f55180928bd07f25d61a8340f42916819610b3` |
| アドホック署名済みZIP | `3229492976a920f6f0c20ec53fd8fa0dda9f5ab434a63549c6cc9dd4ab6d0db5` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Secondary Slots.pro` | `3d204e53303a8bf434900518caf8a007bda505e3182bd5fa2aee0a9d3bd65010` |

先行候補はExport Audioを移した `afc89296…`。新候補のarm64と `codesign --verify --deep --strict`、警告描画のコンパイル依存にJUCEヘッダーを含まないことを確認した。標準ReleaseのCTest全160件と比較構成の全159件が通過した。[候補と依存](../../local/juce-retirement-dec01/remove-all-bookmarks-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/remove-all-bookmarks-final-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/remove-all-bookmarks-final-compat-ctest.log)

`Secondary Slots.pro` のBookmarksツールバーでRemove All Bookmarksを押した。英語2×のReturnと日本語2×のEscは取り消し、続けて保存しても入力一式と全バイト一致した。英語2×の窓は先行と同じ354×134 ptで、Cancel 61×28 pt、Remove All 83×28 ptのAX座標と本文のAX矩形が一致した。共用警告の外観を採用し、旧画面の大きい赤い記号を小さい黄色の三角に変更した。英語2×では表題の字形上端が40画素、本文が45画素下に移り、本文は1行に収まった。画面と診断PNGの比較領域164,944画素では各RGB成分差が最大1だった。[先行の画面](../../local/juce-retirement-dec01/remove-all-bookmarks-baseline-en/) · [Returnと診断](../../local/juce-retirement-dec01/remove-all-bookmarks-final-return-en2/) · [日本語でのEsc](../../local/juce-retirement-dec01/remove-all-bookmarks-final-esc-ja2/)

日英2×でRemove Allの押下を採取し、確定すると一括削除ボタンが無効になった。保存して別プロセスで開いてもBookmarkは空だった。保存したProjectは先行候補と全バイト一致し、独立したRIFF照合で既存の `Prepared Cues` を含む `LISTpbmk` の削除だけを確認した。参照ファイルは入力と全バイト一致した。[英語の削除と復元](../../local/juce-retirement-dec01/remove-all-bookmarks-final-save-en2/) · [日本語の削除と復元](../../local/juce-retirement-dec01/remove-all-bookmarks-final-save-ja2/) · [独立したRIFF照合](../../local/juce-retirement-dec01/remove-all-bookmarks-final-candidate/save-verification.json)

日英1×でEscを確認した。初回のサーフェス生成失敗ではAppKitで状態を表示した。同じ画面の2×→1×→2×で生成に失敗した場合は直前のフレームを保持し、復旧後に比較領域164,944画素が全て一致した。各取消し後のProject一式は入力と一致した。共用警告の回帰ではExport Audioの範囲外と小数入力を再試験した。Delete Projectでは従来の3ボタンとEsc後の入力一致を照合した。[英語1×](../../local/juce-retirement-dec01/remove-all-bookmarks-final-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/remove-all-bookmarks-final-1x-ja/) · [初回失敗](../../local/juce-retirement-dec01/remove-all-bookmarks-final-initial-en2/) · [倍率変更と復旧](../../local/juce-retirement-dec01/remove-all-bookmarks-final-resize-en/) · [共用警告の回帰](../../local/juce-retirement-dec01/remove-all-bookmarks-final-warning-regression-en2/) · [Delete Projectの比較](../../local/juce-retirement-dec01/delete-project-final-baseline-en/)
