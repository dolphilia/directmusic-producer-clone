# GUI-07BのBand子窓

2026-11-12（日本時間）。原版5.3.0.900のSEG-09を参照した。Macでは保存値を再現したBand Studyを1280×800 pt、Retina 2×、子窓最大化で開いた。PChannel 1はOrgan 1、2は灰色のPiano 1、10はRoom。格子ではPan 92、Volume 92のPChannel 1と中央のPChannel 10を確認した。[原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md) · [原版の再読込](../../legacy/windows/docs/analysis/original-gui/figures/timed-94-restored-band.jpg) · [入力のSHA-256](../../local/evidence/r7-band/input.sha256)

| 比較箇所 | 原版 | 修正前のMac | 修正後のMac |
| --- | --- | --- | --- |
| PChannel表 | 子窓上部、約410 px幅、行間18 px | 上に操作ボタンがあり、約414 pt幅、行間22 pt | 上端近くに410 pt幅、行間18 pt。白地、青灰色の選択、割当済みの楽器を太字で表示 |
| 格子とマーカー | 表の横に約300×236 px。8 px前後の格子、交差線と小さなマーカー | 308×206 pt。PChannel 2と10が重なると、手前の10を押しても2が選ばれる場合があった | 300×236 pt、8 ptの格子。マーカーを格子内に収め、描画と同じ前後関係で選択する |
| 狭い子窓 | 撮影は最大化状態 | 横幅と高さに応じて格子・操作ボタンの領域が縮んだ | 900 ptの本体で親と左右に並べると表と格子が上下に並ぶ。スクロールしてPChannelとDLSの選択を開き、両方の取消しを確認 |

Macでは、Pan／Volumeの読取値とDLS Download Keys、割当・Propertiesへのボタンを表と格子の下に置いた。比較用のPNGは同じ埋め込みDMBDを取り出し、両候補で単独Bandとして開いて採取した。子窓の開閉と親への復帰は所有Segmentの通常画面で確認した。[変更前の表と格子](../../local/evidence/r7-band/before.png) · [変更後の表と格子](../../local/evidence/r7-band/after.png) · [実装](../../apps/desktop/src/editors/BandEditor.cpp)

## 編集と再演奏

- Bands行から子窓を開き、重なった中央のマーカーを選んでF11を押すとRoomが表示された。PChannel 1を右下へドラッグして `Pan R39 Vol 80` にし、Undoで `R29 Vol 92`、Redoで編集値へ戻した。PChannel 10の楽器メニューから同じBandのRoomを開き、子窓を閉じると元のSegmentとPartに戻った。
- 親で保存した `bins` の差分はPChannel 1のpan 92→102とvolume 92→80の2バイト。Bandの論理／実時刻2304／2303 ticks、PChannel 2・10、鍵盤範囲、他のトラックは一致した。ZIPから展開した別プロセスでPChannel 1のPanとVolume、親のRoomと打楽器名を確認した。[親に戻った状態](../../local/evidence/r7-band/parent-room.png) · [保存と演奏の照合](../../local/evidence/r7-distribution/verified.json)
- 48 kHzの範囲WAVは、同じ入力を変更前後で書き出した192,000 framesが全バイト一致した。編集後はBand適用後の音符区間にだけ差が生じた。外部DLSのRoomを持つ別の合成入力では既存の96,000 framesと全バイト一致し、打楽器音源の発音を照合した。別プロセスのCore Audio callbackでは48 kHz／256 framesで18,718の非ゼロframesを生成し、Stop後のpeakは0だった。原版のGM音源との音色比較と音響録音・聴取は未実施。[外部DLSの試料と基準](reconstruction-gui-band-playback-2026-11-12.md) · [展開後のCore Audio診断](../../local/evidence/r7-band/reopened-live.json)

Debug／ReleaseのCTestは各143件成功した。[Debug](../../local/evidence/r7-band/debug-ctest.log) · [Release](../../local/evidence/r7-band/release-ctest.log)
