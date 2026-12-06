# 横Timelineの開いたCC・Tempo・TimeSig

2026-12-03（日本時間）。開いたSequenceのCCレーン、Tempo、TimeSigの本体から試験切替を外し、標準起動でReskiaの専用面に描く。既存のトラック座標、曲線入力、同拍内の切替、グループ別拍子を使う。[描画と入力](../../apps/desktop/src/editors/Timeline.cpp)

先行のarm64実行ファイルは `53f8af5f96e688ea4be66275594177808413d2a26a1cbc104ceb316f2c57b33b`。署名済みZIPから展開した今回は `9b4da36d9faf163f4c41f5e464065e3bf13825553987a4c9dd9c0a8bc9f920c4`、ZIPは `6648ef5ff03b9c19c39cf2e5cf6119019abc717b9a8ac86d7ac879583a615702`。標準160件と比較159件のCTestが通過した。CT2000X8への転送前後で候補257ファイルと証拠476ファイルを照合した。[候補](../../local/juce-retirement-dec01/horizontal-cc-timing-signed.oWVl8S/) · [保管台帳](../../local/external-storage/juce-retirement-horizontal-cc-timing-2026-12-03.tsv)

英語1280 pt・2×で、先行は各切替を有効にし、今回の候補は通常起動した。`Curve Proof.sgp` のPBendの右端をドラッグし、Escでの取消し、確定、Undo／Redo、ズームとCCの開閉、保存と別起動を確認した。保存SGPと専用PNGは先行と全バイト一致した。独立読み取りで曲線の長さが2,076→2,640 tick、終値が11,180→14,661になり、Expression、開始位置とReset期間を保持した。[CCの操作](../../local/juce-retirement-dec01/horizontal-cc-timing-accepted.9b4da36d/cc/signed/) · [保存値とWAV](../../local/juce-retirement-dec01/horizontal-cc-timing-accepted.9b4da36d/cc/)

`Tempo Boundary.sgp` で同拍内の96.50と120.00を切り替え、111.75を入力して保存・別起動で確認した。最初の拍子を3/4へ変更し、取消しと履歴を照合した。`Meter Groups.sgp` では第1グループの6/8と第2グループの5/8の表示と横スクロール時の継承を確認し、第2グループを7/8へ編集して保存・別起動した。先行と保存SGPが一致し、実画面のTempo 57,960画素、両グループ各74,060画素も一致した。[Tempoと拍子の実画面・保存値](../../local/juce-retirement-dec01/horizontal-cc-timing-accepted.9b4da36d/timing/) · [比較結果](../../local/juce-retirement-dec01/horizontal-cc-timing-accepted.9b4da36d/proof-values.txt)

3素材の範囲WAVは編集前後でそれぞれ先行と全バイト一致した。48 kHzのCore Audioでは、CCが1,475 tick時点で39,566の非ゼロフレーム、Tempoが5,243 tick時点で120,471の非ゼロフレームを記録した。どちらも再生から停止まで、監視・経路の欠落と音声処理の期限超過の計数は0件だった。CC見出しと閉じたCCの要約、位置線の旧下地を次に扱う。[音声と画素比較の集計](../../local/juce-retirement-dec01/horizontal-cc-timing-accepted.9b4da36d/proof-values.txt)
