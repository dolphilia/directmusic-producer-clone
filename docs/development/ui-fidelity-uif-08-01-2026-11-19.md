# UIF-08-01　Helpメニューと独立Helpから本体への復帰

macOS Releaseの1280／900 ptで、HelpメニューからContentsを開き、独立Helpを閉じて同じProject・Tree選択・ToolGraphへ戻ることを確認した。Helpメニューに区切りを追加し、初期窓を700×448 ptの外寸にした。UI14のHelp資料は4/4図を目視した。[独立照合結果](../../local/evidence/ui-fidelity/UIF-08-01/verification.json)

## 原版の4図

O。2026-10-10に採取されたDirectMusic Producer 5.3.0.900の図01はContentsとAbout DirectMusic Producer...の間に区切りがある。図02ではContentsを開くと独立したHelpが本体の手前に出る。図03の初期表示は左に目次・キーワード・検索、閉じたDirectMusic Producerの目次ルート、右に開始ページとリンク。戻る／進むは灰色。図04はAlt＋F4でHelpを閉じて本体に復帰した状態で、Project名は開く前と一致する。本文と4図のSHA-256は調査コミット `e48dba8d07ba373fe14b3741fbc44f5b54025c6b` と `4eb821833a48bb37c34deb042c9e6c895f0d994c` の両方と一致した。[原版の操作](../../legacy/windows/docs/analysis/original-gui/ui-14-help.md#開く閉じる操作) · [4図の一覧](../../local/evidence/ui-fidelity/UIF-08-01/reference/overview.png)

| 対象 | 掲載・採取画像 | 論理寸法 |
| --- | --- | --- |
| 原版の本体と独立Help | 200%表示、本体1922×1460 px、Help1392×886 px | 本体961×730、Help696×443 |
| Macの基準版 | Retina 2×、本体2560×1656 px、Help1520×1026 px | 本体1280×828 pt、Help760×513 pt |
| Macの修正後 | Retina 2×、本体2560×1656／1800×1656 px、Help1400×896 px | 本体1280×828／900×828 pt、Help700×448 pt |

## Helpを開く・閉じる

L。UIF-07-425の幅別Project各26ファイルを複製した。試料準備時にContainer1.copの絶対パス2件を付け替え、Project索引ではコピーのパス長に応じて該当サイズ欄を更新した。Toolgraph1を編集対象にし、Treeで論理ノードToolgraph1を選択した。基準版はContentsから独立Helpを開き、Back／Forwardを無効にし、⌘Wで同じTree選択へ戻った。基準版のメニューは共通の区切りがなく、採取時は矢印キーとReturnでContentsを選んだ。[試料準備](../../local/evidence/ui-fidelity/UIF-08-01/setup.py) · [基準版の初期窓](../../local/evidence/ui-fidelity/UIF-08-01/baseline/wide-help-open.jpg) · [基準版の復帰](../../local/evidence/ui-fidelity/UIF-08-01/baseline/wide-tree-focus-after.txt)

L。修正後の両幅で、アプリ内HelpのContents、区切り、About DirectMusic Producer...の順序を画面とAXで確認した。Contentsで独立したDirectMusic Producer Helpが開き、左にContents／Index／Searchと閉じたルート、右に英語の開始ページ、下線付きのリンクを表示した。初期のBackとForwardは両方無効。900 ptではスクロールして本文末尾のAudioPath FileOutputまで表示した。Macのタイトル、本文、バナー、フォントは現行Helpを使用した。[Helpメニュー](../../local/evidence/ui-fidelity/UIF-08-01/narrow-menu-detail.jpg) · [独立Helpと背面の本体](../../local/evidence/ui-fidelity/UIF-08-01/wide-help-open.jpg) · [900 ptの初期表示](../../local/evidence/ui-fidelity/UIF-08-01/narrow-help-open.jpg) · [本文末尾](../../local/evidence/ui-fidelity/UIF-08-01/narrow-help-scrolled.txt)

L。1280 ptは⌘W、900 ptはHelpの閉じるボタンを使った。どちらも本体のFarmGameProject、TreeのToolgraph1選択、開いているToolgraph1の1-16と18, 20が戻った。追加クリックせず上矢印でファイル行Toolgraph1.tgp、下矢印で論理ノードToolgraph1へ戻ることを確認し、フォーカスがTreeへ復帰していることを照合した。[900 ptのHelpを閉じた直後](../../local/evidence/ui-fidelity/UIF-08-01/narrow-tree-focus-after.txt) · [上矢印](../../local/evidence/ui-fidelity/UIF-08-01/narrow-tree-key-up.txt) · [下矢印](../../local/evidence/ui-fidelity/UIF-08-01/narrow-tree-key-down.txt)

## 保存物と判定

L・D。両幅でProjectを保存確認なしで閉じ、通常終了した。試料準備後から終了後まで、各26ファイルのSHA-256と更新時刻が一致した。Debug／Releaseをビルドし、CTestは各147/147件成功した。基準1本と修正後2本のReleaseは署名・実行パス・PIDを照合した。48 kHzのCore Audio callbackを確認し、Transport起動、非ゼロ出力、MIDI出力は各0件だった。[ファイルと操作の検証](../../local/evidence/ui-fidelity/UIF-08-01/verify.py) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-01/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-01/ctest-release.log)

メニューの入口と区切り、独立Helpの初期表示と本体への復帰を修正受入。原版CHMの固有本文・バナー、日本語のボタン表記、フォント・印刷・オプションの操作、原版の検索・履歴・F1の文脈連動、Aboutの内容は保留。次はStylePlayerの素材あり起動と初期状態を照合する。[資料台帳](../plans/macos-original-gui-source-register.md)
