# オフラインHelpの本文・目次・索引・検索のスクロールバー

2026-11-30。Help本文のビューポート、目次Tree、索引の一覧、検索結果の一覧に共用 `NativeScrollbar` を接続した。既存のスクロール範囲・入力とAXを使い、矢印、レールとつまみは固定Reskiaで描いてAppKitの専用面に提示する。記事の折返しや結果一覧の件数が変わったときは、可視位置を動かさない範囲の変更も新しいつまみへ反映する。[Helpの接続と範囲の更新](../../apps/desktop/src/appearance/HelpWindow.cpp)

## 候補と素材

比較基準の展開arm64は `880484d328354a342d461bd9826f45ae0648b76dfd51de3a721bdd74f7f05cef`。初回実装の比較候補は `09aa52b42a571d63428c7f4a37942b0a026598bbd0274b805c7767177574b905`。範囲の追従を修正した候補は `6ea2130ab17e136f9187f4f56e379edbfb34cb092134db4ca2209e62505602fc`、アドホック署名ZIPは `acbad125178f71e06690414f2a18a43be7eed4f874d8d914c360dd87baab1324`。固定ReskiaのSHA-256は `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。標準Releaseの全160 CTestと従来構成の全159 CTest、空の場所に展開したアプリのarm64と `codesign --verify --deep --strict` を照合した。

| 素材 | SHA-256 |
| --- | --- |
| `Count Study.pro` | `e80b914e25e99d99ddefef4e7da7806fa2647c4aaa4363e2124011c657102440` |
| `Six Eight.sgp` | `1e020637dc732f0c927010fb48bc345adbe9ea87d1d2703a6882822296b92540` |
| 日本語設定 | `edd4f274bf5f43665587d8d164d78291843e16c8cf8b574d8201d24534d8f8e6` |
| 英語設定 | `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15` |

同じ素材から別の作業コピーを作成し、Helpのクライアント740×480 pt・2×で比較した。`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE`、`PRODUCER_HELP_PAINT_PROFILE` を各1。起動だけに機器列挙を省く診断用ライブラリを適用した。

## 通常操作と範囲の再描画

F1からHelpを開き、索引で「パターンエディターとパート表示」を選び、文字を2段階拡大した。英語の初回候補では本文の可視左端を動かさない文字拡大でつまみの長さが古いまま残り、13,888画素中6,128画素のRGBに4を超える差が出た。記事と一覧の寸法変更を監視してスクロール範囲を更新する修正後は、同じ領域の差が窓下端の8画素に収まった。最大差は2だった。目次・索引・検索のバーの比較域は英語で全画素一致した。

英語では本文をページ送りし、つまみを上へ戻した。本文のスクロール位置は両候補で `0 → 434 → 244` pt、「戻る」「進む」の後も244 pt。索引と検索結果では0→112 pt、目次は0→57 ptへ移動した。AXに記録された各バーの位置と寸法は一致した。改修候補から `Print article` を押し、OSのPrintが開いたことをウィンドウ一覧で確認した。Esc後にHelpへ戻り、Helpを閉じて元の文書へフォーカスが復帰した。Project一式のハッシュを保持した。

日本語でも `0 → 434 → 259` ptと履歴後259 ptを両候補で照合した。文字拡大後の本文バーの差は13,888画素中6画素で最大2だった。「記事を印刷」で同じOSのPrintを開き、取消しと文書への復帰を確認した。

`PRODUCER_SCROLLBAR_SURFACE_FAILURE=initial` の英語試行では、Helpの起動とタブ表示で初回失敗時のAppKit状態表示を記録し、通常と同じページ・ドラッグ・履歴復帰、印刷取消しを再実行した。先行候補のHelp表示で出た `Scrollbar track` と `Scrollbar buttons` の旧経路ログは改修候補の同じ操作で出なかった。初回候補ではSettingsのショートカット、Treeの縦横、ToolGraphの10列への移動も再試験した。範囲追従の修正はHelpの内部に限定した。

証拠のルートは外部ディスクの `scratch/juce-retirement.ve8TlH/`。候補・テストは `help-scrollbars-range-sync/`。基準操作は `help-scrollbar-accept.zsh` と `help-scrollbar-ref-{en,ja}-v2/`、再試験は `help-scrollbar-accept-final.zsh` と `help-scrollbars-final-{en,ja}/`、画素の集計は `help-scrollbar-pixels.zsh`。アプリ本窓と別のHelp窓はウィンドウ一覧の座標を使って画面から採取した。[先行する本文と印刷の比較](macos-reskia-help-scroll-2026-11-29.md)

初回失敗試行は `help-scrollbars-final-initial/`。通常試行で本文の下矢印を押した位置では両候補ともスクロール値が0のままだった。矢印の入力反映は、別の本文位置で矢印のAX領域を特定して再試験する。同じ窓を開いたままの倍率往復はHelp全体の最終確認に引き継ぐ。
