# Style SettingsとPattern／Motifの入力描画

Style Settings、Pattern／Motifの共有フォームと、StyleのツールバーにあるTempo欄の文字・選択・キャレットを既存のReskia切替に接続した。各欄は従来のレイアウト、フォーカス、検証、履歴を使う。設定の再読込でフォームの行が作り直される場合も、行を生成する箇所で同じ描画を設定する。[共有フォーム](../../apps/desktop/src/editors/StyleEditor.cpp#L101) · [ツールバーのTempo欄](../../apps/desktop/src/editors/StyleEditor.cpp#L328) · [前回の一覧とMotif試験](macos-reskia-style-designer-2026-11-29.md)

ベースコミットは `d9ecc76d24957baf4ba44a608b47870a14746811`。通常構成とReskia構成のarm64 ReleaseでCTestは各159件成功した。署名を検証して展開したZIPのSHA-256は `d08e14cab390ee9a40fe97024b2c8c72047f4e744c48bc1bc6dd5b3e740eb294`、実行ファイルは `17b7d38da0e2fe1c672ec8ed080751c9e5fbda01192d2d55b345cee77723bcdf`。証拠は外部ディスクの `scratch/reskia-style-input.q3zghI/` に保管した。候補と今回変更したソースのハッシュは `candidate.sha256` と `source.sha256`。

## 同一候補での実機比較

英語、1280 pt、2倍で `Style Designer Study.pro` を方式ごとの作業コピーから開いた。Styleの素材 `Heartland Study.stp` のSHA-256は `2d1c4368c5be835773bffe3cd9fdb11c01f381c40a8a4c5dbc76a1a68313c685`。

1. Style SettingsのTempoで112.000から116.125を仮入力し、Cmd+Aで選択、右矢印でキャレットへ移動し、Escで112.000に戻した。115.500をReturnで確定し、保存・Undo／Redoを照合した。ツールバーの上スピンで116.50に進み、Undoで115.50に戻った。
2. Style一覧でPattern Aを開き、プロパティ選択からPatternを表示した。名前の仮入力・選択・Escの後、`A Paint Probe` を確定し、保存・Undo／Redo・別起動で復元した。
3. 同じ別起動でaccordion MotifのPartを展開し、PartページでPart Nameを仮入力・選択した。Escで `accordion Part` に戻り、操作前後の入力ファイルのハッシュが一致した。

両方式で、対象コントロールの値・有効状態・AX矩形が照合対象の全場面で一致した。Styleの選択欄では13,440画素中468画素、離れた右辺の7,680画素では0画素が異なった。比較画像でPattern／Motifの選択範囲と枠の位置を照合し、主に文字の輪郭に差が見えた。通常のReskia試行では入力欄からAppKitバッキングへの描画を確認し、観測したJUCE描画・再描画・合成は各0件だった。条件と証拠は `{legacy,direct}-run/`、`controls.diff`、`pixels.json` と画面別の切り抜き画像。

独立したRIFF読み取りで、Styleの確定時は `styh` のテンポ、Patternの確定時は対象 `pttn` の `UNAM` だけが変わったことを確認した。保存STPのSHA-256は `9ca3889e78aaa673cee11a3a503a2e64653d78ffaf642523ff4a2bfc28b3a304`。Projectの変更は該当STPのファイル日時とサイズで、実ファイルの値に一致し、他の参照と素材は保持された。各操作の保存値と比較は `verify.py` と `verified.json`。

## 再生と描画面の復帰

両方式の別起動でaccordion Motifを再生した。実機Core Audioは48 kHz、試聴サンプル61,031フレーム、ピーク0.02420076、3,072 tick・約2.078秒で自然終了し、外部コールバックの欠落・期限超過・ルーティング欠落は各0件だった。終了判定後の残響が1e-7以下になった時点を採取した。`{legacy,direct}-run/reopened/playback.json` を参照。

同じ展開候補の最初の描画面確保を強制的に失敗させた。明示的なJUCE再描画が1回あり、同じ起動中にReskiaバッキングへ復帰した。その後に実行したテンポとPattern名の編集・Undo／Redo・保存・別起動、Motif試聴は通常試行と一致した。`recovery-events.txt` と `direct-recovery/` を参照。

同じ展開候補の範囲WAV 9ケースを両方式で再実行した。外部Style Trackおよび内蔵Patternを含む全18本が先行候補と全バイト一致し、入力のハッシュも保持された。これは既存範囲書き出しの回帰で、accordion Motifの音声は上記の実機コールバックで照合した。各入力・出力の条件とハッシュは `integrated-audio/comparison.json`。

実機ではNSScreenにEV2785の1画面だけが列挙された。論理1920×1080 pt、バッキング倍率2の観測を `physical-displays.json` に記録した。倍率の異なる物理画面間の移動と、展開候補で全対象面を通常表示する統合ケースに引き継ぐ。

## 次に着手するChordmap Properties

同じ候補で `Chord Edit.pro` のTreeから `C to G.cdp` をダブルクリックし、F11でChordmap Propertiesを開いた。Chordmap Nameに `Chordmap Paint Probe` を仮入力・選択し、Esc後に `C to G` と元の矩形へ戻った。操作前後の全素材ハッシュは一致した。初回の操作、画像、ハッシュは `chordmap-next/`。次は [Chordmap Name](../../apps/desktop/src/editors/ProducerProperties.cpp#L1044) に共通の文字描画を接続し、Returnとフォーカス移動での確定、Undo／Redo、保存と別起動を比較する。
