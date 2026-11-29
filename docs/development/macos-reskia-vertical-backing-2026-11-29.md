# 縦Timelineのループ境界と再生中の画面更新

縦Timelineの鍵盤追従で手動スクロールした後、表示範囲が固定されていてもTransportの更新ごとに全域を描き直していた。表示範囲や再生状態が変わる場合は全域を更新し、位置が固定される場合は変更された楽器名の見出しと、Page Turnで移動する位置線の旧位置・新位置だけを更新する。位置線の描画と再描画の要求に同じ矩形を使う。ズームやユーザー操作は従来どおり対象範囲を更新する。[再生時の更新](../../apps/desktop/src/editors/VerticalSegment.inc#L55) · [位置線](../../apps/desktop/src/editors/VerticalSegment.inc#L1115) · [楽器名の更新](../../apps/desktop/src/editors/Timeline.cpp#L2631)

## 候補と素材

ベースは `d9ecc76d24957baf4ba44a608b47870a14746811`。前回の受入候補に含まれる作業ツリーの差分を引き継いだ。計測を加えて更新前のZIP（SHA-256 `6179b69f307071e9ce8352eaa57c067117d55660b7f7da983e168a964bb34ec8`）を作り、再描画の変更後に別のZIP（`c11e17f2c0f069521daa2f9328600545cff3cfddd671f64418a53333ee913d86`）を作った。変更後の展開実行ファイルは `ee375e33aae6e2437d7f6660f9a9933e9ac6665c96dd55171797ba7103dcdc6f`。arm64と署名を確認し、通常構成とReskia構成のReleaseでCTest各159件が成功した。ビルド・署名のログ、ソースと候補のハッシュは外部ディスクの `scratch/reskia-vertical-backing.eNApCr/` にある。[先行のWave Trackの受入](macos-reskia-tab-shadows-2026-11-29.md)

同じ展開候補を `PRODUCER_APPKIT_WINDOWS=1` で開き、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を3つとも0または1にして比較した。英語、1280 pt、Retina 2倍。各試行は独立した作業コピーを開いた。`Vertical Integration.pro` のSHA-256は `44fbbd02c3e0c9da78a108816b5e84401a44c4c09a8278740fea28904383e07b`、`00 Integrated Segment.sgp` は `53026e01d96981ea223283761fb2f72033f8b8a7c2fe2b176eee131f768ec015`。素材の来歴は縦Timelineの先行試験、全4ファイルのハッシュは各試行の `input.sha256` と `final.sha256` にある。[縦表示の先行受入](macos-reskia-timeline-vertical-2026-11-29.md)

## 鍵盤追従でのスクロールとズーム

縦表示でZoom Outを3回実行し、1拍あたり31.232 ptで青いループ境界を表示した。ルーラーをクリックしてMusic→Clock→Musicと切り替えた。Music Timeで保存された3,072〜12,288 tickの境界では、青い線と端点の検出位置が変更前後の両方式で一致した。1280×788 ptの画面領域を2倍で採取し、ルーラー内で色を抽出すると、青は縦480〜1231 pxにあり、各画像とも1,620画素だった。

鍵盤追従でPlay From Startを押し、一度スクロールして閲覧位置を固定した。ホイールを上下12往復、Zoom In／Outを7往復した。入力と `VerticalCanvas::paintTimeline` の開始・終了をmachクロックで記録し、ScreenCaptureKitで対象窓のTimeline部分の最初の画面変化を照合した。「入力から画面更新」は各入力から次の入力までに観測した最初の変化までの時間で、キャプチャ周期の影響を受ける。ログには別途AppKitバッキングのCPUラスタ時間も残した。

| 候補と描画 | 描画回数 スクロール／ズーム | Canvas描画 p95 | 入力から画面更新 p95 |
| --- | ---: | ---: | ---: |
| 変更前 JUCE | 100／72 | 0.71／0.72 ms | 34.92／36.28 ms |
| 変更前 Reskia | 81／62 | 11.12／11.38 ms | 83.66／125.40 ms |
| 変更後 JUCE | 24／14 | 0.68／0.67 ms | 26.13／54.66 ms |
| 変更後 Reskia | 24／14 | 10.80／10.96 ms | 48.29／77.91 ms |

全試行でホイール24回とズーム14回の画面更新を観測した。変更後も同一候補の計測でReskiaの画面更新p95には22.16／23.26 msの差が残る。変更前後の各試行は1回ループして24,576 tickで自然終了し、Elapsedは約23.143秒だった。Core Audioは48 kHzで、Waveを合計24,000 frames出力し、外部コールバックの欠落・描画試験中の音声処理の期限超過・ルーティング欠落は各0件。実機出力の診断ピークは0.0431356で一致した。スクロールとズームの計時は `comparison.json`、境界は `boundary-{baseline,optimized}.json`、個別の画像と実行ログは `{candidate,optimized}-{legacy,direct}/`。

## Page Turnの位置線

縦表示の再生コンボを通常操作で開き、Page Turnを選択した。Play From Startの後、同じ表示範囲で2枚の画面を採取し、2物理px幅の赤い位置線が再生方向へ移動した。Stop Immediatelyで線が消えたことを画素から確認した。計測時の位置線は、異なるタイミングで採取した各方式のTransport位置と対応させた。変更後のReskiaで、再生開始時の全域描画1回に続く71回のクリップは幅1,263 pt、高さ6〜9 ptだった。JUCEでは全域描画1回に続く74回が幅1,261 pt、高さ4〜7 ptだった。証拠は `page-optimized-{legacy,direct}/` と `page-pixels.json`。

## Clock Timeで保存したループ

GUI-04の `Transport.pro` と保存済み `stages/clock.sgp` から作業コピーを作り、`Transport Proof.sgp` として開いた。SGPのSHA-256は `65f9797753a5f19ca64aa4896bbdae7cdcfdf4372d82a2f48719d4be12f88aef`。縦表示でZoom Outを1回実行してClockルーラーを表示すると、両方式で青い境界が縦514〜895 px、880画素で一致した。Page Turnで再生し、5秒から3秒へ1回折り返して自然終了した。Elapsedは7.000秒、Offsetは5.000秒、外部コールバック・期限超過・ルーティングの各欠落は0件だった。証拠は `clock-optimized-{legacy,direct}-zoom-out/` と `clock-boundaries-zoom-out.json`。[GUI-04の素材と保存値](reconstruction-gui-clock-loop-2026-11-12.md)

## 先行の範囲WAVと入力の照合

オフラインで `Vertical Integration.pro` の0〜24,576 tickを1パスで書き出した。両方式で48 kHz、16-bitステレオ、822,857 framesで全バイト一致した。SHA-256は `667082f35c090e352865abeb1eb40c334c44fe98e749ea31a78f3a70c1ddac5b`。同じ展開候補で先行の範囲WAV 9ケースを再試験し、全18本が各方式で先行候補と全バイト一致した。比較と入力ハッシュは `vertical-audio/verified.json` と `integrated-audio/comparison.json`。

## 描画経路と復旧

通常のReskia試行で `Vertical Timeline — Reskia in AppKit backing` と、計時に使った `renderer=Reskia` を確認した。この縦表示の試行で観測した暗黙のJUCE描画・合成は0件。別試行で `PRODUCER_RESKIA_TEST_FRAME_FAILURE_ONCE=1` を指定すると、明示的なJUCE再描画1回と、同じプロセスでのReskiaバッキング復帰を確認した。復帰後にChordmap Propertiesで編集・取消し・Undo／Redo・保存を行い、別起動で `Focus Map` を読み戻した。保存CDPのSHA-256は `1d2877b79dbc8e2883531d82414b38959f629d75d8d848a6d79e9de6bba032d6`。証拠は `recovery/events.txt` と `recovery/direct/{edit,reopened}/`。

縦Timelineの通常経路・境界・再生を展開候補の統合記録に加えた。全対象面の統合受入、異なる倍率の物理画面間での移動、旧描画との応答時間差の評価を引き継ぐ。既定切替は保留する。次は同じ候補で `Event Track Study.pro` を横表示で開き、スクロール・ズーム中の位置線と最終提示を照合する。[位置線の先行受入](macos-reskia-timeline-position-2026-11-29.md)
