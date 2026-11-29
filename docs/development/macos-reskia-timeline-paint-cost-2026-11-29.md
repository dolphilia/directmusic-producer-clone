# 横Timelineの背景・罫線・文字の描画時間

ベースは `d9ecc76d24957baf4ba44a608b47870a14746811` の作業ツリー。先行のReskia移行差分とSegment Triggerメニューの修正を引き継いだ。今回の配布候補では横TimelineのCanvasに、ステータスバーで受け入れた文字輪郭の描画方式を適用した。既存の字形と文字配置を使い、同じデバイス画素に触れる輪郭をまとめ、画素に隙間がある箇所で分けてReskiaで描く。[Canvas描画](../../apps/desktop/src/editors/Timeline.cpp#L7362) · [先行の文字輪郭描画](macos-reskia-status-paint-2026-11-29.md#ステータスバーの文字輪郭を分割して描画)

証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-timeline-paint.7fArdy/`。署名を検証してZIPから展開したarm64候補は、実行ファイルSHA-256 `701168a749650ace75e47f9af02add4921ac7c811393e95685ee75422367b069`。ZIP・同梱ライブラリのハッシュとリンク先は `accepted.sha256` と `accepted-linkage.txt`。診断コードは配布候補のソースから取り除いた。通常構成・Reskia構成のarm64 ReleaseでCTest各159件が成功した。

## 診断候補での計測

`Event Track Study.pro` を英語1280 pt・2倍で開き、Zoom Inを8回、Play From Startの後に横スクロールを16回、Zoom In／Outを交互に12回行った。先行試験と同じ入力・設定を使った。Project SHA-256は `e5eb03951d7a2baecbb377bc9dcd2d1ee485c5fa4e317af46b0dfb3ce02b7cd3`、Segment1は `6be868fcc3c47b09cbd5cf2e9126fac141cd5e86db2bf8585f980259d6d44e72`。各ズーム入力後の最初の全幅Canvas描画を対応づけた。A/Bとも12回。単位はms。

| 区間のp95 | JUCE | Reskia |
| --- | ---: | ---: |
| Canvas全体 | 1.19 | 9.00 |
| 時刻イベントの行背景とグリッド | 0.09 | 1.80 |
| Band行 | 0.06 | 1.32 |
| Sequenceの行背景とグリッド | 0.12 | 1.28 |
| TimeSig行 | 0.20 | 0.71 |
| Styleイベント | 0.05 | 0.71 |
| Tempo行 | 0.08 | 0.68 |

描画命令別の計測では、同じReskiaのCanvasで、文字描画4.66 ms、グラデーション矩形2.24 ms、単色の整数矩形0.94 msだった。文字描画には輪郭のパス塗りつぶしが含まれる。クリップと描画状態の更新はそれぞれ0.022 ms、0.048 ms。区間も描画命令も、項目ごとのp95は合算できない。

| 一つの診断候補で切り替えた処理 | Canvas p95 | 文字描画 p95 |
| --- | ---: | ---: |
| 基準 | 8.87 | 4.67 |
| 文字輪郭を分けて描画 | 5.76 | 1.56 |
| 背景の上書き部分を省略 | 8.77 | 4.74 |
| 両変更 | 5.64 | 1.54 |

Zoom Inを8回行った停止状態の比較では、基準と文字輪郭の分割でCanvas内2,526,064画素中2,942画素が変化し、RGB差は最大17、差が12を超えた画素は5。背景の上書き省略の試行は同じ領域で全画素一致したが、Canvas描画の短縮が0.1 msだったため、配布候補には文字輪郭の変更だけを入れた。診断用の候補・差分・集計と画像は `trace.sha256`、`primitive.sha256`、`variant.sha256`、`*-trace.patch`、`sections-base.json`、`primitive-results.json`、`variants-*.json`、`pixels-*.json` および通常操作ごとのディレクトリにある。

## 展開した配布候補での入力と画面更新

同じ操作を先行候補のReskia、更新候補のReskia、更新候補のJUCE、更新候補のReskia、先行候補のReskiaの順で行った。ScreenCaptureKitで入力後のウィンドウ更新を検出した。表の単位はmsで、各値は試行ごとのp95。Canvas描画は再生中の全更新を集計した。

| 候補と描画方式 | スクロールの画面更新 | ズームの画面更新 | Canvas描画 |
| --- | ---: | ---: | ---: |
| 先行候補 Reskia 1回目 | 61.45 | 84.79 | 8.70 |
| 更新候補 Reskia 1回目 | 59.26 | 56.35 | 5.25 |
| 更新候補 JUCE | 45.14 | 47.91 | 1.03 |
| 更新候補 Reskia 2回目 | 76.56 | 52.06 | 5.38 |
| 先行候補 Reskia 2回目 | 58.81 | 59.52 | 8.50 |

全試行でスクロール16回とズーム12回が反映され、11,520 tick・7.5秒で自然終了した。実機Core Audioで非無音出力を確認し、期限超過・外部コールバック・ルーティングの欠落は各0件だった。入力ファイルのハッシュを維持した。ズームの画面更新は更新候補のReskiaの両回で先行候補より短く、同じ更新候補のJUCEとの差は4.15〜8.44 ms。スクロールの試行間にばらつきがあるため、引き続き統合ケースでも観測する。手順は `bench-release.zsh`、切替別の画像・AX・入力ハッシュ・描画ログは `{reference,accepted}-{direct,legacy}-*/`、集計は `release-timing.json`。

`EditPosition.sgp` は両描画方式で音符選択、白鍵・黒鍵のクリックを再試験した。更新候補のReskiaでは3状態の位置線が画面上のX=551 pt、選択時刻が7520 tickのまま維持された。Reskiaの先行候補からのRGB差は、各状態でピアノロール612480画素中260画素、最大7。入力ファイルのハッシュは一致した。`S4 Integration.pro` のPattern子ビューは両方式で展開、再生、位置の進行、停止を確認し、Core Audioの欠落は各0件だった。日本語900 ptの `Count Study.pro` では同じEV2785上で2倍→等倍→2倍の再描画を確認し、往復前後のAXの文字と位置が一致した。異なる倍率の物理画面をまたぐ移動の確認は引き継ぐ。証拠は `key-position-accepted-*/`、`key-pixels.json`、`key-*-comparison.json`、`integration/pattern/`、`japanese/accepted-direct/`。

## 埋め込みの親メニューとサブメニュー

更新候補で `Event Track Study.pro` のMarkerを右クリックし、Mark AllのMeasures／Beats／Gridsを開いた。`Timed Event Proof.pro` のScript TrackではSoundを右クリックしてCopyし、第1小節第4拍にPasteのMerge／Overwriteを開いた。両方式で項目の有効状態と座標が一致し、Escで子メニューだけが閉じ、次のEscで親メニューが閉じた。親子メニューとも文書のAppKitバッキングに描画され、展開による別のデスクトップ窓は生じなかった。操作後に最初に保存した入力の全ファイルハッシュを維持した。証拠は `menu/accepted-marker-*/`、`menu/accepted-script-*-copy-event/` と `menu/check.zsh`。[先行の独立メニュー](macos-reskia-zoom-menu-2026-11-29.md#segment-triggerのコンテキストメニュー)

強制失敗は `PRODUCER_RESKIA_TEST_FRAME_FAILURE_ONCE=1` で初回の1回を再現し、Reskiaへの復帰、Chordmap名の編集・Undo／Redo・保存と別起動での `Focus Map` の復元を確認した。先行9ケースの範囲WAVは両方式で全18本を過去候補と照合し、全バイト一致。結果は `recovery/` と `integrated-audio/comparison.json`。

## 拍子ダイアログの上下スピン

`Timed Event Proof.pro` の最初のTimeSigイベントを選び、F11でPropertiesを開いてChange Time Signatureを選んだ。両方式で上スピンを1050 ms保持するとBeats Per Measureが4→14、下スピンを1500 ms保持すると下限1に到達した。Escで取り消して開き直すと4に戻り、開始時に保存した全ファイルのハッシュを維持した。上下スピンの矩形はそれぞれ16×8 ptで、通常・加算後・減算後・開き直しの4画面でスピン部の各1024画素が両方式で一致した。Segment PropertiesのBarを600 ms保持した先行試験では解放時に一回増える操作だった。リピートを設定している拍子ダイアログで長押し時の受入を補った。証拠は `menu/spin-repeat-{legacy,direct}-change/`、`menu/spin-*-pixels.json`、`menu/spin-repeat.zsh`。[Segment Propertiesの先行受入](macos-reskia-segment-properties-2026-11-29.md#実機操作と保存)

`Count Study.pro` のTransitionを右クリックしてTransition Optionsを開き、無効なCustomの上下スピンをそれぞれ750 ms保持した。両方式でAX上の値・有効状態・位置を維持し、Cancel後にもう一度開いても同じ状態だった。2倍画像の上下スピン988画素は両方式で一致し、Reskiaの保持前後も一致した。元のProjectを含む4ファイルのハッシュを保持した。手順・画像・ログは `disabled-spin/` にある。[無効状態の先行比較](macos-reskia-inset-input-2026-11-29.md#共通部品を使う他のフォーム)

再生・ズーム2回、MarkerとScriptのメニュー、Sequence鍵盤、Pattern子ビュー、日本語の倍率往復、拍子スピンのリピート、Transitionの無効スピンの通常9実行で描画名76件を識別した。このログで観測した暗黙のJUCE描画・合成と分類できない描画ログ行は0件。描画名と出力先、操作ごとの範囲は `release-drawing-routes.json` に記録した。
