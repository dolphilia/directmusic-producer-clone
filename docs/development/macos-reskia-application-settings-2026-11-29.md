# アプリ設定の分類一覧・ショートカット表とページの描画

段階2で、既存の共通表見出しに続き、設定の分類行、ショートカット表の行背景・セル、ページの枠・背景・ラベルをReskiaへ接続した。現行の表と分類の選択、行のスクロール、設定値の反映、キーボード操作と寸法を使った。ショートカットの割当・削除・既定値に戻すボタンは閲覧画面の仕様どおり無効。ウィンドウのタイトルバーはmacOSの描画を使う。[設定の描画](../../apps/desktop/src/appearance/ApplicationSettings.cpp) · [表見出しの既存受入](macos-reskia-shared-headers-radio-2026-11-29.md)

通常とReskia有効のarm64 Releaseを構築し、CTestは各159件成功。署名済み候補の実行ファイルSHA-256は `cfd4ded80b890ace2a03f907c2a6e7a3b9383e931ee3f10961d7bf375c7b2da8`。外部ディスクの `scratch/reskia-application-settings.3YEe9r/` にビルド、CTest、署名照合、候補・ソース・入力のハッシュを保存した。両方式とも同じAppKitメイン窓と同じ `Windows Focus Baseline.pro` の独立コピーを用い、日本語900 ptと英語1280 pt、Retina 2倍で比較した。

1. Command＋コンマで設定を開く。一般から実験的な機能を開き、縦表示をオフにした。初期再生表示の値を保持して無効になることを日英で確認した。保存された設定は両方式の独立したプロファイルで `application-enable-vertical=0`。日本語の別プロセスで開き直すと無効状態が復元された。
2. ショートカットを開き、2行目をクリックして選んだ。Page Downで別の行へ移り、選択とスクロールを両方式で確認した。割当・削除・既定値のボタンは全て無効。画像は `selected.png` と `scrolled.png`。分類の選択背景2,340画素と分類枠976画素は一致した。表の選択背景は日本語・英語の両方で4,320画素が一致し、日本語でスクロールした後も4,032画素が一致した。文字・アイコンの輪郭は描画方式による画素差がある。
3. オーディオ／MIDIからMIDI・再生設定を開き、Escで取り消して設定へ戻った。もう一度Escで作業領域へ戻った。各ページのウィンドウ枠とアクセシビリティで取得した各一覧のコントロール名、クリック領域、無効状態が一致した。日英の各Projectは8ファイルとも元のハッシュを保持した。

実際のReskia経路は `Settings category rows`、`Settings page background and frame`、`Settings page labels`、`Settings shortcut row background`、`Settings shortcut cells` の実行ログで確認した。通常ポインター・キーの手順は `settings.zsh`、状態・設定値の照合は `settings-check.json`、画像の比較は `pixels.json`。設定窓のスクロールバー角と一時的な子ビューの合成、テキスト入力がある関連ダイアログ、異なる表示倍率の往復は台帳に引き継ぐ。次の補助窓はOutput StatusとSynth Statusで、再生中のメーターと点灯、Mute／Solo、Resetを確認する。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
