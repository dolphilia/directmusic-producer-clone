# GUI-07BのTimeline、選択、CC

2026-11-12（日本時間）。原版5.3.0.900のSEG-05・07・08を、Macの1280×800 ptの内容領域で照合した。4/4、1小節150 pt、PChannel 1のロールとPBend・Expressionを展開し、PChannel 2を畳んだ。入力は原版の撮影・保存値から作成した合成Project。修正前と後のReleaseで同じ入力と表示位置を使った。[原版のノート選択](../../legacy/windows/docs/analysis/original-gui/figures/cc-45-note-selection.jpg) · [原版のCC選択](../../legacy/windows/docs/analysis/original-gui/figures/cc-46-curve-selection.jpg) · [入力のSHA-256](../../local/evidence/r7-timeline/input.sha256) · [修正前](../../local/evidence/r7-timeline/candidate-before.sha256) · [修正後](../../local/evidence/r7-timeline/candidate.sha256)

| 状態 | 原版観測 | Macでの変更と確認 |
| --- | --- | --- |
| 小節・拍・グリッド | 小節は濃く、拍は紫、細分は淡い紫。折り畳んだSequenceには拍まで見える | 修正前の薄い灰色のグリッドから3段階に分けた。ロールとCCでは細分まで、ルーラー、TimeSig、折り畳んだSequenceでは拍まで描く。CC間とロール端を濃い境界線で分けた。[6/8のMac画面](../../local/evidence/r7-timeline/proof/18-compound-scroll.png) |
| 選択 | 空セルを選ぶとロールが薄黄色、ルーラーの範囲は黒で小節番号は白 | 空セルから音符を追加せず、ルーラーの範囲だけを黒く反転する。明るい拍線で範囲内の位置を追える。空セル選択時のロール、Shift＋右で範囲を維持する動作、編集位置と再生位置の色を確認した。[空セル](../../local/evidence/r7-timeline/proof/02-empty-cell.png) · [ルーラー範囲](../../local/evidence/r7-timeline/proof/03-ruler-range.png) |
| PBendとExpression | PBendの塗りはゼロ線、Expressionの塗りは下端を基準とする。曲線の値域を矩形で示し、選択した曲線は赤 | 修正前の淡い塗りを濃くし、値域の枠を描く。PBend選択時は当該レーンを黄から白へ変化させ、曲線を赤、Expressionを青で表示する。上下レーンを同時に開いても選択は独立する。[MacのPBend選択](../../local/evidence/r7-timeline/proof/14-pbend-selection.png) |

Macで採用した近似（I）は、1 ptの小節・拍線を色の強さで区別し、選択した曲線に編集可能な開始・終了の2点を示すこと。原版画像で見える値域枠の他の小さな印は、操作が確認できた資料が得られたときに照合する。ノートの中央と左右端は既存のカーソル形状で見分けられる。[原版のPBend端点ドラッグ](../../legacy/windows/docs/analysis/original-gui/figures/cc-26-pbend-handle-drag.jpg) · [Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp)

## 入力と保存の照合

- 検証専用ビルドでは、JUCEのTimelineが受け取るマウスとキーの処理へ直接入力した。4/4では縮小して左端113 ticksとした。6/8・1拍3分割では同じ左端から、グリッド256、拍384、小節2304 ticksの線を内容領域のx＝278、285、378 ptで確認した。ルーラーとロールで各線の直前と線上をクリックし、前のグリッドと線上のtickがそれぞれ選ばれた。CCでも線上で同じtickを選べた。最小ズームで拍と小節が同じ列に重なる場合は、小節線が右端まで残った。[検証専用ビルドの手順](../../local/evidence/r7-timeline/build-proof.py) · [入力と画像の照合](../../local/evidence/r7-timeline/verified.json)
- ノートの中央と左右端、PBendの両端、Expressionの右端を操作した。ドラッグ中のEscとその後のマウス解放で、文書、履歴、revisionは変化しなかった。各確定とUndoの後にRIFFを照合した。製品用Releaseではノート中央とPBend右端をドラッグし、Undo／Redo、PropertiesとSave File、Projectの保存を確認した。ノートはD5からMIDI 63、logical timeは3072から3456、offsetは576、durationは959 ticks。PBendはlogical time 1152、offset −5、開始値0を保持し、durationは2376から2642 ticks、終端値は3071から1743になった。Expression、PChannel 2、その他のRIFFデータは一致した。[照合スクリプト](../../local/evidence/r7-timeline/verify.py) · [保存したSegment](../../local/evidence/r7-timeline/edit/Gesture%20Segment.sgp)
- GUIのSMF書き出しでは、ノートの実時刻が3648〜4607から4032〜4991 ticks、PBend終端／リセットが3523／5059から3789／5325 ticksになった。ExpressionとPChannel 2のイベントは一致した。別プロセスで保存済みProjectを開き、0〜6144 ticksを48 kHz・ステレオのWAVに書き出した。同一入力の修正前後は192,000 framesが全バイト一致した。編集後はframe 114,001〜156,687のうち42,669 framesに差が出た。[編集前SMF](../../local/evidence/r7-timeline/before.mid) · [編集後SMF](../../local/evidence/r7-timeline/edit/edited.mid) · [書き出しの照合](../../local/evidence/r7-timeline/verified.json)
- 製品用ReleaseはMac内蔵出力48 kHz／256 framesのCore Audio callbackで非ゼロ44,060 framesを生成し、Stop後はpeak 0を記録した。音響録音・聴取はR0-04に残る。Debug／Releaseの構成済みビルドとCTest各143件が成功した。[Core Audio診断](../../local/evidence/r7-timeline/edited-live.json) · [Debug](../../local/evidence/r7-timeline/debug-ctest.log) · [Release](../../local/evidence/r7-timeline/release-ctest.log)

GUI-07Bの次はPropertiesの時刻欄とTransportを2文書で照合し、続いてBand子窓を確認する。[残る照合と受入](../plans/original-gui-fidelity-plan.md#優先して詰める差)
