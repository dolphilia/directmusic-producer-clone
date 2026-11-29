# 浮動Properties・日本語Help・DLS Waveの展開候補での統合試験

2026-11-30。署名済みarm64展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` を使用した。各比較でAppKit窓を使い、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS` を両方式で切り替えた。製品のソース差分と候補は前回から同じため、通常構成とReskia構成のCTest各159件、強制失敗・復旧試験の結果を引き継いだ。[候補のビルドと失敗復旧](macos-reskia-auxiliary-integration-2026-11-29.md) · [前回の統合試験](macos-reskia-vertical-ime-integration-2026-11-30.md)

## 浮動Segment Propertiesの開始時刻と名前

日本語、メイン窓900 ptで `Start Length Proof.pro` のSegment1を開いた。Start Barの選択とキャレット、TabでのBeatへの移動を撮影し、Beatに2を入力してEscで1に戻した。Barを2から3にしてReturnで確定し、Undoで2、Redoで3に戻ることを両方式で確認した。別起動でもBar 3、Beat 1を表示した。保存した `Segment1.sgp` は両方式で `029db4da94e8658a5b53f44826a7c738981433ddfd6ff0d3f40db25955c8fbe3` に一致した。元のSGPは `65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32`。

同じ条件で `Capture Notes.sgp` の名前欄を開き、Shift選択のコピー、変換候補の表示、Escでの取消し、Returnでの「日本語」の確定と保存を比較した。両方式でネイティブの候補窓は `549,242,244,280` pt、別起動時の名前欄は `560,221,171,24` ptだった。保存したSGPは両方式で `6ded779aa73db68f8ec44fcb4220341d326a047b56b7b052f3b26fc42c276c24` に一致した。元のSGPは `be602a8e33c58fd70a12b9d8221a8e984fabeebc3cd65983109c8cd115ab6fe2`。単体SGPの別起動を終了する際、試験用の `Project1` の保存確認は「いいえ」で閉じた。Reskia側ではページ、グループ枠、タブと入力内容をAppKitバッキングで観測した。

証拠は `properties-input-next/`。試験前の `materials.sha256`、各方式の `edit/{selected,caret,tab,cancelled,saved}.png` と `reopened/initial.ax.txt`（開始時刻）、`edit/os-candidates.png` と `reopened/reopened.ax.txt`（名前）、各実行の `final.sha256` と `runtime.log` を参照する。作業コピーを初期状態から用意し、`run.zsh props|ime juce|reskia edit`、続いて同じ方式で `reopened` を実行する。名前の試験は終了時に入力ソースをABCへ戻した。

## オフラインHelpの日本語入力

日本語Helpを開き、索引の「セグメント」、検索の「発音」で日本語IMEの候補、Esc、Returnを照合した。索引でコピーした「セグメント」を検索へ貼り付け、記事を開き、Helpを閉じて元の文書へ戻った。索引の変換範囲は `330,277,70,14` pt、検索は `330,277,28,14` ptで両方式が一致した。macOSの候補窓の位置と寸法も、索引・検索それぞれで一致した。Help本文・索引行・検索結果と入力内容のAppKitバッキングへの出力を確認した。プロジェクト素材のSHA-256は各方式で試験前後に一致した。

証拠は `help-ime-next/`。作業コピーを用意し、`help.zsh direct <試行名>` と `help.zsh legacy <試行名>` を順に実行する。今回の試行名は `current`。`materials.sha256`、各方式の `help/{index,search}-marked.candidates.png`、同 `*.caret.txt`、`search-pasted.ax.txt`、`article.png`、`main-restored.windows.json` と `runtime.log` を参照する。終了時に入力ソースとクリップボードを試験前の内容へ戻した。

## DLS WaveのEdit GUIDと再演奏

`S3 Study.pro` のTreeで `S3 Collection` のWave `330Hz` を開き、PropertiesのInfoからEdit GUIDを表示した。現在値の表示、生成前の無効なOK、生成後のOK、Escでの取消し、OKでの確定を比較した。保存、Undo／Redo、別起動後にInfoで同じ新GUIDを確認した。元の `S3 Collection.dlp`（`ee1e6cc4be192ff71fc58301d8bc4a27aa5fd2dd342757016d37202f41c3637f`）からの変化は、両方式ともRIFF内の最初のWaveのオフセット96,714からの16バイトだけだった。生成値は実行ごとに異なり、各方式のUndoでは元のDLPにバイト単位で復元した。

別起動でHostを再生し、実機Core Audioの48 kHzコールバックを採取した。950 tick時点で両方式ともDLS発音15,719フレーム、音声レンダー期限超過0件、外部コールバック欠落0件だった。オフラインの0〜3,072 tickは変更前後×両方式の48 kHz WAV 4本が各96,000フレームで、SHA-256はすべて `a5ef9181803b52082e9f411d4759f5d40fa54911419987ae2b9f9f7793b48724`。実音の録音・聴取は未実施。

証拠は `dls-wave-guid-next/`。各方式の `apply/{original,pending,restored}.png`、RIFF比較の `comparison.json`、別起動時の `reopened/original.txt`、`playing/dls-callback.json`、`wav.driver.log` を参照する。試験は別の作業コピーで `accept.zsh direct|legacy candidate apply`、続いて `reopened`、`play.zsh direct|legacy candidate playing` の順。保存値は `verify.py`、WAVは `wav.py` で照合した。

## 配布候補の展開と残件

証拠の基点は外部ディスクの `scratch/reskia-band-integration.33mKgR/band-narrow-next/wave-controls-next/`。同じ `secondary.zip` を `release-audit/fresh/` へ再展開した。アーカイブのSHA-256は `bd990008e3c7c1e287e515d0450f7106ed53ca0aaddd6e7ec66a3f5beca88028`。深い署名検証、arm64、実行ファイルとReskia動的ライブラリが試験に使用した既存の展開コピーと一致することを確認した。`release-audit/{archive-check.txt,architectures.txt,fresh.sha256,accepted.app.path}` に記録した。今回の通常操作は既存の展開コピーで実行し、新しいコピーは署名・ハッシュの照合に用いた。

今回の通常8実行を加え、同じ候補で累計131実行、描画名206種類を観測した。`release-audit/covered-routes.json` の範囲に、通常時の暗黙のJUCE描画・合成は0件だった。全台帳行の表示状態への対応づけ、Timelineの画面更新差、倍率の異なる物理画面間での移動が残るため、既定切替は保留する。[進捗と再開地点](../plans/macos-reskia-remaining-rendering-plan.md#進捗) · [残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
