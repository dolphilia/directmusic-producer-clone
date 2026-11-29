# 縦Timelineと日本語入力の展開候補での統合試験

署名済みarm64展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` を使用した。同じ候補の両Release構成のCTest各159件、描画面の強制失敗と復旧は先行結果を引き継いだ。両方式でAppKit窓を用い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。[候補の構築と復旧](macos-reskia-auxiliary-integration-2026-11-29.md) · [前回の横Timeline試験](macos-reskia-tempo-meter-integration-2026-11-30.md)

## Music Timeループと鍵盤追従

英語1280 pt・Retina 2倍で `Vertical Integration.pro` を開いた。ProjectのSHA-256は `44fbbd02c3e0c9da78a108816b5e84401a44c4c09a8278740fea28904383e07b`、親SGPは `53026e01d96981ea223283761fb2f72033f8b8a7c2fe2b176eee131f768ec015`。縦表示でZoom Outを3回実行し、1拍あたり31.232 ptにした。ルーラーをMusic→Clock→Musicと切り替えた。保存した3,072〜12,288 tickの境界はどちらのルーラーでも両方式の画像の縦480〜1,231物理pxにあり、青色1,620画素と上下の端点が一致した。

鍵盤追従で再生し、ホイール24回、ズーム14回の入力を画面で照合した。以下は候補を固定し、各方式1試行のp95をmsで示す。入力から最初の画面変化までと、対応するCanvas描画の終了から画面変化までの値は、ScreenCaptureKitの採取周期とサンプルの対応づけの影響を受ける。

| 操作・方式 | Canvas描画 | 入力→画面変化 | Canvas終了→画面変化 |
| --- | ---: | ---: | ---: |
| スクロール JUCE | 0.72 | 29.87 | 24.99 |
| スクロール Reskia | 10.56 | 45.48 | 31.23 |
| ズーム JUCE | 0.67 | 44.61 | 24.97 |
| ズーム Reskia | 10.66 | 49.44 | 18.72 |

両方式で全入力に対応する画面更新を観測した。1回ループして24,576 tick・23.143秒で自然終了し、48 kHzの実機Core AudioでWaveが24,000フレーム、ピークが0.0431356だった。外部コールバックの欠落・期限超過・ルーティング欠落は各0件。試験前後で素材のSHA-256は一致した。Reskia側のCanvas描画時間は先行候補の値と同程度だった。[縦表示の先行計時](macos-reskia-vertical-backing-2026-11-29.md#鍵盤追従でのスクロールとズーム)

同じ素材の0〜24,576 tickをCLIから1パスで書き出した。48 kHz・16-bitステレオの822,857フレームは両方式と先行候補で全バイト一致し、SHA-256は `667082f35c090e352865abeb1eb40c334c44fe98e749ea31a78f3a70c1ddac5b` だった。

## Page TurnとClock Timeループ

同じ素材の別コピーで再生表示をPage Turnへ切り替えた。保持した表示範囲内で赤い位置線が2物理px幅で移動し、Stop Immediately後は画面から消えた。再生開始時の全域描画の後、Reskiaでは1,263 pt幅・6〜9 pt高の再描画71回、JUCEでは1,261 pt幅・4〜7 pt高の再描画73回だった。

別の `Transport Proof.sgp` はSHA-256 `65f9797753a5f19ca64aa4896bbdae7cdcfdf4372d82a2f48719d4be12f88aef`。Zoom Out 1回のClockルーラーでは青い境界が縦514〜895物理px、880画素で揃った。Page Turnで5秒から3秒へ1回折り返し、自然終了時の演奏経過7.000秒、演奏Offset 5.000秒を両方式で記録した。停止後の画面は編集位置に戻り、両方式とも画面のElapsedは7.000、Offsetは0.000だった。自然終了の直後に読んだ旧方式の監視ファイルには更新直前の表示値も残っていた。AXと後続の監視値で表示更新を照合した。音声の欠落と停止後ピークは0、入力のハッシュは一致した。通常ログで縦TimelineとPage TurnのメニューのReskiaからAppKitへの出力を確認した。[先行のClock Time比較](macos-reskia-vertical-backing-2026-11-29.md#clock-timeで保存したループ)

## Treeの改名と日本語IME

日本語900 pt・Retina 2倍で `Windows Focus Baseline.pro` の `DenseStrips.sgp` を選び、F2で改名を開始した。IMEで `nihongo` とSpaceを入力した。両方式で改名欄 `(126,215,92,16)` pt、変換中の「にほんご」の範囲 `(128,215,48,12)` pt、macOSが描く候補一覧 `(112,231,244,280)` ptが一致した。Escで仮入力を戻して改名を取り消し、Treeのフォーカスと元のSGPを保持した。再変換を確定し、Copy／Pasteで「日本語日本語」にして改名を確定した。Treeにフォーカスが戻り、Undo／Redoで改名が変わらない既存の動作を確認した。

保存したSGPは両方式・先行結果でSHA-256 `57b2439758c581053b821598d6191959e0f0d5f26c1b5d010bd19c479dfeb823` と一致した。変更はRIFFの `UNAM` とProject側の参照表示名・サイズ・時刻に限られた。別起動でTree行と子窓タイトルに「日本語日本語」が戻った。Reskia側の通常ログにインライン文字入力のAppKitへの出力があり、候補一覧は画面採取とウィンドウ矩形で照合した。試験後は各方式で元の入力ソースとクリップボードを復元した。[TreeとIMEの先行試験](macos-reskia-tree-help-input-icons-2026-11-29.md#project-treeの改名)

## Script SourceのIMEと文書履歴

`Script Audition Proof.pro` の `Scene Controller.spp` に長いコメントを入力し、行末と行頭へ移動した。行頭のキャレット直前の文字の矩形 `(245,733,7,13)` と、行末に戻ったときの矩形 `(871,746,7,13)` ptは両方式で一致した。末尾の文字をコピー・貼り付けし、次にIMEで「にほんご」を入力した。変換中の範囲 `(825,746,53,13)` とmacOS候補一覧 `(855,460,244,280)` ptは両方式で一致した。Escの後にUndoして最後の確定済み編集へ戻り、変換中の文字が文書履歴に入っていないことを保存値で確認した。

再変換の「日本語」をReturnで確定し、UndoとSource右クリックメニューのRedo、保存・別起動を照合した。確定後のSPPは両方式・先行結果でSHA-256 `bdc1d52366586fce22c783b40565c324671c488c4e5868ebde1240a454bd4c48` と一致した。RIFFの `scsr` 以外は入力を保持した。変換中・選択中・スクロール中のSourceと右クリックメニューはReskiaからAppKitへ描画された。試験では入力ソースとクリップボードを復元した。別起動したProjectの通常再生では48 kHzの実機Core Audioで両方式ともDLS 36,000フレーム、Script呼び出し3件、素材に含む欠落別名のエラー1件、`Track verified 8` を確認した。レンダー期限超過・コールバック欠落・ルーティング欠落は0件だった。別に書き出した0〜512 tickのWAVは両方式・先行結果でSHA-256 `1c72befdc77d08857b74d0e57fefd38846cbeb85362e105547f6bfbbb40f89f8` と一致した。[Script Sourceの先行試験](macos-reskia-script-ime-2026-11-29.md)

## File PropertiesとContainer参照の読み取り専用欄

同じ候補の英語1280 pt・2倍で `Meter Study.pro` の `Meter Sequence.sgp` を選び、F11で浮動File Propertiesを開いた。Designで絶対パスを選択してコピーした。Deleteと文字入力の後もコピーした文字列、表示サイズと更新日時は変わらなかった。Runtimeでは `../RuntimeFiles/Meter Sequence.sgt` をコピーでき、ファイル未生成の日時とサイズは `<Unknown>` だった。Designへ戻したときも両方式で同じパスとAX矩形を得た。

`Container ToolGraph Proof.pro` の参照で `Alias Arrangement.sgp` のDesignパス、Runtimeの `Reference Runtime`、Cacheの未選択Keep cachedを確認した。参照一覧をクリックすると両方式とも `AXOutline Container objects` にフォーカスが戻った。確認したFile PropertiesとContainer参照の各タブ・入力欄は両方式で同じAX値・矩形になった。Reskia側で文書行とタブ、パス欄がAppKitへ出力された。両ケースで入力ハッシュを保持し、採取に使ったクリップボードを復元した。[読み取り専用パスの先行試験](macos-reskia-file-properties-2026-11-29.md)

## Edit GUIDの取消し・確定・参照更新

`Identity Proof.pro` のTargetでF11、Info、Edit GUIDを開いた。読み取り専用欄の選択値、生成前の無効なOK、生成後の有効なOKを両方式で確認した。Escで取消して開き直すと元の値と無効状態が復元した。初回の取消しでは全入力ハッシュを維持した。両方式で再生成して確定・保存し、Undo後に元のSGP、Cue、Containerへ戻った。Redoと別起動では更新したGUIDをTargetと関連する参照で保持した。各方式で新しく生成したGUIDを元の値へ戻して比較すると、3文書は入力と全バイト一致した。Projectの参照更新と、識別子が異なる埋め込みコピーの保持もRIFFで確認した。入力 `Target.sgp` のSHA-256は `8dc8fc4901ad11ee2dbe7e26375e24f3315652b1d33d17c3616797122604f277`。通常トレースで読み取り専用欄とアラートのAppKitへの出力を記録した。

別起動してCueを通常再生すると、48 kHzの実機Core Audioで両方式とも3,097 tickの観測時点で発音し、SegmentRef起動1件、起動・外部コールバック・音声処理期限の欠落は0件だった。変更前後の0〜4,608 tickを書き出した4本の48 kHz・16-bitステレオWAVは144,000フレーム、SHA-256 `af3cf3e2d5ee61b752d7cd1706dceab1a5450fcfa52f8e32f5d91463db7c53b0` で一致した。[Edit GUIDの先行受入](macos-reskia-pattern-part-input-2026-11-29.md#edit-guidの表示と取消し)

## 再実行と残件

証拠の基点は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-band-integration.33mKgR/band-narrow-next/wave-controls-next/`。各ケースの `materials.sha256`、`app.path` または `candidate.app.path` を照合する。縦Timelineは `vertical-next/` で `zsh run.zsh` と `zsh offline.zsh` を実行する。区間別の計時は `timing.json`。`page-pixels.swift`、`clock-boundaries.swift`、`music-boundaries.swift` が位置線と境界の座標を集計する。Treeは `tree-ime-next/` で `zsh tree.zsh direct edit current` と同じ形式で、方式を `direct`／`legacy`、段階を `edit`／`reopened` として実行する。Scriptは `script-ime-next/` で `zsh input-check.zsh "$PWD" history direct edit` と同じ形式で両方式・段階を実行し、音声は `zsh playback.zsh "$PWD" history` で比較する。

File Propertiesは `file-details-next/` で `zsh file-properties.zsh direct current` と `zsh container-file-properties.zsh direct` を実行し、旧方式では `legacy` に切り替える。Edit GUIDは `guid-next/` で `zsh guid.zsh direct candidate edit` と同じ形式で両方式の `edit`、`apply`、`reopened`、`playing` を順に実行する。`python3 verify.py <証拠基点のguid-next>` はリポジトリルートから実行してGUIDと文書を照合する。`python3 wav.py` で各範囲WAVを比較する。

今回のReskia側の通常14実行を加え、同じ候補の累計123実行で描画名206種類を観測した。`vertical-next/covered-routes.json` の範囲で暗黙のJUCE描画・合成は0件だった。試験機に接続された物理画面はEV2785の1台。倍率の異なる2台の間でメイン窓・浮動Properties・Helpを移動する試験を引き継ぐ。横・縦Timelineの画面更新差と残る画面状態も統合受入に残るため、既定切替は保留した。[移行計画と次の操作](../plans/macos-reskia-remaining-rendering-plan.md#進捗) · [残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
