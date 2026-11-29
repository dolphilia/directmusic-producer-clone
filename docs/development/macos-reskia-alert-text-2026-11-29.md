# 共通ダイアログの文字入力をReskiaへ接続

残存描画の段階5・6。共通ダイアログに標準の入力欄が追加されたとき、本文・選択・キャレットを既存のReskia文字描画へ渡す。入力欄の生成とフォント、ラベル、アクセシビリティ、キー入力と確定・取消しはアラートの既存部品を使う。入力欄がすでに描画キャッシュを持つ場合は、それを保持する。[共通アラート](../../apps/desktop/src/appearance/ProducerLook.cpp#L460) · [テキスト入力の描画](../../apps/desktop/src/appearance/ProducerLook.cpp#L423)

標準の `addTextEditor` を呼ぶ30箇所をソースから確認した。Bookmark、DLS試聴先、範囲WAV、改名・新規Project・Compose Chordsのほか、AudioPath、Container、Properties、Script、Timeline、ToolGraph、Waveのダイアログが共通の接続を使う。見た目と操作の確認は画面ごとの実機試験に対応させる。ソース索引は外部ディスクの `scratch/reskia-alert-input.T2EiWt/alert-text-calls.txt`。

## 比較候補

英語で同じAppKitウィンドウを使い、JUCE描画、ReskiaのAppKitバッキング、部品だけのReskia描画とJUCE合成を比較した。ベースコミットは `d9ecc76d24957baf4ba44a608b47870a14746811`。前回の展開候補でBookmarkの選択・コピーとEsc、DLS試聴先の2欄と確定・取消し、範囲WAVの保存を先行確認した。[前回の展開候補](macos-reskia-file-properties-2026-11-29.md#展開候補と描画経路)

今回のarm64 Releaseは通常構成とReskia構成でCTest各159件成功。署名を検証したZIPのSHA-256は `d34feaed067946a1eaccdd53b6f94fe44d4055f83defe8ed7e3dda62b3bfcd6e`、展開した実行ファイルは `e4fb92d55e1f3fea8752aee6c14a5d4733e7f2d6634a75d11dbbf4e55d27cf0e`。外部ディスクの `scratch/reskia-alert-input.T2EiWt/` に `candidate.sha256`、`source.sha256`、素材と操作の各結果を保管した。

## Add Bookmark

`Secondary Slots.pro` の別コピーを各方式で開き、Prepared Cuesを呼び出してからAdd Bookmarkをクリックした。メイン窓は1280 pt、Retina 2倍。入力欄は両方式で `(545,430,280,22)` ptだった。初期値の `Host` を選択してCommand＋Cでコピーし、macOSのクリップボードと照合した。`Discarded Name` に変更してEscで閉じると、Prepared Cuesと入力ファイルのハッシュを保持した。

開き直して `Classic Bookmark` を入力し、左矢印とShift＋左矢印で末尾の `k` の直前にある `r` を選択した。右矢印で選択を解除し、Returnで確定。Undoを保存したProjectでは登録内容が入力のPrepared Cuesに戻り、Redoを保存すると両Bookmarkが登録された。各段階の保存ファイルはJUCEとReskiaで全バイト一致した。別プロセスで `Classic Bookmark` を呼び出し、4枠と1枠目のCue Aを両方式で復元した。Project以外の文書は入力ハッシュを維持した。[Bookmarkの先行受入](macos-reskia-bookmarks-2026-11-29.md)

入力欄の枠、表示位置と選択範囲は両方式で一致した。枠を含む24,640画素では、1文字の選択時に1,445画素が異なり、比較画像では文字の輪郭に差があった。操作、実機画像、AXとプロセスのログは `native-case.zsh` と `candidate-bookmark-{legacy,direct}/`、画像計測は `bookmark-pixels.txt`、RIFFで読み出した登録内容とハッシュは `bookmarks-verified.json` と `bookmarks-comparison.sha256`。

## DLS試聴先

`S3 Study.pro` のツールバーで追加を開き、名前欄に `Raster 44.1k` を入力した。Tabで再生レート欄へフォーカスを移し、`44100` を入力して確定した。編集を開き直して `48000` を入力し、Escで閉じた。再表示後と別プロセスで `Raster 44.1k`、44100 Hz、DLSサポートNoneを保持した。設定ファイルとAXで照合し、Projectと素材はすべて入力ハッシュを保持した。

両方式で名前欄とレート欄の矩形はそれぞれ `(52,141,322,22)`、`(52,191,322,22)` pt、フォーカスはTab後の再生レート欄で一致した。選択を解除したレート欄では、`44100` の輪郭を含む差分は28,336画素中520画素。証拠は `candidate-dls-{legacy,direct}/` と `dls-pixels.txt`。[DLS試聴先の先行受入](macos-reskia-dls-conditions-2026-11-29.md)

## 範囲WAVと描画経路

`S3 Study.pro` のHostでCommand＋Option＋Eを押し、開始0のまま終了を3072から1536 tickへ変更した。Escで取り消し、開き直すと初期の範囲を保持した。再度1536 tickに変更し、Choose FileでmacOSの保存パネルを開いて作業フォルダーへ確定した。両方式のWAVは48 kHz、ステレオ16-bit、48,000フレームで全バイト一致した。

同じ候補の実機Core Audioを別に測定した。Hostを先頭から再生すると両方式でDLS 15,719フレームとWave 4,800フレームを記録し、レンダー期限超過と外部コールバック欠落は各0件だった。Projectと入力素材は両方式で一致した。証拠は `candidate-export-{legacy,direct}/` と `export-verified.json`。[範囲書き出しの先行受入](macos-reskia-progress-bars-2026-11-29.md#範囲wavの進捗と取消し)

Bookmark、DLS試聴先、範囲WAVの3試行で、入力欄の `Text editor content` がReskiaのAppKitバッキングへの描画として記録された。観測した経路で暗黙のJUCE描画・合成は0件だった。部品だけReskiaを選んだ比較のBookmarkでは、同じ入力欄をReskiaで描いた後にJUCEで合成する経路を記録した。証拠は各試行の `runtime.log` と `candidate-bookmark-hybrid/`。

## StylePlayerの専用入力欄

StylePlayerが独自に持つSegment Name、Length、Seed、Motif Start Measureの4欄にも同じReskia文字描画を接続した。`StylePlayer Proof.pro` の別コピーを開き、Segment Nameを `ClassicStyle`、Seedを12345、Motif Start Measureを3に変更した。Lengthが0のときのComposeでは同じエラーが表示され、4へ修正するとプレビューを開始・停止できた。Motif Start MeasureはCommand＋Aで選択し、AXの選択値3を両方式で確認した。Cancelで閉じるとProjectと素材は入力ハッシュを保持した。[専用入力欄の実装](../../apps/desktop/src/editors/StylePlayerDialog.cpp#L99) · [StylePlayerの先行受入](macos-reskia-styleplayer-plugins-2026-11-29.md#styleplayer)

両方式のAXの矩形と値は、入力中・エラー時・修正後で一致した。Segment Name欄の40,128画素中983画素に差があった。実機Core Audioは48 kHz。試聴を止めるまでの非ゼロフレームは77,779／79,827、ピークは両方式で0.0213387、レンダー期限超過と外部コールバック欠落は各0件だった。比較画像、入力、ログは `style-candidate-style-{legacy,direct}/preview/`、集計は `style-pixels.txt` と `style-preview-verified.json`。

この変更を含む両構成のarm64 ReleaseでCTestは各159件成功。展開した署名済みZIPのSHA-256は `f7c16be42e70ac1aced9d41808e83c2c49159279a0d82a90d3d8af781267c2d8`、実行ファイルは `1bb814ac56dfffb58f9bf11e1a1ab5ea1303374f50254b9b542e31d215b58ad7`。Reskiaの通常試行でAppKitバッキングへの `Text editor content` を記録し、観測した暗黙のJUCE描画・合成は0件だった。

同じ最新候補のAppKit描画面を一度だけ失敗させた試行では、JUCEへの切替を1件記録し、同一の起動でReskiaへ復帰した。復帰後のAdd Bookmarkで `Classic Bookmark` を確定し、Undo／Redoと保存を行い、別プロセスで呼び出して4枠とCue Aを確認した。共通入力欄がReskiaからAppKitバッキングへ描画されたことも実行ログで確認した。証拠は `recovery-bookmark-direct/{edit,reopened}/`。

同じ最新候補でBandの2件とS1、S2、S3、S4の埋め込み・外部、S5、S6の範囲WAVを両方式で再出力した。全18本は前回の基準と全バイト一致し、入力ハッシュも保持した。証拠は `integrated-audio/comparison.json`。[前回の範囲WAV](macos-reskia-file-properties-2026-11-29.md#展開候補と描画経路)

次の検証用に、最新候補の `Count Study.pro` でTempo Modifierを右クリックした。Alternate Tempoの初期値100%、115%の入力、Esc後の再表示で100%を確認し、Projectと子文書の入力ハッシュを保持した。入力欄は `(637,425,60,18)` pt。本文と枠の描画は既存の受入を引き継ぎ、文字・選択・キャレットの出力経路と再生への反映を続けて確認する。証拠は `style-candidate-tempo-direct/edit/`。[Transport Optionsの先行受入](macos-reskia-transport-options-2026-11-29.md)
