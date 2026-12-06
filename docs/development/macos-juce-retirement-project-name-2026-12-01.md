# New Projectの名前入力画面

2026-12-01（日本時間）。段階2。Command＋Shift＋Nとファイル種類からProjectを選ぶ入口の `New Project` を専用コンテンツへ移した。タイトル、本文、名前のラベル、Create／CancelをReskiaで描き、名前は `ClassicTextInput` のAppKitフィールド、ボタンはAppKitの操作・AXに接続した。モーダルの結果は従来と同じProject作成、前後の保存確認、空欄の共通警告へ渡す。比較構成は移行前の `AppOwnedAlertWindow` を使う。[呼び出しと確定](../../apps/desktop/src/Main.cpp) · [共用化後の専用コンテンツ](../../apps/desktop/src/appearance/TextEntryContent_mac.mm)

## 候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `aef4f45d640186a8300c8d3f45538de649e72555233454ca3fdd9a06658fdc20` |
| アドホック署名済みZIP | `8168c91d29dffbf31519346dd7be197e1bd69fdacc16d805a7f1aed04438f931` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Start Length Proof.pro` | `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204` |

先行候補は時計時刻の警告を移行した `1ab709a1…`。新候補はZIPから空の場所へ展開し、arm64と `codesign --verify --deep --strict` を確認した。専用コンテンツとボタンのコンパイル依存にJUCEヘッダーはなかった。標準ReleaseのCTest全160件、比較構成の全159件が通過した。[展開候補とコンパイル依存](../../local/juce-retirement-dec01/project-name-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/project-name-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/project-name-compat-ctest.log)

## 入力、確定と取消し

`Start Length Proof.pro` の作業コピーからCommand＋Shift＋Nで開いた。英語1280 pt・日本語900 ptの1×／2×で、既定値 `Project1`、350×184 ptのフォームとCancelを照合した。Tabは名前、Create、Cancelの順で、Shift＋Tabは逆順に戻った。先行と部品の視覚上の矩形が一致した。AppKitのAXは欄とボタンの各辺を1 pt広く報告する。未編集の名前の字形上端は英語2×で先行候補より8画素上だった。[先行](../../local/juce-retirement-dec01/new-project-entry-baseline-en/) · [英語2×とフォーカス](../../local/juce-retirement-dec01/project-name-final-cancel-en/) · [英語1×](../../local/juce-retirement-dec01/project-name-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/project-name-1x-ja/)

Returnで `Project1` を作成し、名前を空欄にすると共通警告が出て元のProjectを保持した。日本語IMEで変換中の「あ」と候補窓を採取した。1回目のEscで変換を取り消し、2回目で画面が閉じた。試験後に元の入力ソースへ戻した。日英の保存試験では前後に空白を含む名前を入力し、空白を除いた `Project Name Proof.pro` と `名前入力の確認.pro` が生成された。独立したRIFF読取りで両ファイルのJAZPとサイズを照合し、別プロセスのTreeでファイル名由来のProject名を確認した。元のProjectと対象Segmentは全バイト一致した。[既定名](../../local/juce-retirement-dec01/project-name-default-en/) · [空欄](../../local/juce-retirement-dec01/project-name-final-empty-en/) · [IME](../../local/juce-retirement-dec01/project-name-final-ime-ja/) · [英語保存](../../local/juce-retirement-dec01/project-name-final-save-en/) · [日本語保存](../../local/juce-retirement-dec01/project-name-final-save-ja/) · [独立照合](../../local/juce-retirement-dec01/project-name-final-candidate/save-verification.json)

## 診断と復旧

`--snapshot-project-name` の700×368 pxのPNGで、境界を除く229,792画素の画面との差はRGB最大1だった。`PRODUCER_PROJECT_NAME_SURFACE_FAILURE=initial` でAppKitの状態表示を経て復旧し、TabとCancelを再試験した。`resize` では同じ画面の2×→1×→2×で前フレームを保持し、復旧した229,792画素が切替前と一致した。元の倍率に戻した。倍率の異なる物理ディスプレイ間の移動は統合試験へ引き継ぐ。共用部品の回帰としてEdit GUIDを開き、未生成時のOK無効、選択、Tab、生成と取消し、診断PNGを確認した。[診断比較](../../local/juce-retirement-dec01/project-name-final-cancel-en/diagnostic-comparison.json) · [初回失敗](../../local/juce-retirement-dec01/project-name-initial-en/) · [倍率変更と復旧](../../local/juce-retirement-dec01/project-name-resize-en/) · [Edit GUIDの回帰](../../local/juce-retirement-dec01/project-name-guid-regression/diagnostic/)
