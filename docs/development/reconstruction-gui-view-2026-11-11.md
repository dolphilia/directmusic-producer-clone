# GUI-02 View・Project Tree・文書整列

2026-11-11 JST。原版 DirectMusic Producer 5.3.0.900 の UI01、SEG-02、SEG-10 の撮影と操作記録（O）を、Apple M1 Pro・macOS 15.6.1のRelease（L）と照合した。比較用のProjectは[GUI-01の合成入力](reconstruction-gui-baseline-2026-11-11.md)のコピーを使った。[ツールバーの原版観測](../../legacy/windows/docs/analysis/original-gui/ui-01-view-toolbars.md) · [文書整列の原版観測](../../legacy/windows/docs/analysis/original-gui/seg-02-mdi.md) · [Propertiesと対象切替の原版観測](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md)

## Viewと保存

既定のViewはProject Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目。StandardとTransportが各1段を使う。Viewのチェックで各段を独立して表示し、幅が足りないと行を送る。PropertiesはF11、Project TreeはShift+F11でも表示を切り替える。設定は `~/Library/Application Support/DirectMusic Producer/View.settings` に保存する。検証時は `--ui-settings` で別の絶対パスを指定した。[本体実装](../../apps/desktop/src/Main.cpp) · [設定と診断引数](building.md)

Macの現行機能に対応する追加段はTransport Options、Secondary Segment Toolbar、Synth Status、Wave/MIDI Export Toolbar。Synth Statusではcallbackの処理時間をバッファ周期に対する割合で示し、現在・ピーク発音数、バッファサイズ、Core Audioが報告する出力レイテンシーを表示する。Resetは次のcallbackからSynth Statusのピークを集計し直す。範囲WAV書き出しが実行中の場合は、ツールバーの表示設定にかかわらず進捗と取消しを表示する。[音声計測の実装](../../modules/engine/src/audio_player.cpp) · [補助ツールバーの原版資料](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md)

保存したPNGは1280×800、タイトルバーを除く内容領域を1×で採取した。Mac側の測定値は同じX座標で背景が作業領域に変わるY座標。原版画像は1280×752で、原版側の計測値にはタイトルバーが含まれる。

| 表示 | Macの段数・作業領域上端 | Mac画像 | 原版参照 |
| --- | --- | --- | --- |
| 通常 | 2段・y=84 | `01-compact.png` | [2段の原版画面](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-19-compact-segment.jpg) |
| Synth Statusを追加 | 3段・y=114 | `02-synth-only.png` | [Synth Statusの原版画面](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-21-show-synth.jpg) |
| Macで利用できる全段 | 6段・y=204 | `03-all-available.png` | [9段の原版画面](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) |
| 通常に戻して再起動 | 2段・y=84 | `04-compact-reopened.png` | [再起動後の原版画面](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-27-reopened-segment.jpg) |

Releaseの画面で、Part 2とTimelineの左端3,072 ticksを選び、Synth Statusだけを追加してから全段を表示した。Part、左端、縦スクロール値43が維持された。Standard・Transport・Tree・Statusの個別表示と再表示も確認した。全段の状態と通常に戻した状態をそれぞれ別プロセスで復元した。最初と再起動後の通常表示PNGはSHA-256が一致し、Projectと子SGP 2本も照合の前後で一致した。

## ツリー・Properties・再生対象

ファイル行と内側の文書行を作り、ファイルの展開と文書エディターを開く操作を分けた。内側のSegmentを選ぶとPropertiesと次回のPrimaryを切り替える。演奏中のPrimaryは、停止または既定の演奏終端まで継続する。文書行に対応するPropertiesにはSegment、Loop、Info、Boundaryの4タブを表示する。Segment間で共通のタブを維持し、Timelineの編集対象ではイベントやTrackのページも利用できる。[本体実装](../../apps/desktop/src/Main.cpp) · [Propertiesの実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

- F11でPropertiesを表示し、Segment1のBoundaryを開いて再生。ファイル行を展開して内側のSegment2を選んでも、エディターはSegment1のPart 2を表示し、Statusは `Playing Segment1 … Next: Segment2`。Boundaryを保ったままPropertiesの対象が切り替わり、Segmentタブで64,512 ticksを確認した。停止後の次回の先頭再生はSegment2。
- Segment2をダブルクリックして2文書を開き、Tile Horizontally、Tile Vertically、Cascadeを操作した。上下一列、左右一列、前面のSegment2と背後のSegment1の重なりを確認した。Segment1は第2小節、Segment2は第1小節を左端に保った。
- 900×606論理ptのウィンドウ全体で、全段の右端のPanicと各段の操作を確認した。同じ再生中にPlay Cursorをオフにすると赤い演奏線だけが消え、青い編集位置と演奏時刻の進行は継続した。書き出し段のAudioボタンから範囲指定を開いて取り消した。

## 発音・回帰

Synth Statusを表示した状態で、停止時のVoices 0、演奏中のVoices 2、停止後のPeak 3、Reset後のPeak 0を確認した。出力はMacBook Proのスピーカー、48 kHz、512 framesで、デバイス報告のLatencyは28.0 ms。 `--monitor-probe` で非ゼロのピーク0.141486を記録した。別の10秒の負荷試験では48 kHz・256 frames・64発音、480,000 frames、1,875 callbacks、4回の編集、callback処理超過0件。音響録音とドライバーのxrun計測は未実施。

Debug・ReleaseのCTest各125件、core ASan／UBSanのCTest 124件が成功した。PNG、View設定、ハッシュ、Core Audio記録と負荷試験は `local/evidence/gui02-view/`。 `geometry.py` でPNGの作業領域上端を再計測できる。

## 残る照合

Bookmarks、PChannel別Output Status、DLS ConditionsはViewで未対応として表示する。Secondary段は現行の1選択欄を使い、複数枠のGUIはGUI-04に残る。Synth Statusにメモリ使用量とピーク時刻の表示が残る。書き出し段は範囲WAV・SMFへの入口で、演奏収録はGUI-04に残る。Propertiesの浮動とF11後のフォーカス、子ウィンドウの最小化／復元、前回Projectと編集表示の復元はGUI-02で続ける。今回の別起動では `--open` で入力を明示した。[照合計画](../plans/original-gui-fidelity-plan.md)
