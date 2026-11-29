# 展開候補でのScript DesignerとAudioPathの編集・再生

署名済みarm64展開候補の実行ファイルSHA-256は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。同じ候補の通常・Reskia Release各159件のCTestと、描画面の強制失敗からの復帰を引き継いだ。英語1280 pt・2倍のAppKit窓を使い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。画像・ログ・手順のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-script-integration.2vL4lW/`。[候補の構築と復帰試験](macos-reskia-auxiliary-integration-2026-11-29.md#secondaryの枠数入力と12枠の操作)

## 変数・構文診断・保存

`Script Audition Proof.pro` の入力SHA-256は `ead1ed65c105f12e4eb2d5e29aade2860f3e138e7bc7bfd432c50f5cc368f7e1`。別々のコピーで `Scene Controller.spp` を開き、InitializeでCountを7にした。Set Script Variableで31を確定し、47への変更は取り消した。LogEarlyを呼び出すとCountは32になり、Message Windowに `Track early 32` が表示された。Command＋Wで閉じるとフォーカスは両方式ともScript Routinesへ戻った。

Sourceの3行目を `Count =` にするとルーチン一覧が空になり、Initializeは無効になった。Message Windowで `Line 3: Expected an expression` を確認した。3行目を `Count = 11` に修正すると一覧が復帰し、Undoで構文エラー、Redoで修正済みの状態に戻った。修正直後とRedo後のSPPは両方式で全バイト一致し、SHA-256は `4d65973c2e9261483608a573d02d0bc265e146f35304405dc12b4b4c4812dc79`。別プロセスでSourceと初期値11、LogEarlyの通知 `Track early 12` を復元し、Clearで診断を消去した。

変数入力欄の24,640画素では文字の周辺78画素に差があった。診断行の57,552画素では文字の周辺4,326画素に差があり、行末の背景9,680画素は一致した。両方式のダイアログと診断行のAX出力は一致した。通常ログで変数表、ルーチン行、Sourceのテキスト、変数ダイアログ、独立したMessage Windowの背景・ラベル・行のReskiaからAppKitへの出力を確認した。証拠は `script-{reskia,juce}/{edit,reopened}/` と `pixels/*.json`。再試験の入口は `run-case.zsh reskia edit`、続いて `reopened`。旧方式は `juce` を指定する。[Script Designerの先行受入](macos-reskia-script-designer-2026-11-29.md)

## SourceとMessage Windowのスクロール

別コピーのSource末尾に25行のコメントを追加した。Command＋↑／↓で先頭・末尾を往復し、複数行を選択すると両方式で取得した1,425バイトが一致した。さらに折り返さない長いコメントを入力し、Command＋←で行頭、Command＋→で行末へ移動すると表示が追従した。長い行の選択は両方式で341バイト一致した。水平バーを含む比較領域40,000画素の差は最大6階調だった。編集は破棄し、Projectと素材の全ハッシュを維持した。証拠は `script-{reskia,juce}-scroll/edit/` と `scroll.zsh`。

もう一つのコピーでLogEarlyを26回呼び出し、Countが33になったことを確認した。Message Windowのリスト内でホイールを回し、先頭の `Track early 8` と末尾の `Track early 33` を表示した。両端とClear後のAX出力は両方式で一致し、縦バーの比較領域7,360画素で最大6階調の差があった。Command＋WでScript Routinesにフォーカスが戻り、Projectと素材の全ハッシュを維持した。証拠は `script-{reskia,juce}-messages/edit/` と `messages-scroll-verified.zsh`。

## 実機再生と範囲WAV

修正・保存後の通常のPlay From Startで、48 kHzの実機Core Audioは両方式ともDLS 36,000フレームを生成した。Script Trackの384・576・768 tickの3件を順に照合した。576 tickは素材で意図した欠落aliasのエラーで、最後は `Track verified 12`。Script・ルーティング・外部コールバックの欠落とレンダー期限超過は各0件、自然終了後のピークは0だった。

欠落イベントより前の0〜512 tickを別起動でオフライン出力した。両方式のWAVは48 kHz・16-bitステレオ・16,000フレームで、信号を含み全バイト一致した。SHA-256は `1c72befdc77d08857b74d0e57fefd38846cbeb85362e105547f6bfbbb40f89f8`。独立検査で保存SPPの差分がSource内のCount初期値だけに収まり、入力の子文書を維持していたことも確認した。証拠は `script-{reskia,juce}/offline/`、`verified.json` と `verify.py`。

## AudioPathの効果とドラッグ

`Path Designer Proof.pro` の入力SHA-256は `6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69`。別々のコピーで `Path Study.aup` を開いた。Buffer 1のBus一覧でReverb Sendを選んでもAddが無効であること、効果挿入のAECはOKが無効で、PaletteのWavesReverbから開くと有効になることを確認した。いずれも取り消した。Sendの−300への仮変更を取り消すと−600に戻った。宛先4を維持して−900を適用し、Effects ListのSendをFirst Takeの後ろへドラッグした。Undo／Redoを各段階で保存した。Assign to Primaryで組み込み、Segmentも保存した。別起動後の宛先と減衰値、効果順を両方式で照合した。

Bus一覧、効果挿入、Send入力と保存後のAX出力は両方式で一致した。Send入力欄の24,640画素では数字の周辺397画素に差があった。Effects Listの像はReskiaで一時画像を作って子文書のAppKitバッキングで提示し、ドロップ後のフェードもAppKitバッキングへ出力された。通常ログで表の行と効果セル、Palette、分割線、Bus一覧、挿入ダイアログのReskiaによる出力を確認した。証拠は `audiopath-next/audiopath-{reskia,juce}/{edit,reopened}/` と `audiopath-next/run-case.zsh`。

別コピーでPaletteのWavesReverbをEffects Listの上へ運び、Escで取り消した。保持中の独立した像は両方式で `(874,205,237,21)` pt。全体19,908画素には文字とその重なりの範囲に1,747画素の差があり、文字のない領域5,460画素は一致した。取り消し後に保存したAUPと他の子文書は入力と全バイト一致し、Projectの差分は子文書の更新時刻だった。Reskiaの独立窓と、取消し後にPaletteへ戻る像のAppKitバッキングを通常ログで確認した。証拠は `audiopath-next/audiopath-{reskia,juce}-cancel/edit/` と `audiopath-next/palette-cancel.zsh`。

## AudioPathの保存と音声

独立RIFF読取で、保存したAudioPathとSegmentは両方式でそれぞれ全バイト一致し、組み込みAudioPathも保存したAUPと一致した。変更した効果の順序と減衰以外のBuffer、PChannelルート、TrackとDLS素材を維持した。48 kHzの実機Core Audioでは保存後と別起動後の全4実行でDLS 72,000フレームを生成し、2秒で自然終了した。終了後のピーク、レンダー期限超過・外部コールバック欠落とルーティング欠落は0だった。

0〜3,072 tickを別起動でオフライン出力した。48 kHz・16-bitステレオ・96,000フレームの各WAVは全バイト一致し、SHA-256は `f853eea09449a9cf7f789d6b506bfdbad5a39fe92cc50288a711b330def08ae0`。左右のサンプルをDLS PCMと−9 dBのSendから独立に算出した結果との最大誤差は0だった。証拠は `audiopath-next/audiopath-{reskia,juce}/offline/`、`audiopath-next/verified.json` と `audiopath-next/verify.py`。[AudioPathの先行受入](macos-reskia-audiopath-2026-11-29.md)

## Style Designerの初期表示

同じ候補で `Style Designer Study.pro` を開いた。入力SHA-256は `7f7735bb09569e1bf9aec6b373c615599fc91c233fd85a81f7b741f5d74dad4b`。Style SettingsのTempoは112.000 BPMで、両方式の設定画面のAX出力が一致した。通常ログで一覧・範囲とフラグ・Chord Rhythmセル、Tempo欄と設定フォームのAppKitへの出力を確認した。両方式でProjectと素材のハッシュを維持した。証拠は `style-next/style-{reskia,juce}/baseline/` と `style-next/style-baseline.zsh`。編集、履歴、保存と試聴は次の試験に引き継ぐ。[Style Designerの先行受入](macos-reskia-style-designer-2026-11-29.md)

## 候補別の通常描画

先行試験と合わせた48実行で描画名144種類を確認した。この範囲の通常時に観測した暗黙のJUCE描画・合成は0件だった。個々のログと描画先は `covered-routes.json` と `coverage.py`。アプリのソースに変更は加えていない。
