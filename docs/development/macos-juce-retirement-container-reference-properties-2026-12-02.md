# Container Reference Properties

## 描画経路と候補

標準Releaseのモーダル版を `ContainerReferenceContent` に接続した。Reskiaで親フォーム、Design／Runtime／Cache、参照情報、Aliasの枠、Keep、OK／Cancelを描き、AppKitが入力・選択・フォーカスとAXを担当する。モーダルの確定時に文書のリビジョンを確認して既存のContainer編集コマンドを実行する。Script ContentのContent Identifierは読取り専用で、同じフォームからKeepを編集できる。旧AlertWindowの識別子・参照フォームを標準Releaseのコンパイル経路から外した。浮動Propertiesは既存のホストとFile情報・即時更新を使い、その描画依存を台帳に引き継ぐ。[入口と書き戻し](../../apps/desktop/src/editors/ObjectGraphEditor.cpp#L708) · [専用面とキー操作](../../apps/desktop/src/appearance/ContainerReferenceContent_mac.mm) · [描画ターゲット依存](../../local/juce-retirement-dec01/container-reference-final-candidate/paint-deps.log)

比較候補の実行ファイルは `7afbe1a18f5a7e335b0a801044930def6deff68deda0882cbb89343925e86d2e`。標準Releaseのad hoc署名済みarm64 ZIPは `f365f5b3896fc6b8c70890332675652f3db692eb0b8d441e07ae950be7efe785`、空の場所へ展開した実行ファイルは `ff9a9a9cb54430ff697318265c097118151109c92c60e70bf072d10a8332acfb`、Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開後に署名を検証した。CTestは標準160件、比較構成159件が通過した。専用面のコンパイル依存と未定義シンボルにはJUCE参照が0件だった。[署名・アーキテクチャ・ハッシュ](../../local/juce-retirement-dec01/container-reference-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/container-reference-final-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/container-reference-compat-ctest.log) · [専用面の未定義シンボル](../../local/juce-retirement-dec01/container-reference-paint-undefined.txt)

## 3タブの操作と保存

`Script Audition Proof.pro`（`4d26f934db3065735cf100513595caa786076902577493dacbc834d59406927f`）と `Runtime Set.cop`（`a20aca1e25694370c823f14e68aa161e3b891f15db8e03aedfcb875bf834755a`）を試行ごとにコピーした。Treeから `Runtime Set.cop` を開き、`Scene Arrangement` の参照行をダブルクリックした。Designで文書名、保存された参照先、Aliasを示し、RuntimeはEmbed Runtime、CacheはKeepオフで開いた。Control＋Tabと左右矢印でページを切り替えた。[先行候補の3タブ](../../local/juce-retirement-dec01/container-reference-tabs-baseline-en2/) · [移行候補のキー操作と画面](../../local/juce-retirement-dec01/container-reference-final-full/)

AliasとKeepの変更をEscで取り消し、入力ファイル一式を保持した。既存の `Bird Overlay` との重複では警告後に元の値を表示した。前後に空白を付けたAliasを `Playback Scene` として保存し、Keepをオンにした。Undoは入力、Redoは編集済みCOPへ全バイト一致し、別起動で両値を復元した。編集済みCOPは両候補で全バイト一致し、SHA-256は `515d2da900c746cafc9061935274c26ea426ce9bced92de73a4db962a7287fd0`。独立RIFF読取りで、対象の `coba` と `cobh` のKeepビットが変わり、参照先・所属・ほかの項目を保持したことを確認した。[両候補の保存比較](../../local/juce-retirement-dec01/container-reference-saved-comparison.json)

Script Contentの `Samples — Scene PCM` をTreeのPropertiesから開くと、Designに読取り専用のContent Identifierが表示された。入力で値を保持し、CacheでKeepを切り替えてEscで取り消した。独立ContainerのTreeのPropertiesから開く浮動版では、Designのファイル情報とCacheのKeepの即時反映を確認し、Undoで元の値へ戻した。両試行で入力ファイル一式のハッシュを保持した。[Script Content](../../local/juce-retirement-dec01/container-reference-script/) · [浮動Propertiesの即時更新とUndo](../../local/juce-retirement-dec01/container-reference-modeless/)

Segment Linksは `Bird Overlay.sgp` の作業コピーへ `Runtime Set.cop` の `RIFF DMCN` を埋め込んで比較した。Segment配下の `Runtime Set` → Embed Runtime → `Scene Arrangement` のPropertiesを開くとAliasを表示した。Keepを変更してEscで閉じ、Projectと埋め込み済みSegmentの入力ハッシュを保持した。[素材とSegment Linksの操作](../../local/juce-retirement-dec01/container-reference-segment-verified/)

## 表示、診断、復旧

英語1280 pt・日本語900 ptそれぞれの1×／2×で、先行と移行候補の3タブの窓位置と寸法550×260 ptが一致した。英語2×の画素差は572,000画素中、Design 25,749、Runtime 4,541、Cache 16,325だった。Designのタイトル447 px、文書名370 px、3タブの文字幅64／79／57 px、Runtimeの本文191 px、CacheのKeep見出し471 pxは一致した。先行はDesignのAlias値をAXに返し、通常画像の入力枠内には文字がなかった。移行候補はAliasの既定値を枠内に表示し、共用の角形チェックとフォーカス枠を描く。[倍率・位置・画素差](../../local/juce-retirement-dec01/container-reference-layout.txt) · [英語2×の文字領域](../../local/juce-retirement-dec01/container-reference-text-ink.txt)

`--snapshot-project-choice` の診断PNGは1100×520 px、SHA-256は `6b46e8a118ddf267f42a9575d67f592b4c392bb9fec547ddc5d61a1e3658f03d`。通常画面と異なる1,094画素は1階調以下だった。`PRODUCER_CONTAINER_REFERENCE_SURFACE_FAILURE=initial` で初回のAppKit状態表示を採取して通常表示へ復旧した。`resize` では2×→1×→2×で前のReskiaフレームを保持し、復帰したCache画面は往復前と572,000画素すべて一致した。両試行でKeepを変更し、Escで入力ファイル一式を保持した。倍率の異なる物理ディスプレイ間の移動は最終統合に引き継ぐ。[診断](../../local/juce-retirement-dec01/container-reference-diagnostic/) · [初回失敗](../../local/juce-retirement-dec01/container-reference-initial/) · [倍率往復](../../local/juce-retirement-dec01/container-reference-resize/)

診断の振り分けを共用するChange Content Identifierを英語2×で再試験した。診断PNGは受入時と215,600画素すべて一致し、Escでファイル一式を保持した。[Change Content Identifierの回帰](../../local/juce-retirement-dec01/container-reference-content-identifier-regression/)
