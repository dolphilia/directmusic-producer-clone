# Project Tree行メニューの保持型UI接続

2026年12月6日。macOS 15.8.3（24H241、arm64）で、`Windows Focus Baseline.pro` と7件のSegmentを複製して比較した。英語の1280 ptドックは2×、日本語の900 pt主窓から分離した浮動Treeは1×。比較基準は退役完了時の署名済み展開候補、実行ファイルSHA-256 `7c2586f8cb58f0c31bf131dab0078eff665dd4045e9d3125f201969a58498610`。 [段階4の受入条件](../plans/macos-post-juce-integration-plan.md#52-最初の製品画面はproject-treeの行メニュー)

## 配置と操作

- 既存のProject Treeの行とコマンドからメニューを開き、各パネルの行を固定版のClayで配置する。親子メニューは、画面の左上を原点にした一つの `uicomponents::core` のツリーを共有する。Reskiaの行描画、ポインターの行判定とアクセシビリティの矩形が、この配置を参照する。各項目を実行する前にコアで有効状態を確認する。AppKitはパネル、メニュー通知、キー入力とOSメニューへの切替を担当する。 [製品の接続](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm) · [Clayの固定取得](../../cmake/ProducerClay.cmake)
- 英語ドックでは右クリックとShift＋F10、親子をEscで順に閉じる操作、無効なPasteのクリック、macOSのFileメニューへの切替を確認した。ファイルサイズ順とファイル名順を選ぶと、同じ7件が基準版と同じ順序になった。文書行の名前を変更し、保存したSegmentに変更後の名前が入ることも照合した。
- 日本語浮動では右クリックで親子を開き、Esc、無効なペースト、macOSのファイルメニューへの切替、ファイルサイズ順の確定を確認した。日英とも右開きと画面右端からの左反転でAX矩形が基準版と一致し、左に出た子をクリックして、同じProject行を選んだ状態で並べ替えを確定できた。描画失敗 `initial` を注入した英語ドックでは、Reskiaの初回失敗を記録し、次の描画で親子の表示を確認した。

## メニュー幅と画素

共通の `caption` フォントで、英語を12 pt、日本語を含む行を11 ptとして計測した。コンパクトメニューは、最長ラベルの実測幅を切り上げて左右分の合計39 ptを加える。親の最小幅は88 pt、子は0 pt。どちらの条件も画面の可視幅による幅の制限はかからなかった。

| 条件 | 最長ラベル | 丸め前の幅 | 基準と候補の外寸 |
| --- | --- | --- | --- |
| 英語の親 | `Duplicate Windows Focus Baseline...` | 178.3400 pt | 218×269 pt |
| 英語の子 | `by Filename` | 59.1300 pt | 99×53 pt |
| 日本語の親 | `Windows Focus Baseline を閉じる` | 149.2700 pt | 189×269 pt |
| 日本語の子 | `ファイルサイズ順` | 73.6900 pt | 113×53 pt |

12月5日の試作と今回の退役完了版はいずれも上表の幅。12月3日の比較値に対して記録した差は、今回の移行の前後では0 ptだった。英語2×と日本語1×で、親単体と子の全画素が一致した。子を開いた状態の親には、子が隣り合う側の19〜20 ptの範囲に最大5階調の差があった。差の範囲は右開きと左反転で左右が入れ替わり、子窓の影がかかる縁と一致した。 [12月5日の試作の寸法](retained-ui-project-menu-and-native-operations-2026-12-05.md#1-project-treeのメニュー)

## 試験範囲

製品Release 160件、`libuicomponents` 単体ReleaseとASan／UBSanで各10件、インストール先のパッケージ利用3件が通過した。単体では、重なった親子の描画順とヒット、無効項目、起点の消滅、Escと外側を押した場合の捕捉解除を照合した。署名済み展開候補のJUCE GUI監査では、ヘッダー、リンク入力、リンクマップ、シンボル、バンドルの動的依存の該当件数がすべて0だった。

VoiceOverを有効にした英語ドックと日本語浮動で、同一候補の項目名を字幕に確認した。`VO+右矢印` で子を開き、`VO+下矢印` と `VO+Space` でファイルサイズ順を確定した。日英とも行順が同じように変わり、設定値 `project-tree-sort=size` を記録した。外部AXクライアントで選択中の並べ替えの `On`／`オン`、Paste／ペーストの無効状態、画面矩形を照合した。無効状態とチェック状態の字幕は後続の候補で確認した。 [VoiceOverの追試](post-juce-voiceover-pinned-release-2026-12-06.md)

最終の署名済み展開実行ファイルは `9111568b0bb721175b54f5c9d38425f918b0c538d0a4c2c8782362b82440c15c`、ZIPは `14af2a2c9d0d43deafa16da25c1d24cddee33d45f5108fde43065d06e405b612`。Producerの基点は `c51de81a4cf996d872fc3115bc3b7c44b9949aab`、変更を含む `libuicomponents` のソース一式は `50a4916972353b1b1126d6f09e097cf49ec4e76807b3afd5e131d5ee1fce6c94`。 [署名済み候補・ソース・画面・AX・VoiceOverの記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-retained-tree.pxZfF3nD/>)
