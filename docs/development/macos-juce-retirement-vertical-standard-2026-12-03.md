# 縦Timelineの標準描画と再生中の計時

2026-12-03（日本時間）。縦Timelineを選択すると、ルーラー、鍵盤、Piano Roll、CC、時刻イベント、Wave、Parameter、和声、Mute、Patternと列見出しを標準Releaseで直接Reskiaへ渡す。表示用の6つの試験スイッチを削除し、横Timelineと同じ子窓クリップを使う。ルーラーのMusic／ClockとSequence見出しのCCメニューを共用ポップアップに接続した。[縦Timeline](../../apps/desktop/src/editors/VerticalSegment.inc) · [サーフェスの計時と復旧](../../apps/desktop/src/sequence/SequenceView_mac.mm)

署名済みarm64展開候補は `ffd24630a8eda23b725f0398cf58dd2f118d7796f7594432d96f5e112210e252`、ZIPは `32698701e82d9710f70c1be2eacf311578cdbd46f4847a2a44c6b8916e5aecb5`。別ディレクトリへ展開し、実行ファイル・固定Reskia・バンドル署名を照合した。標準160件と互換159件のCTestが通過した。[候補のハッシュ](../../local/juce-retirement-dec01/vertical-standard-signed.gVfT8J/sha256) · [標準CTest](../../local/juce-retirement-dec01/vertical-standard-signed.gVfT8J/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/vertical-standard-signed.gVfT8J/compat-ctest.log)

## Keyboard Followでの再生と計時

`Vertical Integration.pro` を英語1280 pt・2×で開き、拡大率31.232 pt／四分音符から、鍵盤追従でスクロール24入力とズーム14入力を交互に送った。各入力後、次の入力の前までにScreenCaptureKitのサンプル点が350以上変化した最初の時刻を、可視更新として集計した。基準候補 `816576df…` はCT2000X8の記録済みアーカイブを展開し、同じ実行ファイルを確認した。候補 `3ff7f89d…` は6つの表示スイッチを有効にした試作経路で比較した。[操作・描画・提示の集計](../../local/juce-retirement-dec01/vertical-retirement-timing.xfjmrn/signed-render-comparison.json) · [基準候補の保管記録](../../local/external-storage/moves-internal-2026-12-02.jsonl)

| 経路 | スクロール入力からのp95 | ズーム入力からのp95 | 検出した画面更新 |
| --- | ---: | ---: | ---: |
| 先行JUCE `816576df…` | 38.605 ms | 125.542 ms | 24／24、14／14 |
| Reskiaの明示試作 `3ff7f89d…` | 54.475 ms | 130.745 ms | 24／24、14／14 |
| 新候補 `ffd24630…` | 49.688 ms | 134.758 ms | 24／24、14／14 |

新候補の専用面は1,278×687 ptを更新した。スクロール／ズームの描画p95は6.137／5.646 ms、Core Graphicsへの提示は1.692／1.706 msだった。提示終了後にはScreenCaptureKitで対応を取れた24／13件でp95が24.846／23.354 msだった。各候補で48 kHzのCore Audio callbackが1回ループして24,576 tick・23.143秒で自然終了した。Wave出力は24,000フレーム、レンダー期限超過、ルーティングとコールバックの欠落は0件だった。各試行の前後で素材のハッシュが一致した。[署名済み候補の再生記録](../../local/juce-retirement-dec01/vertical-retirement-timing.xfjmrn/signed-direct/playback.json)

先行JUCEと新候補で0〜24,576 tickを書き出した48 kHz・16-bitステレオWAVは822,857フレームで全バイト一致した。SHA-256は `667082f35c090e352865abeb1eb40c334c44fe98e749ea31a78f3a70c1ddac5b`。[WAV出力](../../local/juce-retirement-dec01/vertical-retirement-timing.xfjmrn/audio-signed.YdARPw/range.wav)

## 見出し操作、前後切替と復旧

右クリックのルーラーメニューでClock Time付きの表示を有効・無効にし、Sequence見出しではCC列を隠してから表示した。メニュー選択後のI／Oで拡大率が61→76.25→61 pt／四分音符に戻った。英語1×／2×と日本語900 pt・1×／2×を照合した。英語2×の診断PNG、メニューと本体の初回障害からの復旧、同じ画面の2×→1×→2×での前フレーム保持と復旧を確認した。[英語の操作と診断](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/final-ruler-keys-en2/) · [日本語1×](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/final-menus-ja1/) · [日本語2×](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/final-menus-ja2/) · [初回障害](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/final-initial-keys-en1/runtime.log) · [倍率変更時の障害](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/final-resize-keys-en2/runtime.log)

縦SegmentとWaveのClickを重ね、Ctrl＋Tabで前後を往復した。先行の明示試作では背面の見出しがWaveのタイトルに重なった。新候補ではWaveのタイトル、波形、閉じるボタンが表示され、Segmentを前に戻すと鍵盤とルーラーが表示された。[先行試作のWave前面](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/prior-stack-en2/wave-front.png) · [候補のWave前面](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/final-stack-en2/wave-front.png) · [候補のSegment前面](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/final-stack-en2/segment-front.png)

## 縦Canvasの旧描画を標準から削除

背景、イベントのない列、列境界と位置線を専用面へ移した。スクロールバーは共用の専用面と既存の入力を使う。候補 `00457409bba298bf831f226853b5e4134789eacec0ceba817dce89822a5b872d` を署名済みZIPから独立して展開し、標準160件・互換159件のCTestに合格した。標準の縦Canvasには旧 `VerticalCanvas::paint` の未stripシンボルが0件で、互換構成には旧描画がある。[ZIPと同梱物のハッシュ](../../local/juce-retirement-dec01/vertical-direct-signed.vt3yEF/sha256) · [標準CTest](../../local/juce-retirement-dec01/vertical-direct-signed.vt3yEF/release-ctest.log) · [標準のシンボル](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/vertical-direct-symbols.txt) · [互換のシンボル](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/vertical-compat-symbols.txt)

同じ再生操作列では、スクロール24／24・ズーム14／14の画面更新を観測した。入力からのp95は36.838／110.671 ms、専用面の描画は7.198／6.610 ms、Core Graphicsへ提示は1.859／2.133 msだった。48 kHzで1回ループして自然終了し、期限超過・ルーティング・コールバックの欠落は0件だった。0〜24,576 tickの範囲WAVは先行候補と全バイト一致した。[計時の内訳](../../local/juce-retirement-dec01/vertical-retirement-timing.xfjmrn/retired-render-comparison.json) · [範囲WAV](../../local/juce-retirement-dec01/vertical-retirement-timing.xfjmrn/audio-retired.uIWoIj/range.wav)

Page Turnの再生中は1,261 pt幅で高さ4〜7 ptの部分更新を55回観測した。画面上の赤い位置線は2物理画素幅で、Stop後に消え、音声のピークは0だった。ルーラーとCCメニュー、日英1×／2×、子窓の前後、初回と同一画面内の倍率変更失敗を同候補で再試験した。[部分更新](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/retired-page-keys-en2/partial-updates.json) · [位置線の画素](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/retired-page-keys-en2/line-pixels.json) · [重ね順](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/retired-stack-en2/) · [初回失敗](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/retired-initial-en1/runtime.log) · [倍率変更](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/retired-resize-en2/runtime.log)

`Vertical Cues.pro` ではPlay Markerを768 tickに移し、Muteを768 tickで追加して1,536 tickで復帰させた。`Embedded Pattern Study.pro` では縦のPattern列から子窓を開き、同じPartに音符を複製した。両例でUndo／Redoと別起動を確認した。`External-before.pro` では和声を生成し、0／2,304／3,072 tickのコードと別起動後のDLS 24,000フレームを確認した。[MarkerとMuteの結果](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/retired-replay-cues.log) · [Patternの結果](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/retired-replay-pattern.log) · [和声生成と再演奏](../../local/juce-retirement-dec01/vertical-standard-proof.JtGYmz/retired-replay-external-harmony/)

署名済み候補2組（各257ファイル）、検証資料1,227ファイル、計時698ファイルをCT2000X8に保管し、転送元とチェックサムを照合した。[保管台帳](../../local/external-storage/juce-retirement-vertical-standard-2026-12-03.tsv)
