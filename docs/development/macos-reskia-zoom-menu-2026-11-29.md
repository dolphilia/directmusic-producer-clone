# 横Timelineのズーム計時とSegment Triggerのメニュー

作業ツリーのベースは `d9ecc76d24957baf4ba44a608b47870a14746811`。先行のReskia移行差分を引き継ぎ、`TimelineSubmenuLook::preparePopupMenuWindow` から共通メニューのウィンドウ準備を呼ぶ変更を加えた。証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-zoom-menu.lmgtF2/`。署名を検証しZIPから新規に展開したarm64候補の実行ファイルSHA-256は `5d70629ddc4d7e845e053a77f12ecbf06e25cc1a8331ba0cd992aa8ec513bc81`。ZIPと同梱ライブラリのハッシュは `final.sha256`、リンク先は `final-linkage.txt` に記録した。[計画](../plans/macos-reskia-remaining-rendering-plan.md) · [台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

## Segment Triggerのコンテキストメニュー

先行候補 `476d12d5f116460872c34cf246b37a30207f41254b796a08a4964c82e78026ad` で、Segment Triggerのイベント上の右クリックから開いた独立メニューとPasteサブメニューを観測した。背景と項目の経路はともに `Reskia image composited by JUCE` だった。専用LookAndFeelのウィンドウ準備が、共通ルートの準備を呼んでいなかった。共通処理の呼び出しを追加し、その後に既存のサブメニュー用Escリスナーを登録する。共通処理は独立したデスクトップメニューのReskiaバッキングを選ぶ。[メニューのウィンドウ準備](../../apps/desktop/src/editors/Timeline.cpp#L75) · [共通ルート](../../apps/desktop/src/appearance/ProducerLook.cpp#L1267)

`local/evidence/gui06a-timed-events/first-saved/` の同一素材を別々に複製し、`Timed Event Proof.pro` から `Trigger Score.sgp` を開いた。入力のProject SHA-256は `1f9fc20149560abb8563d9fcd02f5291c316c143789b0848ef8a901bafd281fa`、Segmentは `e2f2724e0698949d4d6176e31061df712c9fc744778624d07c014daefa2970f3`。最初の保存で既存の直列化がScript Trackのグループマスクを正規化するため、両方式の初回保存後の同一バイト列 `a3fc1f25d1ac8230b0e1b1f35b94307473c4f9a5b9a143c9b6ed96d31ff36ede` を履歴比較の基準にした。

英語1280 pt・2倍で、Child Pulseを選択しCommand＋C、貼り付け先を右クリックしPasteにポインターを重ねる。Escでサブメニューが閉じて親メニューが保持され、全ファイルのハッシュを維持した。Pasteを開き直しMergeを選び、Command＋S、Undo、保存、Redo、保存を行った。親窓は217×262 pt、子窓は144×50 ptで、両描画方式の位置も一致した。貼り付け先に増えたChild Pulseの論理時刻は2304 tick、物理時刻は2496 tick。既存の2イベントと各トラックを保持し、Undoは初回保存、RedoはMerge直後と全バイト一致した。親子メニューのReskiaの出力先はAppKitバッキング。切替は `PRODUCER_APPKIT_WINDOWS=1` を共通とし、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` の3値を旧描画では0、Reskiaでは1に揃えた。スクリーンショット、窓の位置、項目、ハッシュ、RIFFの独立比較、描画経路は証拠ルートの `menu/` にある。再採取には `menu/accept.zsh` の通常操作、`menu/verify.py` の保存値比較を使う。

更新候補の `menu/part-final-{legacy,direct}-normalized/` でRedo後の保存ファイルを別プロセスで開き、Segment/Motif Trigger Propertiesの窓とPlay From Startから6144 tickでの自然終了を確認した。48 kHzの実機Core Audioでは両方式でDLS 48000フレームと非無音出力を観測し、期限超過、外部コールバック、ルーティング、Triggerの欠落は各0件だった。非無音フレーム数はそれぞれ163407と149071だった。オフラインの0〜6144 tickのWAVは192000フレームで全バイト一致し、SHA-256は `9f4b5a2e31527c2805ebea74c459026a30ed07b6817f80cf26b3b34c1bc6b632`。通常構成とReskia構成のarm64 ReleaseでCTest各159件が成功した。

## 診断用候補でのズーム計時

別の署名済みarm64展開候補 `3fb2383ecbc405fcfa245efa73ad7a06fc4bae0ca00d120c0e28526476d6657d` にだけ、ズーム処理、Canvas描画、子ビューを含む重ね描きの時刻計測を入れた。英語1280 pt・2倍の同じ `Event Track Study.pro` を開き、再生中に横スクロール16回とZoom In／Outを交互に12回実行した。入力を送った時刻、各処理の時刻、ScreenCaptureKitに届いたフレームの時刻を突き合わせ、両方式とも12回の全区間を対応づけた。下表は区間ごとのp95で、単位はms。

| 区間 | JUCE | Reskia |
| --- | ---: | ---: |
| 入力送信からズーム処理開始 | 10.27 | 27.41 |
| ズーム処理 | 1.48 | 0.22 |
| ズーム処理終了からCanvas描画開始 | 12.76 | 14.33 |
| Canvas描画 | 1.23 | 8.81 |
| Canvas描画終了から重ね描き終了 | 0.98 | 1.93 |
| 重ね描き終了から画面更新の検出 | 29.32 | 36.55 |
| 入力送信から画面更新の検出 | 51.81 | 88.83 |

Canvas描画には約7.6 msの差があった。入力配送と重ね描き後の区間にも差があり、後者にはホストの残りの処理、画面提示と採取待ちが含まれる。区間別p95はケースごとに異なるため合算できない。両方式とも自然終了し、非無音フレーム数は367616、描画中の音声処理の期限超過・外部コールバック欠落・ルーティング欠落は各0件だった。証拠ルートの `trace-{legacy,direct}/` に入力ハッシュ、音声の `stopped.json`、操作・画面時刻と描画ログがある。再採取には `timeline-diagnostics.patch` を一時的に適用し、`horizontal.zsh` と `trace-intervals.py` を使う。配布候補には計時コードを含めていない。[先行候補の計時](macos-reskia-status-paint-2026-11-29.md)

## 更新候補の回帰

先行の範囲WAV 9ケースを両方式で再書き出しし、全18本を元のハッシュと照合した。入力ハッシュと範囲は `integrated-audio/comparison.json` にある。別の強制失敗試行では `PRODUCER_RESKIA_TEST_FRAME_FAILURE_ONCE=1` を使い、`Chord Edit.pro` の初回描画で一度JUCEへ切り替わり、後続のフレームでReskiaへ復帰した。復帰後に名前の確定・取消し・Undo／Redo・保存を行い、別起動で `Focus Map` を復元した。保存CDPは先行候補と全バイト一致した。ログ、画像、再採取用の `chordmap.zsh` は `recovery/` にある。
