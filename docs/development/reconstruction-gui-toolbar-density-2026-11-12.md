# GUI-02A　共通画面とツールバーの密度

2026-11-12 JST。コミット `e48dba8d07ba373fe14b3741fbc44f5b54025c6b` のUI01にある原版5.3.0.900の通常・Synth追加・全表示を参照した。MacはApple M1 ProのReleaseで、Segment1の子窓を最大化し、PChannel 1・2を畳み、PChannel 10を選択して展開した。合成Projectは2本のSegmentで構成し、SEG-06に記録された4音のPChannel・音高・開始・長さと、Band0の位置を参照した。合成側には作成時のBand1もある。撮影原本と当時のProjectはWindowsローカルの記録を指すため、比較には同梱画像と保存値の記録を使った。[UI01の操作記録](../../legacy/windows/docs/analysis/original-gui/ui-01-view-toolbars.md) · [SEG-06の保存値](../../legacy/windows/docs/analysis/original-gui/seg-06-sequence-parts.md)

## 実装と比較

- Standardは新規・開く・保存、Cascade・横整列・縦整列を16論理ptのアイコンで並べた。Properties・拡大縮小・Treeはその右に置いた。TransportはPrimary、先頭／現在位置からの再生、録音、テンポ、速度の順。再生中は即時停止と境界停止のアイコンと読み上げ名に切り替わる。Beat・Bar停止とPanicも同じ段から使える。ボタン名、テンポ欄のアクセシビリティ名、ツールチップ、無効時の表示を確認した。[配置と操作](../../apps/desktop/src/Main.cpp) · [アイコン描画](../../apps/desktop/src/appearance/ProducerLook.cpp)
- Project Treeと作業領域の境界をx=220から184論理ptへ移し、ツリーの上を作業領域と揃えた。Elapsed／Offsetは右端の166論理ptずつを使う。最大化した子窓で、原版の第1小節の左線はx=274 px付近、Macはx=271 pt。両方とも第2小節以降の間隔は150。幅1280の通常・Synth追加・全表示で第1〜7小節の開始が見え、Mac内で各小節のx座標が一致した。[原版の通常表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-19-compact-segment.jpg) · [原版の全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg)

MacのPNGはアプリの内容領域を1×で撮影。原版の座標はWindowsのタイトルバーを含む画像の左上が原点。Macの全段はStandard、Transport、Transport Options、Secondary、Synth Status、Wave/MIDI Export。標準の幅ではSecondaryの行高が28 ptで、他の5段は30 pt。

| 表示 | 原版の段数と上端 | Macの幅・段数と上端 | Mac採取画像 |
| --- | --- | --- | --- |
| 通常 | 2段・y=105 px | 1280 pt・2段・y=84 pt | `01.png` |
| Synth Statusを追加 | 3段・y=135 px | 1280 pt・3段・y=114 pt | `02.png` |
| 利用できる全段 | 9段・y=315 px | 1280 pt・6段・y=202 pt | `03.png` |
| 最小幅の全段 | 追試項目 | 900 pt・Secondaryの横スクロール込みでy=213 pt | `04.png` |
| 最小幅でWAV収録とMIDI待機 | 追試項目 | 900 pt・収録段が折り返してy=243 pt | `05.png` |
| 通常へ戻した状態 | 2段・y=105 px | 1280 pt・2段・y=84 pt | `06.png` |

## 操作の回帰

- 同じプロセスでViewを切り替え、通常→Synth追加→全段でPChannel 10、最大化、左端0 ticksを確認した。900 ptでSecondaryの4枠目へ横スクロールできる表示を確認した。WAV収録とMIDI待機を重ねると `Discard MIDI Take` が次の行に移り、再生開始で有効になった。両収録を取り消して出力ファイルが残らないことを確認した。
- 先頭からの再生で、停止アイコン2種の名前が即時／境界停止へ変わり、即時停止後に元へ戻った。48 kHzのCore Audio callbackで非ゼロ出力6,687 frames、ピーク0.0600595。停止時のElapsed／Offsetはともに `00:00:02.197`。入力機器未選択の録音ボタンは無効。Core Audioの値はアプリのcallbackで採取した。
- 第2小節を左端の3,072 ticksに移し、Viewを通常の4項目へ戻しても左端・ズーム・PChannel 10の選択と展開が維持された。別起動でProjectを復元し、ツリーからSegment1を開くと同じ位置とPartが戻った。新規と開くのアイコンから各ダイアログを開いて取り消し、Save Fileを操作し、2文書で3種類の整列を起動した。Projectと子SGP 2本のSHA-256は一致した。

採取と再現資料は `local/evidence/gui02-density/`。`geometry.py` はPNGから作業領域上端と小節線のx座標を検査する。連続採取にはGUI-01と同じ方式の一時フックを用い、採取版と製品版のソース差をローカルに保管した。フックを外した製品Releaseで再起動と既存コマンドを確認した。製品のDebug／ReleaseはCTest各136件成功。

Macの全表示に残る3段はBookmarks、Output Status、DLS Conditions。対応する制作操作と一緒に追加し、GUI-07で全表示を再撮影する。ルーラー下の各レーンの選択・編集中の色・入力位置はGUI-03Aで続ける。今回の再起動はProjectとTimelineの復元を確認し、子窓はツリーから開いた。[照合計画](../plans/original-gui-fidelity-plan.md#共通画面と文書操作の追加照合)
