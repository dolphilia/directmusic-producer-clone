# Add BookmarkとRename Motifの名前入力

2026-12-01（日本時間）。段階2。New Projectで受け入れた名前入力を `NameEntryContent` として共用し、Add BookmarkとRename Motifを接続した。タイトル、ラベル、枠、ボタンを専用Reskiaビューで描き、名前とキー操作、ボタンのアクセシビリティはAppKitで扱う。登録する演奏状態の採取、空欄・重複名の検証、Motifの編集履歴と取消し後にTreeへ戻る処理は従来のコマンドを使う。[専用コンテンツ](../../apps/desktop/src/appearance/TextEntryContent_mac.mm) · [登録と改名](../../apps/desktop/src/Main.cpp)

## 候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `cdb8d9b36e47929bb0f7130d77c41b4bd0bdb30a6333acd4e6e24914336c0d13` |
| アドホック署名済みZIP | `d366ae7edc8e0404b1ad05fd806cc92e9c29a6863003e627dc482f42976d8fe1` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Secondary Slots.pro` | `3d204e53303a8bf434900518caf8a007bda505e3182bd5fa2aee0a9d3bd65010` |
| 入力 `Toolkit.stp` | `9cbc7c94ccb739f9081d8165f96fb717927203c1047ef715cb83f5a0c8e638e3` |

先行候補はCreate New File(s)のフォームを移した `4e1fca66…`。新候補をZIPから空の場所へ展開し、arm64と `codesign --verify --deep --strict` を確認した。専用コンテンツとボタンのコンパイル依存にJUCEヘッダーを含まない。標準ReleaseのCTest全160件、比較構成の全159件が通過した。[候補とコンパイル依存](../../local/juce-retirement-dec01/bookmark-name-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/name-entry-final-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/name-entry-final-compat-ctest.log)

## Add Bookmark

`Secondary Slots.pro` の作業コピーを開き、Bookmarksツールバーから追加画面を表示した。既定の `Host` を登録すると2件目の既定値が `Host 2` になった。空欄と既存の `Prepared Cues` を入力した場合は従来の警告が出て、両操作の後で保存してもProjectと参照ファイルは入力と全バイト一致した。英語2×で名前、Add、CancelのTab順、Shift＋TabとCancel押下を照合した。日本語2×では変換中の「あ」を表示し、1回目のEscで変換、2回目で画面を取り消した。試験前のABC入力ソースへ戻した。[既定値](../../local/juce-retirement-dec01/bookmark-name-final-default-en2/) · [空欄と重複名](../../local/juce-retirement-dec01/bookmark-name-final-validate-en2/) · [Tab・Cancel・診断](../../local/juce-retirement-dec01/bookmark-name-final-cancel-en2/) · [IME](../../local/juce-retirement-dec01/bookmark-name-ime-ja2-retry/)

英語と日本語の名前を登録した。保存したProjectは各言語で先行候補と全バイト一致し、参照ファイルは入力と一致した。新しいプロセスで既存 `Prepared Cues` の4枠と追加したBookmarkの3枠を切り替えた。350×154 ptの画面でボタンと欄の配置を照合した。AppKitのAXは欄とボタンの境界を各辺1 pt広く報告し、英語2×で未編集の文字の上端は先行より8画素上だった。[先行画面](../../local/juce-retirement-dec01/bookmark-name-baseline-en/) · [英語での保存とRecall](../../local/juce-retirement-dec01/bookmark-name-final-save-en2/) · [日本語での保存とRecall](../../local/juce-retirement-dec01/bookmark-name-final-save-ja2/)

日英1×で表示、Tab、Cancelを照合した。英語2×の診断PNGと画面のダイアログ領域189,712画素では、各RGB成分差の最大値は1だった。初回のサーフェス生成失敗はAppKitで状態を表示した。同じ画面の2×→1×→2×・生成失敗では直前のフレームを保持し、復旧後にダイアログ領域の全画素が一致した。取消し後の素材も全バイト一致した。[英語1×](../../local/juce-retirement-dec01/bookmark-name-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/bookmark-name-1x-ja/) · [診断の画素差](../../local/juce-retirement-dec01/bookmark-name-final-cancel-en2/diagnostic-comparison.json) · [初回失敗](../../local/juce-retirement-dec01/bookmark-name-initial-en2/) · [倍率変更と復旧](../../local/juce-retirement-dec01/bookmark-name-resize-en/)

## Rename Motif

同じProjectで `Toolkit.stp` を開き、TreeのMotifsで `Chime` を選んだ。先行候補では右クリック、新候補ではShift＋F10でTreeメニューを開き、Renameを選んだ。英語2×で既定の名前、名前欄とOKへのTab、Cancelの押下と取消しを確認した。350×154 ptの画面で、AppKitのAXは欄とボタンの各辺を1 pt広く報告した。未編集の欄の文字の上端は先行より7画素上に移った。診断PNGと画面のダイアログ領域189,712画素では、各RGB成分差の最大値は1だった。取消し後のProjectと参照ファイルは入力と全バイト一致した。[先行画面](../../local/juce-retirement-dec01/motif-name-baseline-en-retry/) · [Tab・Cancel・診断](../../local/juce-retirement-dec01/motif-name-final-cancel-en2-verified/)

英語2×で `Chime Renamed`、日本語2×で `モチーフ名確認` を前後に空白を付けて入力し、Returnで確定した。Undoで元の名前に戻し、Redoの後にProjectを保存した。別プロセスのTreeで改名後の値を復元した。日英とも `Toolkit.stp` は先行候補と全バイト一致し、入力から変わった項目は対象Motifの `UNAM` だった。Projectは参照するStyleのファイルサイズと更新時刻を揃えると先行候補と一致し、既存Bookmarkも一致した。[英語での保存と復元](../../local/juce-retirement-dec01/motif-name-final-save-en2/) · [日本語での保存と復元](../../local/juce-retirement-dec01/motif-name-final-save-ja2/) · [独立したRIFF照合](../../local/juce-retirement-dec01/bookmark-name-final-candidate/save-verification.json)

日英1×でTabとCancelを照合した。初回のサーフェス生成に失敗したときはAppKitで状態を表示した。同じ画面の2×→1×→2×・生成失敗では直前のフレームを保持し、復旧後にダイアログ領域の全画素が一致した。初回・倍率変更の試験で元のファイルのハッシュを保持した。[英語1×](../../local/juce-retirement-dec01/motif-name-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/motif-name-1x-ja/) · [初回失敗](../../local/juce-retirement-dec01/motif-name-initial-en2/) · [倍率変更と復旧](../../local/juce-retirement-dec01/motif-name-resize-en/)

共用するNew Projectも英語2×でTabとShift＋Tab、Cancel、診断PNGを再試験した。各名前画面の描画は専用NSViewを通り、AppKit入力と既存のJUCEウィンドウ・モーダル結果の仲介を使う。ウィンドウ間の倍率移動は残る統合試験に引き継ぐ。[New Projectの回帰](../../local/juce-retirement-dec01/name-entry-project-regression-en2/)
