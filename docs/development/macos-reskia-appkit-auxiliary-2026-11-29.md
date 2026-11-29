# 補助窓とメニューをReskiaからAppKitへ提示

段階6で、アプリが作る補助窓とポップアップにAppKitバッキングを使う経路を接続した。浮動窓と各ダイアログは既存の窓設定で作成してから描画先を選ぶ。既存のクラシックLookAndFeelを引き継ぎ、従来JUCE既定の外観を使う窓ではV4の描画設定を保持する。独立メニューはJUCEが配置と入力を設定した後、公開コールバック `preparePopupMenuWindow` でReskiaを選ぶ。AppKitの子文書に重ならない埋め込み一覧は親ビューで描画する。ドックのドラッグ像は元ビューをReskiaで描画してから一時窓に提示する。[補助窓の接続](../../apps/desktop/src/appearance/ProducerLook.cpp#L78) · [独立メニュー](../../apps/desktop/src/appearance/ProducerLook.cpp#L1242) · [ドックのドラッグ像](../../apps/desktop/src/Main.cpp#L2277)

通常構成とReskia構成のarm64 Releaseをビルドし、CTestは各159件成功した。ZIPから別ディレクトリへ展開し、arm64、署名、同梱Reskiaの参照を確認した。展開した実行ファイルのSHA-256は `88b36f3e2aa03ee86aa02788311d683a0ee7356479a7aa2ef2caa815e712dddc`。素材、候補とソースのハッシュ、ビルド、署名、実行ログ、画像と操作スクリプトは外部ディスクの `scratch/reskia-appkit-aux.A412WB/` を参照。両方式とも同じ候補、AppKit窓、共通部品とエディターのReskiaを使い、`PRODUCER_APPKIT_RESKIA_FRAME` でCoreGraphicsの提示とReskiaの直接描画を比較した。アプリの起動と操作はそれぞれ独立した `local/` の素材コピーで行った。

## メニューとコンボの通常操作

- `Windows Focus Baseline.pro` の日本語UI・900 pt・Retina 2倍で、ウィンドウ内の表示メニューを開いた。両方式で表示範囲は `(145, 73)` の294×469 pt。Escで閉じても時刻と文書を保持し、再度開いて子文書に重なる位置から拡大できた。比較領域の505,680画素は全数一致。シーケンス描画の項目へポインターを移すと、親メニューに隣接して120×46 ptのサブメニューが表示された。比較領域の22,080画素は全数一致。Escで閉じて編集対象のVelocityへ戻り、Projectファイルは入力と全バイト一致した。Reskia側のログで親の588×938 pxとサブメニューの240×92 pxのラスタを確認した。証拠は `menu/tree-reskia-*-menu/`、`menu/tree-reskia-*-submenu/` と `*-pixels.txt`。
- `Secondary Slots.pro` は両方式ともCue A参照が欠けたコピーを使い、英語・1280 pt・Retina 2倍でHostを前面に出して候補を開いた。独立コンボの位置と全幅149 ptが一致した。Escで欠落状態を保ち、開き直して右端からCue Bを選ぶと一覧が閉じた。Reskia側のログで298×82 pxのラスタを確認した。証拠は `choice-*/missing-reskia/` の画面、AX、ウィンドウ一覧とログ。[重なり修正の基準](macos-appkit-combo-popup-2026-11-29.md)

## 再生設定の通常操作

`Count Study.pro` の英語UI・1280 pt・Retina 2倍で、Metronome、Alternate Tempo、MIDI/Performance、Echo MIDI Input、Transitionの通常操作を照合した。先頭拍のVelocityを87に変更して取り消すと元に戻り、確定した値は同じ設定を使った別プロセスで87を表示した。Alternate Tempoは115の取消し、PerformanceはVoicesを32まで入力してAdvancedのEchoを閉じた後の値保持と、親ダイアログの取消しを確認した。比較した8画面のAX値と座標、両作業コピーのProject内容は一致した。各窓のAppKitバッキング選択とReskiaのラスタをログで確認した。比較した4領域では、画素差は各領域の0.7%未満だった。設定変更後の発音は既存の試験結果を引き継ぐ。証拠は `transport-*/options-reskia/` と `options-pixels.txt`。[再生設定の既存受入](macos-reskia-transport-options-2026-11-29.md)

## オフラインHelpとシステム印刷

`Count Study.pro` を開き、英語と日本語それぞれ1280 pt・Retina 2倍でF1、索引と本文検索、検索語の選択とキャレット、未一致、記事への移動、文字サイズ変更、戻る・進むを照合した。各言語の16状態のAXスナップショットは両方式で一致した。印刷はシステムダイアログの表示、Escでの取消し、Helpへの復帰を確認した。Helpを閉じた後は、元の文書が残る。Reskia側のログでHelpの1480×960 pxのバッキング描画を確認した。全域ラスタ各12回から求めたp95は英語150.541 ms、日本語142.426 ms。従来経路と最終提示の計時、本文の連続スクロールは追試に残す。証拠は `help-*/{en,ja}-reskia/`。[Helpの本文と入力の比較](macos-reskia-help-tree-text-2026-11-29.md)

## 浮動ツールバーとドラッグ

`Windows Focus Baseline.pro` の日本語UI・900 pt・Retina 2倍で、ツールチップ、グリップのドラッグ像、Escでの浮動化取り消し、StandardとTransportの浮動窓、上・下への再ドック、DenseStripsの最小化と復元・閉鎖を照合した。13時点のドック位置・浮動範囲・ガイド・作業領域・前面文書が一致し、両方式の別起動でStandard上段・Transport下段を復元した。Project内容は両方とも入力と全バイト一致した。Reskia側のログでドラッグ像自体のReskiaラスタ、ツールチップ・ドラッグ像・浮動窓のAppKitバッキングを確認した。復元したDenseStripsの再生・即時停止では、両方式の実機Core Audioが48 kHzで非ゼロの出力を生成し、期限超過と外部コールバック欠落は0件だった。証拠は `floating-*/tree-reskia/` と `floating-states.json`。[ドックと最小化欄の比較基準](macos-reskia-workspace-bars-2026-11-29.md)

別プロセスでDenseStripsの0〜6,144 tickを書き出したWAVは全バイト一致した。SHA-256は `609f5dfcca238ac6d6310417ef1c1c2924fe0119ff8166e28f08c7f3c7247248`。再生・停止の捕捉時刻により、実機の非ゼロフレーム数は異なる。

## Script Message Windowと変数ダイアログ

`Script Audition Proof.pro` の英語UI・1280 pt・Retina 2倍で、変数入力の確定・取消し、ルーチンの実行、Message Windowの表示と閉鎖を照合した。閉じた後のフォーカスは両方式ともScript Routines。構文診断から3行目を `Count = 11` に直すと、Undoで構文エラーへ、Redoで修正済みへ戻った。保存したScriptは全バイト一致し、ProjectはScript参照の保存時刻フィールド以外のバイトが一致した。別プロセスでは初期値11を復元し、実行後に12を表示した。Reskia側のログで変数ダイアログとMessage WindowのAppKitバッキングを確認した。証拠は `script-*/script-reskia/` と `script-project-compare.txt`。[既存のScript入力の受入](macos-reskia-script-text-2026-11-29.md)

実機Core Audioは両方式とも48 kHz、DLS 36,000 frames。呼出し3件、欠落aliasによる予定のエラー1件、コールバック期限超過、外部コールバック・Script・ルーティングの欠落は各0件。0〜512 tickのオフラインWAVは全バイト一致し、SHA-256は `1c72befdc77d08857b74d0e57fefd38846cbeb85362e105547f6bfbbb40f89f8`。

## 描画面の失敗と復旧

同じ展開候補を `PRODUCER_RESKIA_TEST_SURFACE_FAILURE=1` で起動した。アプリのログで描画面の作成失敗とJUCEへの切替を確認し、`EditPosition.sgp` でノート削除・保存・Undo／Redoを実行した。次の起動ではReskiaに復帰し、保存した削除状態を復元した。ピアノロールでOption＋Returnを使ってノートを追加して保存し、さらに別のプロセスでその保存値を復元した。復旧後に変わったRIFFチャンクは `seqt` のみで、24バイトから44バイトになった。証拠は `menu/tree-reskia-frame-failure/` と `forced-failure-*.log`。

## 残件

今回採取した通常操作のログ22本には、既知のReskia失敗・バッキング選択失敗の報告がなかった。統合候補の判定には、標準生成アラート、Waveの浮動Properties、ほかのダイアログと独自LookAndFeelの一時窓、Project Treeとエディターのドラッグ像を引き続き照合する。Helpの連続スクロールと従来経路の比較計時、等倍と倍率往復も残る。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

## メトロノームの長い選択一覧

Help修正後の展開候補 `f18a7de931b3653691aae9d05e14d7a4c116e18f4c254c9405a135c986c10d66` で、英語1280 pt・Retina 2倍の `Count Study.pro` のMetronome Optionsを開いた。Beat One Note valueの128音の一覧は、先頭に選択行を揃え、両方式とも画面座標 (624, 376) に173×86 ptで表示された。ホイールで下へスクロールし、矢印キーの後にEscで閉じると選択はC 3のKick Drum 1のまま。もう一度開いて同じ量をスクロールし、表示されたB 1をクリックして確定した。どちらの操作でも元のコンボがフォーカスを取得した。OKで保存し、別起動でもB 1を確認した。Projectは両方式とも入力と同じだった。

開いた直後、スクロール後、確定直前の画面は、それぞれ59,512画素のうち47画素にRGBの差があった。Reskiaのログで `Detached choice list: selected AppKit backing image route` を確認した。比較時は共通部品のReskiaを有効にし、AppKitへの最終出力を切り替えた。証拠は外部ディスクの `scratch/reskia-help-scroll.Cu4laC/live/choice-list/` と `choice-list-pixels.txt`。埋め込み選択一覧は台帳に引き継ぐ。[専用ChoiceListの実装](../../apps/desktop/src/appearance/ProducerLook.cpp#L712)
