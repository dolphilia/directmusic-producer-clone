# Styleの一覧とMotifのスクロールバー

2026-11-30。Style DesignerのPatterns／Motifs一覧と、Motif Editorの時刻バーを固定Reskiaの共用ビューへ移した。AppKitが画面に提示し、従来の一覧・時刻の範囲と入力ホストがキー、ポインター、AX値を管理する。列幅変更で表の可視位置が変わらない場合も、列の変更通知の後につまみの長さを更新する。[一覧とMotifの接続](../../apps/desktop/src/editors/StyleEditor.cpp)

## 比較候補と素材

比較基準の展開arm64は `8d3d72522d3cd5425b1368245e446f10888d04932e8b068fb4f4553013fa4cb5`。列幅変更へ追従する今回の展開arm64は `e706d78440ade20f9d0abadcc50eb95546403eee26f6972bae6e83f4ecedfd36`、アドホック署名ZIPは `8c0a66de0a1902fb327812bab768fad5ad0a093c9a05b5fd232b50c522b80bda`。固定Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。標準Releaseの全160 CTestと従来構成の全159 CTestが成功した。空の場所に展開して署名とarm64を確認した。

`Heartland Study.stp` のSHA-256は `2d1c4368c5be835773bffe3cd9fdb11c01f381c40a8a4c5dbc76a1a68313c685`。通常の文書入口から開き、別作業コピーに英語・2×の同じ設定を適用した。`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を各1。GUI試験のプロセスにだけ機器列挙を省く診断ライブラリを指定した。

## 一覧とMotifの操作

窓を698×610 ptに縮め、Patternsを縦に0→9 ptと戻り、PatternsとMotifsの横をそれぞれ0→20→0 ptと移動した。Patternsの縦15,480画素、Patternsの横34,848画素、Motifsの横36,144画素が、各操作前後で先行候補と一致した。最初の候補では縮めた直後も水平つまみが以前の長さのまま残った。列の移動・リサイズ通知を処理する表本体で、JUCEの範囲更新後にReskia面へ反映するよう修正した。

Motifsから `accordion` を開き、Partを展開して拡大した。時刻バーのAX値が両候補で `0 → 768 → 1725.63 → 1488.44` tickとなり、初期・拡大、矢印・ページ・つまみ押下とドラッグで時刻バー31,104画素が一致した。Styleへ戻ってTempoを115.50に変えて保存し、別プロセスで読み出した。両候補で保存STPが全バイト一致し、SHA-256は `d4571740da5ad5bad6ff3cb1ecd30fd5bfb7b492f3dc5c3c8d458c93cebb8597`。

`PRODUCER_SCROLLBAR_SURFACE_FAILURE=initial` で各バーの初回失敗時のAppKit状態表示をログに記録し、復旧後に縦横の一覧移動と、Motifの時刻位置・Tempoの保存を再確認した。

証拠は外部ディスクの `scratch/juce-retirement.ve8TlH/`。候補・CTest・画素集計は `style-scrollbars-column-sync/`、操作は `style-scrollbar-accept-v2.zsh`、通常・初回失敗・別起動は `style-scrollbars-range-{ref,final,initial,reopen}/`。[Patterns見出しとTempoの先行環境](macos-juce-retirement-style-signpost-headings-2026-11-30.md)

## Motifの鍵盤脇

Motifを展開すると、鍵盤脇に残る `PatternRoll` の縦バーが旧描画を呼んでいた。同じ共用ビューを接続し、ピッチの可視範囲が切り替わるときに直接再描画するようにした。再度空の場所へ展開したarm64は `9725f33fc038703a546faab8502bb117f5abba095f506485fbeab1360edb0753`、アドホック署名ZIPは `e27462add2e8d079467dc35523fc523a4ba3480a696a9ff0f59a7b791677adfc`。署名と標準Releaseの全160 CTest、従来構成の全159 CTestを確認した。[PatternRollの接続](../../apps/desktop/src/editors/PatternRoll.cpp)

`accordion` でバーのつまみを下へドラッグし、AXのピッチ位置は両候補で57から76.4397へ移った。展開・時刻スクロール後・押下・ピッチ移動の領域9,520画素は両候補で全画素一致した。先行候補の `Scrollbar track`、`Scrollbar buttons` は、再試験した通常操作の新候補では出なかった。初回失敗を強制した場合も、復旧後に同じ位置まで移動して保存できた。保存し直したSTPは時刻バーの検証結果と全バイト一致した。他のPattern表示状態、`PatternRoll::horizontal_` が表示される入口と、ロール本体の描画は台帳に引き継ぐ。

候補・CTest・画素集計は `pattern-roll-pitch-scrollbar-native/`。再現手順と証拠は `style-pitch-scrollbar-accept.zsh` と `style-pitch-scrollbar-{ref,final,initial}/`。
