# 横Timelineの再生位置線と画面更新

横Timelineで再生位置から描く線の範囲を、再描画の要求にも使うようにした。再生中に表示範囲と追従状態が変わらない場合は、線の旧位置・新位置の列だけを描き直す。再生の開始・停止、表示範囲や追従状態の変化、楽器名や鍵盤の表示に影響する音色の変化では全域を更新する。位置線の下地には、既存の1 pt幅の描画面、子ビューを含む描画順、色の反転を使う。[位置線の更新](../../apps/desktop/src/editors/Timeline.cpp#L4124) · [Transportからの更新](../../apps/desktop/src/editors/Timeline.cpp#L12260)

## 候補と検証条件

ベースは `d9ecc76d24957baf4ba44a608b47870a14746811`。前回候補の作業ツリーの変更を引き継ぎ、今回の製品コードの変更は `Timeline.cpp`。ソースのSHA-256は `2212a4fb337aa90c243459b14ba8fb06cf4d7d2be26104d7bf28f3994d8682dc`。先行候補のZIPは `c11e17f2c0f069521daa2f9328600545cff3cfddd671f64418a53333ee913d86`、更新候補のZIPは `b8d4c8766e47b2c799c0c773d9f53e02cafa7230060b72f19011d3eb19c09024`、展開実行ファイルは `63514de09193e4f208b0fbe4faaab04bc4a18515b7913f43ca1dc6d7db977ba6`。arm64と署名を確認し、通常構成とReskia構成のReleaseでCTestは各159件が成功した。外部ディスクの `scratch/reskia-horizontal-backing.PwsVwD/` に候補のハッシュ、署名、ビルドとCTest、画像と実行ログを保存した。[縦Timelineでの先行計測](macos-reskia-vertical-backing-2026-11-29.md)

各候補の独立した作業コピーに対し、AppKitの同じ窓・英語・1280 pt・Retina 2倍で比較した。`PRODUCER_APPKIT_WINDOWS=1` とし、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を揃えて0または1にした。`Event Track Study.pro` のSHA-256は `e5eb03951d7a2baecbb377bc9dcd2d1ee485c5fa4e317af46b0dfb3ce02b7cd3`、`Segment1.sgp` は `6be868fcc3c47b09cbd5cf2e9126fac141cd5e86db2bf8585f980259d6d44e72`。各試行の `input.sha256` と `final.sha256` は一致した。元の比較手順と素材の来歴は先行記録にある。[メイン窓と子文書の試験](macos-reskia-appkit-workspace-2026-11-29.md#再生中の描画と音声)

## 再生中の水平スクロール・ズーム

横TimelineのZoom Inを8回押して倍率を0.375から2.235にした。Play From Startの後、水平ホイールを左右に8往復、Zoom In／Outを6往復した。両候補と両方式で各2回、計8試行。各試行でスクロール16回とズーム12回すべてについて画面更新を観測した。入力時刻と、ScreenCaptureKitで観測した最初の大きな画面変化をmachクロックで照合した。譜面の赤成分を粗くサンプリングした差分を用い、細い位置線の移動をスクロールやズームの反応として数えないよう、連続フレーム間で350点以上の変化を照合した。閾値120〜450でも先行の初回試行で同じ更新を抽出できた。入力から画面更新までの値にはキャプチャ周期の影響がある。

| 描画と候補 | スクロール p95、2試行 | ズーム p95、2試行 | Canvas描画 p95、2試行 |
| --- | ---: | ---: | ---: |
| 変更前 JUCE | 59.58／40.41 ms | 39.28／53.11 ms | 1.09／1.09 ms |
| 変更前 Reskia | 82.54／75.93 ms | 108.79／118.44 ms | 8.86／8.94 ms |
| 変更後 JUCE | 61.49／70.45 ms | 48.59／58.57 ms | 1.01／1.04 ms |
| 変更後 Reskia | 66.51／65.56 ms | 91.26／66.88 ms | 8.67／8.76 ms |

再生中のCanvas直後に記録されたReskiaのバッキング描画を比較した。変更前は各225件すべてが横幅2,400物理px以上。変更後は各42件に減り、残り206／208件は横幅80物理px以下だった。ズーム中など全幅を描く区間が残り、バッキング描画全体のp95は11.67／11.82 msから11.55／11.60 msだった。スクロールの画面更新p95は更新後の両方式で近い。ズームには更新後も約8〜43 msの差が残る。`comparison.json` に各入力と描画範囲、`{optimized,line}-{direct,legacy}*/` に計測と実行ログがある。

両方式のRetinaの静止画で、白い背景上の赤い位置線が2物理px幅のまま移動し、自然終了後に元の編集位置へ復帰した。キャプチャを縮小した連続フレームでも、線を検出した各試行56〜67フレームに離れた2本の線はなかった。通常のReskia試行で、位置線の下地のReskia CPU描画とAppKitバッキングへの出力を確認し、この画面で観測した暗黙のJUCE描画・合成は0件。

各試行で11,520 tick・7.500秒で自然終了した。48 kHzのCore Audioコールバックの出力ピークは0.148763、外部コールバックの欠落・処理の期限超過・ルーティング欠落は各0件だった。

## Pattern子ビューと編集位置の回帰

同じ更新候補の両方式で `S4 Integration.pro` の `Embedded` にあるPChannel 1のPattern Trackを展開した。通常再生中の2枚ずつを照合し、下の白い背景で確かめた同じX座標の色反転がPatternの子ビュー内まで届き、再生方向へ移動することを確認した。両方式でStop Immediately後に再生が停止し、Core Audioの欠落は0件。Reskia側のログで子ビュー境界のAppKitへの描画と、位置線が使う一時画像への描画を確認した。画像、入力ハッシュと画素値は `pattern-line-{legacy,direct}-verified/`、`pattern-pixels.json`。

両方式で `EditPosition.sgp` を開き、時間を7,520 tickに置いて白鍵、黒鍵を順にクリックした。試聴回数は0→1→2、位置線は画面X=551 ptに残った。選んだ楽器や時間の変更によるファイル差分は生じなかった。画像と状態は `key-position-line-{legacy,direct}/`、位置線の画素値は `position-pixels.json`。[位置線の先行受入](macos-reskia-timeline-position-2026-11-29.md)

## オフライン音声と描画面の復旧

`Event Track Study.pro` の0〜11,520 tickを別プロセスで範囲書き出しした。48 kHz・16-bitステレオ360,000 frames、SHA-256 `01ccd743427bf7e2bf9cafe719ace6b4da13c8ee98889d132abd32839b152fb9` で両方式が全バイト一致した。比較と入力ハッシュは `horizontal-audio/verified.json`。先行の範囲WAV 9ケース全18本も同じ展開候補で再試験し、それぞれ先行候補と全バイト一致した。条件とハッシュは `integrated-audio/comparison.json`。

同じ展開候補で描画面の作成を初回に強制失敗させ、明示的なJUCE描画1回、その後の同一プロセスでのReskiaバッキング復帰を確認した。Chordmap Propertiesで入力の取消し、確定、Undo／Redo、保存を行い、設定を解除した別起動で `Focus Map` を読み戻した。証拠は `recovery/events.txt` と `recovery/direct/{edit,reopened}/`。

共通の再生位置更新の回帰として、先行と同じ素材で縦TimelineのClock TimeループとPage Turnも再試験した。Clock Timeの青い境界は514〜895 pxで880画素、5秒から3秒に戻って7.000秒で自然終了した。Page Turnは2物理px幅の赤い位置線が移動し、停止後に消えた。証拠は `clock-line-direct/`、`page-line-direct/`、`clock-boundaries.json`、`page-pixels.json`。

## MIDI収録開始時刻のダイアログ

同じ候補で `MIDI Performance Capture.pro` のWave/MIDI Export Toolbarを表示した。macOSのファイル選択で作業コピーの外側に収録先を用意し、Arm MIDI Captureを右クリックした。英語1280 pt・2倍で、Start at bar 1、Save lead-in measure、OK、Cancelの矩形と有効状態が両方式で一致した。矢印キーでSave lead-in measureへ移動してEscで取り消し、開き直すとStart at bar 1に戻った。Save lead-in measureをクリックしてOKで確定した。ReskiaではクラシックのラジオボタンとダイアログボタンがAppKitバッキングへ描画され、通常試行で観測した暗黙のJUCE描画・合成は0件だった。入力・画像・実行ログは `midi-start-line-direct-accepted/` と `midi-start-line-legacy-verified/`。[ダイアログ](../../apps/desktop/src/appearance/TransportOptions.cpp#L234)

両方式の設定を保存し、別プロセスで選択済みのSave lead-in measureを読み戻した。収録したSMFは全バイト一致し、SHA-256は `f536251449f4d22d37e5c3de02763bb88489c82879c3e281fb2a00293a81b641`。現在の製品仕様に従い、先行小節は4/4、6/8の本編と先頭Note Onは3,072 tick、終端は9,216 tickだった。Core Audioは48 kHzで本編を7.500秒再生し、コールバックの欠落・期限超過・ルーティング欠落は各0件。ProjectのSHA-256は `cc292d0edfefed765b31e2ea7fdf15e7f53a8dd97a4953ae17475b0c70e994ae`、`Six Eight.sgp` は `77105ebdebe3a814c55a0edcf49b8932eea8919ee914cbc0cbdec21e2bf3aa98`。解析結果と別起動の証拠は `midi-start-results.json` と `midi-start-next-line-{legacy,direct}-reopened/`。[現在のリードインの仕様と先行受入](ui-fidelity-uif-04-44-2026-11-13.md)

収録待機の後に、同じ保存先の名前で試験用フォルダーを作り、保存エラーを通常操作から再現した。両方式で同じ警告本文とOKを表示し、試験用フォルダーの中身を保持した。Reskia側ではクラシックのメッセージとボタンのAppKitへの出力を確認した。OKで戻り、フォルダーを退避して同じ保存先で再試行すると、両方式のSMFが全バイト一致した。SHA-256は `0fc606a03ad68903c45fe9c8ba0035466b82a4772214cb77f7cf014a17824318`。両方式の警告、フォルダー、入力ハッシュ、再試行は `midi-error-line-{legacy,direct}/`。[収録・エラーの実装](../../apps/desktop/src/Main.cpp#L12303)

今回の画面と状態を展開候補の統合記録に加えた。試験時に接続されていた物理画面はEV2785の1台だった。アプリ全対象面の通常経路、異なる倍率の物理画面間の移動、ズームの応答差の評価を引き継ぎ、既定切替は保留する。
