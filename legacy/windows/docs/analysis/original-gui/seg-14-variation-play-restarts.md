# SEG-14　Pattern Part の Play 3方式と起動直後の Reset

[調査計画](README.md) · [同一起動中の Play と有限ループ](seg-14-variation-play-modes.md) · [in order from first の別起動](seg-14-variation-reset-restart.md) · [試験素材](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/fixture.json) · [MIDI の全イベント](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/measurements.json)

2026-11-16（日本時間）、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の作業用コピー。画面は **1166×352 px**。スクリーンキーボードの下で撮影した。青い光と太い矢印は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。MIDI を採る間だけ **Wave/MIDI Export Toolbar** をオンにし、Alternate Tempo は x100%。

## Play と Reset だけを変えた素材

**RestartMode** は3小節、1/4、1拍4グリッド、100 BPM。C メジャーを保持し、Repeat は0。内蔵の Pattern と Part は各1小節。Variation 1〜4 の条件と表示をオンにし、1件ずつのノートをキー60・64・67・72で区別した。PChannel 11、Velocity 88。SGP の差分は PartRef の **Play** と Pattern の **Reset Variation Order on Play** に対応する2か所。同じ Play で Reset のオン・オフを比べるペアは Reset の1バイトだけが異なる。 [素材生成と差分の照合](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/prepare_play_restarts.py)

起動順は A01〜A06 と逆順の B01〜B06。各回で起動前の Producer が0件、起動後に調査用コピー1件と PID・ウィンドウ ID が一致することを確認した。A02 は起動直後に x100% が残ったため、Project を開く前に x50% へ戻した。指定の Project を開き **RestartMode** を前面にして、全試行の再生速度を x100% にそろえた。MIDI を待機させ、**Play From Start** を続けて4回押し、毎回自然終了を待った。各回の3音の Note On は192・960・1728 Tick、同じ Variation だった。表の番号から個別の MIDI を開ける。

Properties は再生の採取後に開いた。**Part** タブの Variations に Play と Lock ID、**Pattern** タブに Reset がある。Lock ID は全条件で None。 [画面の番号とチェック欄の測定](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/frames.json)

![A01。Project を開く前の調査用コピー](figures/var-play-rst-01-a01-launch-idle-0.jpg)

![RestartMode。先頭小節の Pattern と第2・3小節の反復表示](figures/var-play-rst-02-a01-segment-0.jpg)

![採取時に使う Wave/MIDI Export Toolbar の項目](figures/var-play-rst-03-a01-export-view-1.jpg)

![最初の MIDI の出力先を指定して待機](figures/var-play-rst-04-a01-01-armed-0.jpg)

![自然終了。Transport が停止時の表示に戻る](figures/var-play-rst-05-a01-01-end-0.jpg)

![A01。Part タブの in order from random](figures/var-play-rst-06-a01-part-tab-1.jpg)

![A01。Pattern タブの Reset オフ](figures/var-play-rst-07-a01-pattern-tab-1.jpg)

![A02。Part タブの in order from random](figures/var-play-rst-08-a02-part-tab-1.jpg)

![A02。Pattern タブの Reset オン](figures/var-play-rst-09-a02-pattern-tab-1.jpg)

![A03。Part タブの with no repeats](figures/var-play-rst-10-a03-part-tab-1.jpg)

![A03。Pattern タブの Reset オン](figures/var-play-rst-11-a03-pattern-tab-1.jpg)

![A04。Part タブの with no repeats](figures/var-play-rst-12-a04-part-tab-1.jpg)

![A04。Pattern タブの Reset オフ](figures/var-play-rst-13-a04-pattern-tab-1.jpg)

![A05。Part タブの by shuffling](figures/var-play-rst-14-a05-part-tab-1.jpg)

![A05。Pattern タブの Reset オフ](figures/var-play-rst-15-a05-pattern-tab-1.jpg)

![A06。Part タブの by shuffling](figures/var-play-rst-16-a06-part-tab-1.jpg)

![A06。Pattern タブの Reset オン](figures/var-play-rst-17-a06-pattern-tab-1.jpg)

## 初回と再試聴

| 起動 | Play | Reset | PID | 初回 | 2回目 | 3回目 | 4回目 |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| [A01](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/inputs/A01/PatternExtra/RestartMode.sgp) | in order from random | オフ | 17804 | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A01-01.mid) | [4](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A01-02.mid) | [1](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A01-03.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A01-04.mid) |
| [A02](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/inputs/A02/PatternExtra/RestartMode.sgp) | in order from random | オン | 1708 | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A02-01.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A02-02.mid) | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A02-03.mid) | [4](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A02-04.mid) |
| [A03](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/inputs/A03/PatternExtra/RestartMode.sgp) | with no repeats | オン | 11528 | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A03-01.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A03-02.mid) | [4](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A03-03.mid) | [1](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A03-04.mid) |
| [A04](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/inputs/A04/PatternExtra/RestartMode.sgp) | with no repeats | オフ | 18252 | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A04-01.mid) | [4](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A04-02.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A04-03.mid) | [1](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A04-04.mid) |
| [A05](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/inputs/A05/PatternExtra/RestartMode.sgp) | by shuffling | オフ | 2836 | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A05-01.mid) | [4](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A05-02.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A05-03.mid) | [1](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A05-04.mid) |
| [A06](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/inputs/A06/PatternExtra/RestartMode.sgp) | by shuffling | オン | 17132 | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A06-01.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A06-02.mid) | [4](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A06-03.mid) | [4](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/A06-04.mid) |
| [B01](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/inputs/B01/PatternExtra/RestartMode.sgp) | by shuffling | オン | 7424 | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B01-01.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B01-02.mid) | [4](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B01-03.mid) | [4](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B01-04.mid) |
| [B02](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/inputs/B02/PatternExtra/RestartMode.sgp) | by shuffling | オフ | 9904 | [1](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B02-01.mid) | [4](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B02-02.mid) | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B02-03.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B02-04.mid) |
| [B03](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/inputs/B03/PatternExtra/RestartMode.sgp) | with no repeats | オフ | 6220 | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B03-01.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B03-02.mid) | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B03-03.mid) | [1](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B03-04.mid) |
| [B04](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/inputs/B04/PatternExtra/RestartMode.sgp) | with no repeats | オン | 19024 | [1](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B04-01.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B04-02.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B04-03.mid) | [1](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B04-04.mid) |
| [B05](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/inputs/B05/PatternExtra/RestartMode.sgp) | in order from random | オン | 18088 | [1](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B05-01.mid) | [1](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B05-02.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B05-03.mid) | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B05-04.mid) |
| [B06](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/inputs/B06/PatternExtra/RestartMode.sgp) | in order from random | オフ | 16600 | [1](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B06-01.mid) | [2](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B06-02.mid) | [3](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B06-03.mid) | [4](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/midi/B06-04.mid) |

12回の別起動の初回は **Variation 3 が8回、1が4回**。起動順を逆にした比較でも、同じ Play・Reset のペアで初回が変わる例があった。

- **in order from random** の Reset オフは **3→4→1→2** と **1→2→3→4**。両方とも初回の番号から1つずつ進んだ。Reset オンは **3→2→3→4** と **1→1→2→3** で、2回目に初回と同じ番号が出た起動もあった。
- **with no repeats** の Reset オフは **3→4→2→1** と **3→2→3→1**。同じ番号が間を空けて再び選ばれた。Reset オンは **3→2→4→1** と **1→2→2→1**。後者は自然終了を挟んだ2回目と3回目で連続して番号2が出た。
- **by shuffling** の Reset オフは **3→4→2→1** と **1→4→3→2** で、各起動の4回で全番号が1回ずつ出た。Reset オンは起動順を変えても両方 **3→2→4→4** だった。

すべての MIDI で、同じキーが出た前回の Repeat 0 の MIDI と全バイト一致した。画面の赤い番号も各回の MIDI の番号と一致した。この比較は、内蔵 Pattern が1つの Project の Repeat 0、先頭再生4回での観測。

![A01 の1回目。赤い番号3。in order from random、Reset オフ](figures/var-play-rst-18-a01-01-early-0.jpg)

![A01 の2回目。赤い番号4。in order from random、Reset オフ](figures/var-play-rst-19-a01-02-early-0.jpg)

![A02 の1回目。赤い番号3。in order from random、Reset オン](figures/var-play-rst-20-a02-01-early-0.jpg)

![A02 の2回目。赤い番号2。in order from random、Reset オン](figures/var-play-rst-21-a02-02-early-0.jpg)

![A03 の1回目。赤い番号3。with no repeats、Reset オン](figures/var-play-rst-22-a03-01-early-0.jpg)

![A03 の2回目。赤い番号2。with no repeats、Reset オン](figures/var-play-rst-23-a03-02-early-0.jpg)

![A04 の1回目。赤い番号3。with no repeats、Reset オフ](figures/var-play-rst-24-a04-01-early-0.jpg)

![A04 の2回目。赤い番号4。with no repeats、Reset オフ](figures/var-play-rst-25-a04-02-early-0.jpg)

![A05 の1回目。赤い番号3。by shuffling、Reset オフ](figures/var-play-rst-26-a05-01-early-0.jpg)

![A05 の2回目。赤い番号4。by shuffling、Reset オフ](figures/var-play-rst-27-a05-02-early-0.jpg)

![A06 の1回目。赤い番号3。by shuffling、Reset オン](figures/var-play-rst-28-a06-01-early-0.jpg)

![A06 の2回目。赤い番号2。by shuffling、Reset オン](figures/var-play-rst-29-a06-02-early-0.jpg)

![B01 の1回目。赤い番号3。by shuffling、Reset オン](figures/var-play-rst-30-b01-01-early-0.jpg)

![B01 の2回目。赤い番号2。by shuffling、Reset オン](figures/var-play-rst-31-b01-02-early-0.jpg)

![B02 の1回目。赤い番号1。by shuffling、Reset オフ](figures/var-play-rst-32-b02-01-early-0.jpg)

![B02 の2回目。赤い番号4。by shuffling、Reset オフ](figures/var-play-rst-33-b02-02-early-0.jpg)

![B03 の1回目。赤い番号3。with no repeats、Reset オフ](figures/var-play-rst-34-b03-01-early-0.jpg)

![B03 の2回目。赤い番号2。with no repeats、Reset オフ](figures/var-play-rst-35-b03-02-early-0.jpg)

![B04 の1回目。赤い番号1。with no repeats、Reset オン](figures/var-play-rst-36-b04-01-early-0.jpg)

![B04 の2回目。赤い番号2。with no repeats、Reset オン](figures/var-play-rst-37-b04-02-early-0.jpg)

![B05 の1回目。赤い番号1。in order from random、Reset オン](figures/var-play-rst-38-b05-01-early-0.jpg)

![B05 の2回目。赤い番号1。in order from random、Reset オン](figures/var-play-rst-39-b05-02-early-0.jpg)

![B06 の1回目。赤い番号1。in order from random、Reset オフ](figures/var-play-rst-40-b06-01-early-0.jpg)

![B06 の2回目。赤い番号2。in order from random、Reset オフ](figures/var-play-rst-41-b06-02-early-0.jpg)

## 終了時の状態

採取用ツールバーを隠し、試験用コピーを通常終了した。開始時と同じ実行ファイルの原版コピーを1件開き、Project を閉じた状態で x50% と View の4項目を確認した。撮影のため移動したウィンドウは元の位置と最大化に戻した。 [終了時のウィンドウ](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/captures/final-windows.json) · [開始時と終了時のプロセス](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/processes.json)

掲載画面 42 枚、MIDI 48 本。 [画像と元の採取点](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/published-figures.json) · [入力・プロセス・結果の照合](../../../work/original-gui/SEG-14-variation-play-restart/20261115T160958587324Z/audit.json)

![原版コピーを開き直した後の View。調査用4項目](figures/var-play-rst-42-97-final-view-1.jpg)
