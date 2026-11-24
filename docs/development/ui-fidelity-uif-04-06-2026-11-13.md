# UIF-04-06 横追従時のTempo・TimeSig・Band0

## 原版と比較条件

SEG-11の `play-natural-10` は最初に見える小節番号が7、`play-cursor-restored-01` は13。両画像でTempo行の左側に薄い `120.00`、TimeSig行の最初の小節線に薄い `6/8`、Bands行の左側に薄い `Band0` が見える。SEG-09図46の停止中の手動スクロールでは、小節番号12付近で薄い `96.50`・`4/4`・`Band0` を表示する。Transportは120 BPMで、ルーラーには6/8の小節と拍が出る。[原版の再生追従](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md#先頭からの再生テンポ画面の追従) · [原版の手動スクロール](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md#スクロール境界と保存) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-06/original.sha256)

UIF-04-05の2文書Projectを複製した。Segment1は20小節・48384 ticks、Tempoは0／4608／4908 ticksに120.00／96.50／120.00、TimeSigは0 ticksに4/4、9216 ticksに6/8。比較用のBand0は2304 ticksにある。原版の96 DPI・1280×752 pxに対し、MacはmacOS 15.6.1、1280×828 ptと900×828 pt、Retina 2倍。子窓を最大化し、Transport Optionsを表示して150 pt／4/4小節で照合した。[比較素材の生成](../../local/evidence/ui-fidelity/UIF-04-01/prepare.cpp) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-06/input.sha256)

## 修正とReleaseでの照合

修正前のMacは追従中も薄い `96.50` と `4/4` を表示し、Bands行の薄いラベルが欠けていた。再生に追従するTimelineでは、左側の画面外にある直近のTempoとTimeSigイベントを補助表示に使うようにした。追従を解除すると、UIF-03-29と同じ拍の代表Tempoと先頭のTimeSigに戻る。Bands行では、左側に隠れた直近のBandを同じ行に薄く描き、左端付近に表示中のイベントがある場合はそちらを優先する。[修正前の画面](../../local/evidence/ui-fidelity/UIF-04-05/ruler-detail.png) · [Timelineの描画](../../apps/desktop/src/editors/Timeline.cpp)

| 操作 | 1280 pt | 900 pt |
| --- | --- | --- |
| 停止中に左端を25820 ticksへ移動 | 薄い96.50・4/4・Band0 | 同じ表示 |
| 終盤で横位置を保ったまま追従を解除 | 左端26563.5 ticks。120.00・6/8から96.50・4/4に戻る | 左端32851.1 ticks。同じ切り替え |
| 曲末付近で追従を再有効化 | 左端27985.9 ticks。120.00・6/8・Band0 | 左端35768.3 ticks。同じ表示 |
| 自然終了後に終盤の左端へ移動 | 左端26564 ticks。96.50・4/4・Band0 | 左端32851 ticks。同じ表示 |

同じ左端でのオン・オフでは、Bands行とルーラーの小節線の画素が一致した。6/8の小節幅は112〜113 pt。左端0では120.00・96.50・4/4とBand0の明示イベントが通常色で表示され、左端9000 ticksでは第4小節の6/8が通常色で表示された。比較画像は左が1280 pt、右が900 pt。上から先頭、左端9000、左端25820、最初の横追従、終盤の追従、同じ左端で解除、再有効化、自然終了後の同じ左端。[Tempo・TimeSig比較](../../local/evidence/ui-fidelity/UIF-04-06/timing-comparison.png) · [Bands行の比較](../../local/evidence/ui-fidelity/UIF-04-06/band-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-06/observations.json)

## 受入と残差

追従中と停止中の薄いラベル、明示イベントとの切り替えを修正して受入。保存イベントとマップを照合すると、比較した終盤の位置では120 BPM・6/8・1拍3グリッドで、Bands行の有効イベントはBand0。合成素材のBand0にはPChannel 1の有効なパッチ割当がないため、原版のSequence行の楽器名はこの素材で照合していない。複数Bandや重複する複数グループの薄いラベルの選び方は原版で未観測。字形と濃さ、撮影時の横位置には差が残る。[保存データと有効値の検査](../../local/evidence/ui-fidelity/UIF-04-06/segment-context.log) · [UIF-03-29の手動表示](ui-fidelity-uif-03-29-2026-11-13.md)

48 kHzのCore Audio callbackで96.50 BPMの区間と120 BPMへの復帰を採取した。両幅で追従の解除・再有効化をまたいで同じ再生が続き、48384 ticks・31.5475625秒で自然終了した。非無音フレームは43,374でUIF-04-05と一致。Projectと両SGPは無変更保存前後で一致し、Segment1の全区間WAVと文書SMFは修正前後でバイト一致した。S2の範囲WAVとSMFも前回と一致。Release構成・ビルド・CTest 144件と候補ZIPの展開照合に成功した。実音の録音・聴取は未実施。[通常幅のcallback](../../local/evidence/ui-fidelity/UIF-04-06/main-series.jsonl) · [狭幅のcallback](../../local/evidence/ui-fidelity/UIF-04-06/narrow-series.jsonl) · [検査結果](../../local/evidence/ui-fidelity/UIF-04-06/verification.json) · [保存照合](../../local/evidence/ui-fidelity/UIF-04-06/resave-check.log) · [比較素材のWAV・SMF](../../local/evidence/ui-fidelity/UIF-04-06/segment-exports.sha256) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-04-06/s2.sha256) · [CTest](../../local/evidence/ui-fidelity/UIF-04-06/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-06/release.sha256)
