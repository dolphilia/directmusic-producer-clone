# GUI-03 Sequence PartのCCレーンと曲線

2026-11-11。原版DirectMusic Producer 5.3.0.900のSEG-08で観測した、空のCC要約、PBendとExpressionの同時表示、曲線とResetの編集、開閉・保存・再起動をMac Releaseで照合した。Macの入力は4/4のSegmentと2つのSequence Partを持つ合成Project。Macの画面は論理1280×828、Retina 2倍。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md) · [原版の2レーン表示](../../legacy/windows/docs/analysis/original-gui/figures/cc-36-expression-lane.jpg)

## 実装

- Partの下にCC要約を置き、空のときは `No CC Tracks` と表示する。右クリックからPBend、Mono AT、Poly AT、RPN／NRPN、番号付きCCを追加できる。RPN／NRPNはパラメーター番号を指定する。レーンを開いた状態で追加すると同じPartに積み重なり、どのレーンのマイナスからも要約に戻る。要約のダブルクリックでまとめて開く。
- レーンを選んで `Draw Curve` を実行し、ドラッグを離すと1回の履歴操作でSine曲線を保存する。右端のハンドルで終点の時刻と値を変える。選択中のレーンを淡黄色、選択曲線を赤、ほかの曲線を青で表示する。ノートとCCの選択、全選択の対象は個別に扱う。
- F11の曲線別Propertiesは `Curve(s)` と `Reset` の2タブ。時刻はトラックの拍子に基づくBar:Beat:Grid:Tick、Reset期間はticksで編集する。新規描画のResetは有効・値0で、期間には曲線終点からSegment末尾までの長さを設定する。無効化しても入力済みの値と期間を保持する。
- 追加した空レーンは旧再構築版と同じ `qCCL` に保存し、曲線は標準の `seqt/curl` を使う。原版の `psql/cvsu` は、観測形状に合う単一PChannel 1のPBend／Expressionに限って読む。未知のデータを保持する。PartとCCの開閉はMacの表示設定に保存する。[Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [Properties](../../apps/desktop/src/editors/ProducerProperties.cpp) · [Segment形式](../../modules/formats/src/segment_edit.cpp)

## Releaseでの照合

1. PChannel 1の `No CC Tracks` から追加ダイアログを開いた。RPN 0で `Pitch Bend Range` を確認し、Cancelで空のまま戻った。再度開いて初期選択のPBendを追加し、要約から展開した。
2. `Draw Curve` でPBendを0 → 6088のSineとして描いた。Resetを321、1536 ticksに変更し、無効化・再有効化して両値を確認した。Linearを選び、右端をドラッグして終点を3228 ticks、値2988に変更した。
3. 開いたPBendの下にExpressionを追加し、描画待機中にEscapeを押してから100 → 38のSineを描いた。Expression行のマイナスで両レーンが `PB, Expr` に戻り、要約のダブルクリックで両方を再表示した。
4. 3本目を追加してUndoし、再保存後のファイルが2本保存時と全バイト一致した。独立RIFF検査で、元の音符、TimeSig、PChannel 2のトラック、Segmentの他のチャンクが一致した。レーン2本と曲線2本は同じSequenceのPChannel 1に格納されていた。
5. 第1Partを閉じ、第2Partを開いてProjectを保存した。別プロセスで第2Partの空CC要約が表示された。第1Partを開くと2レーンの展開を復元し、Expressionレーンの全選択とF11、PBendのLinearとReset値を確認した。

| 保存した曲線 | 開始ticks | 長さticks | 始点 → 終点 | 種別 | Reset値・期間 |
| --- | ---: | ---: | --- | --- | --- |
| PBend | 1152 | 2076 | 0 → 2988 | Linear | 321・1536 ticks |
| Expression | 4032 | 1530 | 100 → 38 | Sine | 0・55878 ticks |

別起動から先頭再生し、48 kHz Core Audio callbackで最大振幅0.0638とStopを確認した。編集前後の同区間を48 kHz・16-bit stereo WAVに書き出し、左チャンネルの先頭36,000 framesが一致した。PBend区間の上向きゼロ交差は226 → 232、Expression区間のRMSは編集前の34.6%だった。音響録音・聴取は未実施。

DebugとReleaseのCTest各127件、core ASan／UBSanのCTest 126件が成功した。空レーン、Partごとの分離、既存レーンの重複追加、未知の `qCCL`、観測済み原版レーンの回帰を追加した。合成入力、RIFFとPCMの独立検査、表示設定、callbackとCTestのログは `local/evidence/gui03-cc/` に保存した。[回帰試験](../../tests/segment_edit_tests.cpp)

## 残る差

MacのRelease照合はコンテキストメニューから描画した。Insertキー入力は検証用のMac操作環境で送信できなかった。時刻は1欄で入力し、Reset期間はticksで表示する。原版の時刻欄の配置、ドラッグ中のポインターとプレビューの形、複数曲線の一括Properties編集は比較を継続する。CCを含むノート選択と貼付けの回帰、鍵盤試聴・縦ズーム、Tempoの同拍内選択と6/8・Gridの操作はGUI-03の残作業。[原版GUI照合計画](../plans/original-gui-fidelity-plan.md)
