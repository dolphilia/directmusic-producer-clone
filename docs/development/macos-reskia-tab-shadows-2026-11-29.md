# Wave Trackの標準タブの影

Wave Trackの標準タブに使われる共通のLookAndFeelに、Reskiaのパスとマスクフィルターで影を描く経路を加えた。従来から使うタブ形状、本文の色と位置、描画順、アクティブ領域を利用する。オフセット、半透明の黒と影の表示範囲はこれまでと同じ論理座標を使う。ぼかしは従来のボックスフィルターに対応する標準偏差で、Reskiaのフィルターがバッキング倍率に追従する。旧方式の比較と明示された復旧では従来の描画を使う。[タブの描画](../../apps/desktop/src/appearance/ProducerLook.cpp#L1382) · [影の生成](../../apps/desktop/src/appearance/ReskiaRaster.cpp#L281) · [先行のアルファクリップ](macos-reskia-wave-input-2026-11-29.md)

Wave項目の浮動Propertiesには独自のタブがある。Propertiesの数値スピンの外観にも別の実装があり、現在の呼び出しのうち、矢印を表示する項目はすべてコンパクト表示を使う。数値スピンの影は未使用の非コンパクト分岐に残る。[浮動Propertiesのタブ](../../apps/desktop/src/editors/WaveEditor.cpp#L68) · [数値スピン](../../apps/desktop/src/editors/ProducerProperties.cpp#L871)

ベースコミットは `d9ecc76d24957baf4ba44a608b47870a14746811`。通常とReskiaのarm64 ReleaseでCTest各159件成功。署名を確認したZIPのSHA-256は `d8d4d95d531ddea34a42bc2e167cbc497289a00df858b646a3f2c87502f266a8`、展開実行ファイルは `eaea79feeb961f46701d5bcd08c7fd2bcc9cb72762a2f9997c30db8195659ea2`。比較・ビルド・署名ログとハッシュは外部ディスクの `scratch/reskia-path-shadows.nbQHGM/` に保管した。

## タブの表示と操作

英語・1280 pt・Retina 2倍で `BandProject.pro` の `Band Host` を展開し、Wave Track 5を開いた。同じ候補の両描画方式で、Wave、Loop、Performance、Variationsを順にクリックした。Performanceのマウスホバーと押下中を採取し、解放後のパネルにAttenuation欄があることを確認した。4つのタブのAX矩形と有効状態は一致し、入力の全ファイルは各試行で一致した。

移行前と移行後のReskiaで同じ操作を繰り返し、各45,552画素の切り抜き7枚で、影や輪郭の色差はRGB各成分で最大5だった。旧JUCE表示から継続して見える文字の輪郭差は別に計測した。画像と値は `shadow-{legacy,direct-previous,direct}/edit/`、`controls.diff`、`pixels.json`。更新候補の通常ログで `Classic tab shadow — Reskia in AppKit backing` を確認し、観測した暗黙のJUCE描画・合成は0件だった。

同じ条件で `Layer Study.pro` の `Chime` からF11で浮動Wave Propertiesを開いた。4タブの矩形、Variation 2のオフとVariation 3の無効状態、F11でTimelineに戻る操作を比較した。Reskiaのログで `Wave property tabs — Reskia in AppKit backing` を確認した。素材のハッシュは保持された。証拠は `wave-props-{legacy,direct}/` と `props-controls.diff`。

## 倍率変更と描画時間

同じ実機画面上で論理1920×1080 ptを維持し、バッキングを2倍→等倍→2倍と変更した。等倍でVariationsへ移り、復帰後に同じ選択と4タブのAX矩形を照合した。メイン窓のキャプチャ寸法は2560×1576→1280×788→2560×1576 px。2倍の往復前後で同じVariationsを比較した45,552画素のうち11画素に差があった。倍率・画像・矩形・描画ログは `shadow-direct-scale/edit/`、画素差は `scale-pixels.json`。異なる物理画面間の移動は統合受入に引き継ぐ。

押下に伴う198×52 pxの部分描画のラスタ計時は、各3件で最大1.328 msから0.939 msに変わった。これはAppKitへ提示する前の描画時間で、継続負荷の比較は再生・スクロールを含む統合計測で行う。倍率切替時の全域の再描画も含め、サイズごとの記録を `frame-timing.json` に保存した。

## 強制失敗と配布候補の回帰

同じ展開候補で初回の描画面作成を強制的に失敗させると、明示的なJUCE再描画が1回発生し、同じプロセスでReskiaバッキングに復帰した。復帰した状態でWave Trackを開くと、タブの影はReskiaからAppKitへ描画された。別試行の描画復帰後にChordmap Propertiesで名前の確定、Undo／Redo、保存と別起動を確認した。保存CDPは[先行試験](macos-reskia-chordmap-input-2026-11-29.md)の結果と一致した。証拠は `shadow-direct-recovery/`、`recovery/` と `recovery-events.txt`。

範囲WAVの先行9ケースを再実行した。全18本が両方式で先行候補と全バイト一致し、素材のハッシュを保持した。比較条件と出力ハッシュは `integrated-audio/comparison.json`。全対象面の統合検証と、異なる倍率の物理画面間の移動を引き継ぎ、既定切替は保留する。

## 次に着手する縦Timelineのループと再生中の計時

同じ展開候補で `Vertical Integration.pro` を開き、縦表示でPlay From Startを実行した。12,288 tickのループ終端を越えて3,072 tick側に戻り、1周を記録した。通常再生中の画面と診断値を採取し、Stop Immediatelyで終了した。Core Audioの外部コールバックの欠落・期限超過・ルーティング欠落は各0件で、停止後のピークは0。素材のハッシュも保持した。証拠は `vertical-next-verified/`。次は両描画方式でループ境界、スクロール・ズームと描画／提示時間を比較する。[縦Timelineの先行受入と残件](macos-reskia-timeline-vertical-2026-11-29.md)
