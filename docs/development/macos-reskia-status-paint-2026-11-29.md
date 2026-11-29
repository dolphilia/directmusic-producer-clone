# 横Timelineの応答差とステータスバーの描画

前回の候補では、横Timelineの再生中にズームの応答差が再現した。画面更新p95はJUCEで38〜43 ms、Reskiaで70〜80 ms。Reskiaのメインスレッドをサンプリングすると、主な描画経路でステータスバーのラベル193件、うち輪郭の描画176件が観測された。[前回の応答計測とサンプリング](macos-reskia-candidate-coverage-2026-11-29.md#横timelineの応答時間)

証拠は外部ディスクの `scratch/reskia-status-paint.rYbWA5/`。各試行で `Event Track Study.pro` を複製し、英語1280 pt、2倍で揃えた。再生中のスクロール16入力・ズーム12入力を送り、送信時刻からScreenCaptureKitが検出した最初の画面更新までを計測した。

## ステータスバーの小画像描画

ラベルの文字を一度、狭いReskia画像に描いてからAppKitバッキングへ合成する試作を、arm64展開候補で比較した。試作用の実行ファイルSHA-256は `eb6ddc0cd404c4a41105b169521acc59039e177a76dea0e16287c2fd4f9c2d18`。基準、試作、試作、基準の順に、同じReskia設定で実行した。

| 方式 | スクロールのp95 | ズームのp95 | 再生中のCanvas描画p95 |
| --- | ---: | ---: | ---: |
| 基準 1回目 | 87.84 ms | 78.88 ms | 8.63 ms |
| 小画像 1回目 | 74.80 ms | 89.66 ms | 8.69 ms |
| 小画像 2回目 | 86.08 ms | 82.41 ms | 8.50 ms |
| 基準 2回目 | 75.27 ms | 80.42 ms | 8.64 ms |

全4回で全入力が画面に反映され、tick 11,520・7.5秒で自然終了した。実機Core Audioの外部コールバック欠落、期限超過、ルーティング欠落は各0件だった。停止時の状態を揃えたRetina画像では暗色領域の範囲と暗色画素数が一致し、RGBのチャンネルごとの差は最大5だった。小画像を介するとズームの応答p95が両回で増えたため、試作の変更を取り消した。画像・実行ログ・入力ハッシュは `{baseline,offscreen}-direct-{1,2}/`、集計は `offscreen-timing.json`。

## AppKitの更新領域を整数で処理する試作

各フレームの更新領域を整数の画素範囲の和としてReskiaに適用した。基準のズームp95は88.42／88.83 ms、試作は91.43／90.59 ms。表示更新は全入力で観測でき、Core Audioの3種の欠落も各0件だった。AppKitバッキングのp95も基準11.55／11.57 ms、試作11.57／11.63 msで、短縮は確認できなかった。試作を取り消し、文字輪郭を塗る処理に対象を戻した。両構成のRelease CTestは各159件成功。展開候補と計測の証拠は `region.sha256`、`{region-base,region}-direct-{1,2}/`、`region-timing.json`、`ctest-region-{juce,reskia}.log`。

## ステータスバーの文字輪郭を分割して描画

ステータスバーのラベルで、同じデバイス画素に触れる可能性がある輪郭は一緒に塗り、画素単位の隙間があるところで塗りつぶす輪郭を分けた。JUCEが選ぶフォント、字形、文字位置、改行、ラベルの寸法と更新頻度を維持した。Reskiaで分割できるのはキャンバスの変換が拡大縮小と平行移動だけの場合で、他の変換は従来の輪郭描画を使う。変更はステータスバーのラベルに適用する。[ラベルの入口](../../apps/desktop/src/Main.cpp#L2372) · [輪郭の分割](../../apps/desktop/src/appearance/ReskiaRaster.cpp#L390)

更新したarm64展開候補の実行ファイルSHA-256は `476d12d5f116460872c34cf246b37a30207f41254b796a08a4964c82e78026ad`、ZIPは `939f494b280067245ac7c6f179e9854db97236ca328d4e30be2645006da3a4c9`。両Release構成でCTest各159件成功。基準、更新候補、更新候補、基準の順にReskiaで比較した。

| 方式 | ステータスバー帯の描画p95 | スクロールの画面更新p95 | ズームの画面更新p95 |
| --- | ---: | ---: | ---: |
| 基準 1回目 | 4.209 ms | 59.08 ms | 87.45 ms |
| 更新 1回目 | 0.629 ms | 75.60 ms | 76.24 ms |
| 更新 2回目 | 0.625 ms | 74.57 ms | 82.74 ms |
| 基準 2回目 | 4.205 ms | 78.00 ms | 87.16 ms |

ステータスバー帯は、同じ窓の幅800物理px超、高さ34物理pxのAppKit更新ログを抽出した。試行ごとの標本数は201〜208。全4回で16回のスクロール、12回のズームが反映され、7.5秒で自然終了した。実機Core Audioの外部コールバック欠落、期限超過、ルーティング欠落は各0件。ズームの応答は基準のReskia候補より両回短くなった。スクロールの範囲は重なり、ズームには前回のJUCE計測値との差が残る。証拠は `{glyph-base,groups}-direct-{1,2}/`、`groups-timing.json`、`status-frame-times.json`。

日本語900 ptの `Count Study.pro` では、停止表示と再生中の経過時間を確認した。同じEV2785で2倍→等倍→2倍を往復し、変更前後でステータスの文言とAXの矩形が一致した。両候補とも元の倍率に戻したときのステータスバーは、切替前の画像と全画素一致した。候補間の差は文字輪郭のアンチエイリアスにあり、帯全体の暗色領域の外接範囲は同じだった。チャンネル差が5を超えた画素は2倍で66、等倍で24だった。実機Core Audioで両候補とも非ゼロ出力があり、外部コールバックと期限超過は各0件。証拠は `japanese/{baseline,groups}-direct-matrix/`、`japanese/groups-idle*-pixels.json`。

## 更新候補の回帰試験

`EditPosition.sgp` の通常操作で、音符選択、白鍵クリック、黒鍵クリックを確認した。時間は7,520 tick、位置線のX座標は551 ptを維持した。3状態それぞれで、以前のReskia候補と今回のピアノロール内324,480画素が全画素一致した。入力のハッシュも一致した。証拠は `key-position-groups-direct/`、`key-pixels.json` と `key-canvas-regression.json`。

強制失敗は最初のAppKitフレーム1回に限定した。明示的なJUCE描画からReskiaに復帰し、Chordmap Propertiesの名前入力・取消し・確定・Undo／Redo・保存・別起動を照合した。証拠は `recovery/events.txt`、`recovery/direct/{edit,reopened}/`。同じ候補の通常起動から書き出した先行9ケースの範囲WAV全18本は、前回の候補の各出力と全バイト一致した。証拠は `integrated-audio/comparison.json`。

横Pattern・縦Clock Time・Output Status・ContainerとToolGraphの編集と別起動・日本語Helpを同じ候補で再実行した。Sequence鍵盤、日本語ステータスバー、以下のプラグイン編集を加えた通常の14実行で描画名84件を識別した。観測した暗黙のJUCE描画・合成、バッキングの選択失敗と途中で途切れた描画行は各0件。証拠は `integration/results.tsv`、ケース別の画像と実行ログ、`integration/audit.json`。描画名の数と台帳の状態別受入はそれぞれ管理する。[以前の候補と同じ再試験ケース](macos-reskia-candidate-coverage-2026-11-29.md#同一候補の通常描画ログ)

合成VST3のProducer Parameter ProbeとProducer Editor Probeを、それぞれコピーした `Rack comparison.pro` に割り当てた。ホストの汎用エディターとプラグイン提供の専用エディターでProbe Levelを変更し、保存・別起動後に0.65を確認した。ホストの割当一覧と汎用スライダーはReskiaからAppKitへ提示し、専用エディターの内容はプラグイン側が描いた。検証用の一時インストールは終了後に退避した。証拠は `plugin/{parameter,dedicated}-direct/{edit,reopened}/` の画面・操作ログ・保存物。[プラグインの所有元と先行比較](macos-reskia-plugin-editors-2026-11-29.md)
