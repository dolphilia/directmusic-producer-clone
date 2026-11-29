# Wave Tools・Wave Track・Pattern入力と横Timelineの統合試験

署名済みarm64展開候補の実行ファイルSHA-256 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` を照合した。同じ候補の通常・ReskiaのRelease CTest各159件、強制失敗と復旧は先行結果を引き継いだ。今回の比較は英語1280 pt・Retina 2倍。両方式でAppKit窓を使い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。[候補の構築・CTest・強制失敗](macos-reskia-auxiliary-integration-2026-11-29.md) · [前回の展開候補の試験](macos-reskia-band-narrow-integration-2026-11-30.md)

## Wave ToolsのSample／LoopとPCM Edit

`BandProject.pro` のProject TreeからStereoを開き、波形の右クリックでWave Toolsを表示した。Sample／LoopでFine tuneを0から7、PCM EditでPCM volumeを100から85へ仮入力した。Cmd+Aで選択された文字、入力欄のAX値と矩形、Escで元の値へ復帰したことが両方式で一致した。5ファイルのハッシュは試行の前後で一致した。Reskia側の通常トレースで、メニューの背景と項目、波形、Wave sample and PCM fieldsのAppKitバッキングへの出力を確認した。22,080画素の選択欄ではFine tuneで68画素、PCM volumeで186画素に差があった。確認したクリック範囲とキー操作は一致した。[Wave文書の先行受入](macos-reskia-wave-input-2026-11-29.md#wave文書のsampleloopとpcm-edit)

## Wave Trackのタブ、LockとVariation Mode

同じ素材の別コピーでWave Track 5を開き、PChannel、Volume、Variations、Lockの4欄を仮入力した。Lockの選択とキャレットを採取し、Escで4欄を復元した。Lock 12とPersist SelectionをApplyで確定した。Wave Track 6ではメニューからRandom Rowを選び、Lock 12をReturnで確定した。Undo／Redoごとに保存し、別起動後にTrack 5のSequentialとPersist、Track 6のRandom Row、両TrackのLock 12を確認した。通常トレースでは標準タブの影、PChannel・Volume・Variations・Lock、ポップアップがReskiaからAppKitへ出力された。標準タブを含む47,840画素のうち8,135画素、Lock選択を含む30,624画素のうち155画素に差があった。比較したタブと入力欄の矩形は一致した。

`Band Host.sgp` の入力SHA-256は `a78adcd232c2986e73532116ea025442aaed7421a9421fe3b3b0f5b4d4ff33dc`。Track 5のみの変更は `4f89adc9e8614eea03ca6dee58e93013a1f5375b501565b91fab8974382f390b`、Track 5／6の変更後は `42349f5de639961348b9e872b23502f748b4685aa49424bb447d4be769332c5c` で両方式が一致した。RIFFを独立に読み取り、Track 5の持続フラグとLock、Track 6のLockとModeだけが変化すること、Undo／Redoで保存値が順に復元されることを確認した。別起動でも同じSGPを維持した。[入力と自動Variationの先行受入](macos-reskia-wave-input-2026-11-29.md#wave-trackの操作と画面)

実機Core Audioで、通常のPlay From Startと停止を同じ起動中に2回、別起動後に1回実行した。再生中に採取したブロックのピークは、最初の再生と別起動後が0.18265〜0.18332、2回目が0.35352〜0.35484で、保存済みのVariation 1／2参照PCMのピークにそれぞれ対応した。両方式の全試行で停止後のピーク、外部コールバックの欠落、期限超過、ルーティング欠落は0だった。別起動後の保存コピーから0〜6,144 tickを書き出した48 kHz・16-bitステレオWAVは192,000フレームで、両方式が参照Variation 1のSHA-256 `91971427c5ecf702937a8283cf7179abcf035e863624910543a91853c6b036fb` と一致した。初回の書き出しは操作スクリプトが保存パネルを特定できず採取を中止した。範囲WAVは保存コピーからCLIで改めて採取した。[先行のVariation別参照とCore Audio](macos-reskia-wave-input-2026-11-29.md#auto選択の試聴と書き出し)

## PatternのPChannel入力とPartリンク

`FarmGameProject.pro` の `SSBird.sgp` でAdd New Part Displayを開いた。初期選択13から上下キーで14へ進み、既存の12ではDisplay Existing PartRefが有効、範囲外の0ではCreate New Partが無効になった。13に戻し、Link To Existing Partの候補行を上下キーで移動してEscで閉じた。入力の全ファイルを保持した。再度開いて先頭のPChannel 11をReturnで確定すると、親の次候補は14へ進んだ。選択、キャレット、無効状態、子窓からの復帰、別起動後の既存参照のAX値と矩形は両方式で一致した。Reskia側で専用PChannel入力、候補行、一覧枠とフォーカスのAppKitへの出力を記録した。[対象ダイアログの先行受入](macos-reskia-pattern-part-input-2026-11-29.md#add-new-part-displayとlink-to-existing-part)

保存後の `SSBird.sgp` は両方式・先行候補でSHA-256 `b260489dec6d61424cb658ee5169e02705a6a76fe9be5e183caf98e8f4ac750b` と一致した。Undo後は入力の `904c08f674b4b76c0e181042111149b91ed752a9ef2c089572630fdb6b1cf700`、Redo後は保存後のハッシュ、別起動も同じ保存値を確認した。別起動の通常操作で48 kHzの実機Core Audioが発音し、各方式で外部コールバック欠落、期限超過、ルーティング欠落は0件だった。リンク前後の0〜4,608 tickを書き出した48 kHzのWAV 4本は172,800フレーム、SHA-256 `79604367f8ad9544c55b12e21e98a13e6d0669fcd3bf3a749d490fef3e03010f` で全バイト一致した。

## 横Timelineの再生・スクロール・ズーム

候補 `816576df…` の `Event Track Study.pro` で再生しながら、水平スクロール16回とZoom In／Out計12回を両方式で各2試行した。英語1280 pt・Retina 2倍、同じ窓・素材・入力間隔を使用した。ScreenCaptureKitのウィンドウ画像で入力後の変化を検出し、アプリの診断ログでCanvasの描画時間を計測した。表は試行ごとのp95（ms）。[同じ手順での先行計測](macos-reskia-timeline-paint-cost-2026-11-29.md#展開した配布候補での入力と画面更新)

| 方式 | スクロールの画面更新 | ズームの画面更新 | Canvas描画 |
| --- | ---: | ---: | ---: |
| JUCE 1回目 | 41.74 | 37.12 | 1.05 |
| Reskia 1回目 | 58.21 | 68.19 | 5.36 |
| Reskia 2回目 | 79.07 | 76.99 | 5.33 |
| JUCE 2回目 | 50.17 | 49.26 | 1.06 |

全4試行で各28入力が画面に反映され、11,520 tick・7.5秒で自然終了した。音声処理の期限超過、外部コールバック欠落、ルーティング欠落は各0件で、試行前後の素材ハッシュも一致した。ReskiaのCanvas描画p95は先行候補の5.25〜5.38 msと同程度だった。入力から画面更新までのp95には方式差と試行間のばらつきがあった。Reskia側では描画ログで位置線がAppKitバッキングへ出力され、同期したフレームのうち各208回は幅80物理px以下、各42回は幅2,400物理px以上だった。

描画時間のログを切り、ScreenCaptureKitの画面更新だけを別に各2試行で計測した。スクロールのp95はReskia 75.05／76.26 ms、JUCE 56.13／60.74 ms。ズームはReskia 69.47／58.22 ms、JUCE 49.98／40.50 msだった。描画時間ログを切った条件でも両操作に方式差が残った。全4試行で各28入力の反映、自然終了、音声の欠落0件を再確認した。

## 横ルーラーの切替と罫線

英語1280 pt・2倍で `Meter Study.pro` の `Meter Boundary` を開き、小節のみ、両段、秒のみ、両段の順に切り替えた。4/4から6/8へ移る境界を越えてクリックすると両方式とも9,568 tick、Offset `00:00:06.276` だった。境界をまたぐドラッグと拡大・縮小の後、編集位置は7,296 tick、始点は0→1,459→0 tick、倍率は0.375→0.46875→0.375で一致した。小節のみ、両段、拡大、縮小復帰の各画像で、測定範囲の横罫線の30物理画素行が同じ位置にあった。Reskia側の通常トレースでルーラー・アイコン・罫線のAppKitへの出力を確認した。再生と停止で音声の欠落と停止後ピークは0、入力SGPの `73a744aba9c5b72bd1b87455b0a29016a85aeaf8038af72ff35d8b4e0390b15b` を含む4ファイルは試験の前後で一致した。[ルーラーと罫線の先行受入](macos-reskia-timeline-ruler-2026-11-29.md)

## 再実行と残件

証拠とスクリプトは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-band-integration.33mKgR/band-narrow-next/wave-controls-next/`。`materials.sha256` に素材5ファイル、`candidate.app.path` に起動した候補を記録した。新しい作業コピーで `zsh wave-doc.zsh direct candidate edit` と `legacy candidate edit` を実行し、Wave Trackは `zsh wave-track.zsh direct candidate edit` と `legacy candidate edit` の後に両方式で `reopened` を実行する。オフラインWAVは `offline.zsh`、RIFF・WAV・実機再生の照合は `wave-verified.json`、画素比較は `pixels.json` にある。

横Timelineは `timing/` で `zsh run.zsh`、描画時間ログを切る場合は `zsh run-screen-only.zsh` を実行する。入力時刻 `scroll.ticks.txt` と `zoom.ticks.txt`、ウィンドウ更新 `display.tsv`、停止時の `stopped.json`、バッキングとCanvasの診断ログを `timing.json` と `screen-only.json` に対応づけた。ルーラーと罫線は `meter-next/` の `zsh compare-all.zsh` で再実行できる。比較した行位置は `track-rule-pixels.json`。

Pattern試験は `pattern-next/` の `zsh part.zsh direct candidate edit` と `legacy candidate edit`、両方式の `reopened` と `playing` を順に実行する。オフラインの範囲WAVは `python3 part-wav.py`、比較結果は `wav-results.json` にある。

Reskia側の今回11実行を加え、同じ候補の通常97実行で描画名199種類を観測した。`covered-routes.json` の観測範囲で暗黙のJUCE描画・合成は0件だった。横Timelineの拍子グループとイベント編集、縦表示での通常操作、両表示の更新時間、全対象面と倍率の異なる物理ディスプレイ間の移動を引き継ぐ。既定切替は保留した。[移行計画と次の操作](../plans/macos-reskia-remaining-rendering-plan.md#進捗) · [残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
