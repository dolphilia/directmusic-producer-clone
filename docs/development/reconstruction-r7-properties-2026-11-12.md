# GUI-07BのProperties入力とTransport

2026-11-12（日本時間）。原版5.3.0.900のSEG-10／11を参照し、合成ProjectのSegment1とSegment2で照合した。Segment1は最初の3小節が4/4、第4小節から6/8・3分割、全20小節で音符はMIDI 60。Segment2は4/4で音符はMIDI 67。Macでは1280×800 ptの内容領域で子窓を最大化し、同じ入力を別々の作業コピーにした。[原版の入力と選択](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md) · [原版のTransport位置](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md) · [入力の生成](../../local/evidence/r7-properties/fixture.cpp) · [入力のSHA-256](../../local/evidence/r7-properties/input.sha256)

## Propertiesの操作と保存

| 操作 | Macでの結果 |
| --- | --- |
| Start atのBarの上矢印を押し、Tabで移動 | 修正前は移動後も前の欄に薄紫色の文字選択が残った。修正後は移動先の欄だけが選択色になった。Barを2にし、Beat、Grid、TickへTabで移動しながら2、2、7を入力。Returnの後もTickにフォーカスが残った。[原版のBeat選択](../../legacy/windows/docs/analysis/original-gui/figures/props-04-start-tab.jpg) |
| Lengthの21小節を取り消す | Length 20 Barsと先に確定したStart at 2:2:2:7を保持。保存した `segh` はlength 48,384、start 4,039 ticks。 |
| Repeatと時間方式を切り替える | Repeat 0ではMusic Timeの端点とResetは無効。Repeat 1にすると有効。開始を第2小節、終了を第4小節に設定し、InfiniteとClock Timeを順にオンにした。Clock Timeの欄が有効な間はMusic Timeの欄が無効。両方をオフに戻すとRepeat 1、開始3,072、終了9,216 ticksを保持した。[原版のClock Time切替](../../legacy/windows/docs/analysis/original-gui/figures/props-11-clock-loop-on.jpg) |
| 子窓をSegment1にしたままTreeでSegment2の論理ノードを選ぶ | タイトルと表示中の編集窓はSegment1。次回PrimaryとF11で開いたPropertiesはSegment2になり、Loopタブを維持した。SegmentタブでStart atのBarを2にして⌘Sを押すとSegment2の開始だけが3,072 ticksになった。PropertiesをF11で閉じると、同じ子窓を表示したままPlay From StartでSegment2を再生した。[原版の対象切替](../../legacy/windows/docs/analysis/original-gui/figures/props-23-tree-target-segment2.jpg) |

保存した2文書は `segh` 以外のチャンクが入力と一致した。Segment1の `segh` はClock Time切替を通したため56から64 bytesになった。別プロセスでSegment1のStart at、Length、Loopを読み戻し、2文書とProjectのSHA-256は一致した。Macの浮動ウィンドウとInitial Tempo欄を使い、文字選択をフォーカス中の数値欄に揃えた。[Propertiesの実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [最終の保存値](../../local/evidence/r7-properties/verified.json) · [保存後のSHA-256](../../local/evidence/r7-properties/final.sha256)

## ElapsedとOffsetを演奏収録に照合

同じReleaseのWave/MIDI Export Toolbarで、Segment1をStart atの4,039 ticksから2回再生した。最初はLoop Endの第4小節で停止。2回目はLoop Startへの折返しを画面で確認して次の小節を予約し、第3小節で停止した。WAVの収録開始から再生開始までの無音を分け、MIDIの時刻と音符間のPCMフレーム数を比較した。

| 確認した停止 | 画面 | SMFとWAV |
| --- | --- | --- |
| Loop Endで停止 | 9,216 ticks、Elapsed 3.370秒／Offset 6.000秒 | SMFの終端5,177 ticks。3音を収録し、WAVの発音間隔は各48,000 frames。 |
| 折返し後の小節で停止 | 6,144 ticks、Elapsed 5.370秒／Offset 4.000秒 | SMFの終端8,249 ticks。折返しで同じ区間の2音が続き、WAVの発音間隔は各48,000 frames。最初の発音から3秒のPCMは両方の収録で一致した。 |

Core AudioはMac内蔵出力48 kHz／256 framesで動作し、停止後はpeak 0を記録した。音響録音・聴取はR0-04に残る。従来のS2で照合したTransition・共有時計の収録は対応する記録を参照する。修正後のDebug／ReleaseのCTestは各143件成功した。[候補のSHA-256](../../local/evidence/r7-properties/candidate.sha256) · [実機のcallback診断](../../local/evidence/r7-properties/final-live.json) · [収録の独立照合](../../local/evidence/r7-properties/verified.json) · [従来のS2収録](reconstruction-r7-s2-2026-11-12.md) · [Debug](../../local/evidence/r7-properties/debug-ctest.log) · [Release](../../local/evidence/r7-properties/release-ctest.log)

GUI-07BはBand子窓の列幅、前面化と編集対象の照合へ進む。[Band子窓の比較と受入](../plans/original-gui-fidelity-plan.md#優先して詰める差)
