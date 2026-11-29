# Lyric Propertiesの本文描画

Lyric Propertiesの本文、選択、キャレット、空欄の `Empty` とベベルを共通のReskia描画に接続した。入力と確定、取消し、Timelineで同じ拍の歌詞を順に選ぶ既存の処理を使う。[Lyric Properties](../../apps/desktop/src/editors/ProducerProperties.cpp#L1241) · [Cycle Lyrics](../../apps/desktop/src/editors/Timeline.cpp#L4934) · [移行前の基準](macos-reskia-chordmap-input-2026-11-29.md#次に着手するlyric-properties)

ベースコミットは `d9ecc76d24957baf4ba44a608b47870a14746811`。通常とReskiaのarm64 ReleaseでCTest各159件成功。署名を検証したZIPのSHA-256は `d6a09c582882b54dba94a64db47eaa3943aa788f8fc86704174f4d96aa1e7449`、展開した実行ファイルは `25688f97770bf14e46be9902543279fecd8d2662ab4b63bd7e90d86dd4d28eb4`。ログ、候補・ソース・入力のハッシュ、比較スクリプトは外部ディスクの `scratch/reskia-lyric-input.e7vdG9/` に保管した。

## 実機操作と保存

同じ候補を英語・1280 pt・Retina 2倍で起動し、それぞれ別のコピーで `Event Track Study.pro` の `Segment1` を開いた。比較素材は[時刻イベントの先行試験](macos-reskia-timeline-event-tracks-2026-11-29.md)で使ったもので、入力SGPのSHA-256は `6be868fcc3c47b09cbd5cf2e9126fac141cd5e86db2bf8585f980259d6d44e72`。

1. 第2小節第2拍のLyricを選んでF11を押した。`歌詞 A` の欄に仮入力し、選択、右矢印による移動とEscを比較した。Esc後に本文は元へ戻り、素材のハッシュは変わらなかった。
2. 同じ拍の右クリックメニューからCycle Lyricsを選んだ。開始Tickが1の `Lyric B` を空欄にしてReturnで確定した。TabでStart Time Barに移ると `Empty` が表示された。空欄の保存値を採取し、Undo後のSGPが入力と全バイト一致した。
3. 2件目を再選択して `Lyric B Revised` を確定した。保存、Undo、Redo、別プロセスでの復元を比較した。独立したRIFF読み取りで、変更が2件目の `lyrn` だけにあり、1件目の本文、両方のTiming・論理時刻3840・物理時刻3840／3841、他トラックを保持したことを確認した。保存SGPのSHA-256は `be6fdae4fc7fb017589a66ea0565ec6931ba80648d4397cb05a16740e9559b59`。

比較した本文・時刻欄・ラジオのAXの値と矩形、Tabの移動先は両方式で一致した。2倍の12,240画素を採取した範囲では、選択時に965画素、空欄表示で395画素が異なった。切り抜き画像では主に文字の輪郭と罫線の濃淡に差が見え、配置と選択範囲は揃った。通常設定では対象欄のReskia描画をAppKitバッキングで確認し、観測した暗黙のJUCE描画・再描画・合成は各0件だった。証拠は `{direct,legacy}/{edit,reopened}/`、`controls.diff`、`pixels.json`。

## Core Audioと通知

別起動後の通常再生では実機Core Audioが48 kHzでDLSを360,000フレーム生成し、11,520 tick・7.5秒で自然終了した。ピークは0.14876297で一致し、外部コールバック欠落・期限超過・ルーティング欠落は各0件。通常再生中の診断で、両方式とも `Lyric B Revised` が3841 tickで通知された。`*/reopened/{lyric-notification,playback}.json` と `verify.py` を参照。

同じ候補で編集前後の `Segment1` をそれぞれ両方式のオフライン書き出しで0〜11,520 tickまでレンダーした。4本すべてがステレオ16-bit・48 kHz・360,000フレームで全バイト一致し、SHA-256は `01ccd743427bf7e2bf9cafe719ace6b4da13c8ee98889d132abd32839b152fb9`。各試行で素材のハッシュも変わらなかった。実機の通知と書き出したPCMは個別に検査した。`lyric-audio/verified.json` を参照。

## 描画面の復帰

同じ展開候補の初回描画面作成を強制的に失敗させた。明示ログ付きのJUCE再描画が1回発生し、同一プロセスでReskiaバッキングに復帰した。復帰後の確定・取消し・空欄・Undo／Redo・保存・別起動を通常試行と照合し、SGP、再生通知、Core Audioの結果が一致した。`recovery-events.txt`、`direct-recovery/`、`verified.json` を参照。

同じ展開候補で先行する範囲WAV 9ケースを両方式で再実行した。全18本が先行候補と全バイト一致し、素材のハッシュも前後で一致した。`integrated-audio/comparison.json` を参照。

## 次に着手するWave Trackのタブの影

同じ候補で `BandProject.pro` のTreeで `Band Host` を展開し、Wave Track 5を開いた。Wave、Loop、Performance、Variationsを順に選び、別々の作業コピーでタブの姿と矩形、素材の無変更を両方式で確認した。基準は `shadow-{legacy,direct}/edit/`、矩形の差は `shadow-controls.diff`、切り抜きの画素差は `shadow-pixels.json`。

標準タブは [JUCEの影生成](../../third_party/JUCE/modules/juce_graphics/effects/juce_DropShadowEffect.cpp#L60) で、1倍の一時画像へのパス描画とぼかしを行う。既存のタブ形状、描画順とヒット領域を使い、影の生成をReskiaへ移す。Wave Trackの専用Propertiesには別のタブ描画があるため、独立したウィンドウでも外観を照合する。[Wave Trackの通常と専用Propertiesのタブ](../../apps/desktop/src/editors/WaveEditor.cpp#L996)
