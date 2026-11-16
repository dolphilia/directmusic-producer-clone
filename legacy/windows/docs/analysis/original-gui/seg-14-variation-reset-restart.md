# SEG-14　別起動後の Reset Variation Order on Play

[調査計画](README.md) · [同じ起動中の Reset と単独試聴](seg-14-variation-order.md) · [Variation Choices の単一条件・複合条件](seg-14-variation-condition-order.md) · [入力と出自](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/fixture.json) · [MIDI の全イベント](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/measurements.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。親と子を最大化。全景1280×752 px、Pattern Track Properties 391×200 px。太い矢印と青い光は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目で、採取中だけ Wave/MIDI Export Toolbar を追加。

## 4回の別起動に使う入力

[前回の G4BothOrdOff](seg-14-variation-condition-order.md#in-order-from-first) を複製。Reset オンの2つだけ、Segment の内蔵 Pattern ヘッダーにある1バイトを `01` から `00` に変えた。名前、Segment と Part の GUID、ノート、Part の Play、Variation Choices、最初に開く Project の内容は共通。作業ごとに独立したディレクトリを使い、オフ、オン、オフ、オンの順で Producer を通常終了してから起動した。起動前にプロセス0件、起動後に対象のコピー1件とその PID を照合した。 [素材の作成](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/prepare_restart.py) · [プロセスと実行ファイルの照合](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/audit.json)

6小節、1/4、100 BPM、G メジャー、Part は1つ、PChannel 11。Part の **Play** は **in order from first**。Variation 1〜4の Functions は順に I、I、i、IV＋V。各 Variation はキー60、64、67、72に対応する。**F11 > Part** に Play と Lock ID があり、**Pattern** タブに **Reset Variation Order on Play** がある。チェックは各回の再試聴後に確認した。

![前回の Producer。Project を閉じ、調査用ツールバーのみ](figures/var-restart-01-00-initial-idle-0.jpg)

![旧プロセス終了後、新しいコピーを起動。Tempo Modifier x50%](figures/var-restart-02-a-off-launch-idle-0.jpg)

![MIDI を採る間だけ Wave/MIDI Export Toolbar を表示](figures/var-restart-03-a-off-export-view-1.jpg)

![Reset オフ用の Project のパス](figures/var-restart-04-a-off-project-path-1.jpg)

![初回再生前の Segment。Variation 1〜4のノートを表示](figures/var-restart-05-a-off-segment-0.jpg)

![Part の Play は in order from first、Lock ID は None](figures/var-restart-06-a-off-part-1.jpg)

![Pattern タブの Reset Variation Order on Play はオフ](figures/var-restart-07-a-off-pattern-tab-1.jpg)

![別起動したオンの条件。ほかの Pattern 設定は共通](figures/var-restart-08-b-on-pattern-tab-1.jpg)

## 再生順と MIDI

1. 新しい起動で Tempo Modifier を x50% から x100% に変更。Wave/MIDI Export Toolbar を表示し、その回に対応する Project を開く。Tree の Segment ファイルをダブルクリックすると Pattern Part に4段の青いノートが見える。
2. MIDI の出力先を **…** で指定し、その右のボタンを押して待機。Transport Controls の **Play From Start** を押して自然終了まで待つ。表示を変えずに同じ入口で再試聴する。
3. Pattern Part 上段の **4** をダブルクリックする。番号の中心は (340, 243)。表示は4のノートだけになり、他の3段が消える。同じ方法で試聴する。
4. 番号 **1・2・3** を順にクリックして4段の表示を戻してから試聴する。その後 **File > Close Project PatternExtra** で閉じ、その回と同じ Project を開き直して先頭再生する。作業側の Segment ファイルは凍結入力と全バイト一致。Project ファイルには Producer が閉じるときに文書情報を書き込んだ。

表の数字は赤い Variation 番号と MIDI キー。各回の MIDI はチャンネル11の Note On が384・1920・3456 tickに1件ずつ、長さ280 tick、Velocity 88。1回の3音は同じキー。表のリンクから個別の MIDI を開ける。再生中の画像では赤い番号と縦の位置線を確認した。 [青いノートと赤い番号の計測](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/screen-measurements.json)

| 起動 | PID | Reset | 初回 | 再試聴 | 4だけ | 全表示に戻した後 | Project 再読込後 |
| --- | ---: | --- | --- | --- | --- | --- | --- |
| A-Off | 18560 | オフ | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/A-Off-first.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/A-Off-again.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/A-Off-only4.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/A-Off-after4.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/A-Off-reopen.mid) |
| B-On | 18420 | オン | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/B-On-first.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/B-On-again.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/B-On-only4.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/B-On-after4.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/B-On-reopen.mid) |
| C-Off | 6420 | オフ | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/C-Off-first.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/C-Off-again.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/C-Off-only4.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/C-Off-after4.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/C-Off-reopen.mid) |
| D-On | 16244 | オン | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/D-On-first.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/D-On-again.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/D-On-only4.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/D-On-after4.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/midi/D-On-reopen.mid) |

今回、起動後に最初に開いた文書で比較すると、4回とも **4 → 4 → 4 → 2 → 4**。Reset のオン・オフで結果は一致した。4だけを選んで試聴した後、全表示に戻した再生の **2** は、起動後の初回 **4** と異なる。全表示の画面が同じでも、その前に行った試聴と Project の再読込によって出力が変わることを、画面と MIDI で確認した。

前回は同じプロセスで複数の Segment を順に試聴し、G4BothOrdOff の初回と再試聴は **2 → 4**、G4BothOrdOn は **2 → 2** だった。今回の比較は起動直後にこの1文書を開いた **in order from first** の条件。後続の比較で、Play の残り3方式の初回と、対象の Variation Choices を開いて閉じた後の全表示再生を照合した。今回の MIDI は、同じキーを出した前回の参照 MIDI と全バイト一致した。 [前回の再生順](seg-14-variation-condition-order.md#in-order-from-first) · [Play の残り3方式の初回](seg-14-variation-play-restarts.md) · [in order from first と全表示再生前の操作](seg-14-variation-order-prior-audition.md)

### A-Off　Reset オフ（PID 18560）

![A-Off。別起動後の初回。赤い4、キー72](figures/var-restart-09-a-off-first-c-0.jpg)

![A-Off。再試聴。赤い4、キー72](figures/var-restart-10-a-off-again-c-0.jpg)

![A-Off。4をダブルクリックすると3段のノートが消える](figures/var-restart-11-a-off-isolate-4-0.jpg)

![A-Off。4だけを表示。赤い4、キー72](figures/var-restart-12-a-off-only4-c-0.jpg)

![A-Off。1・2・3をクリックして4段を表示](figures/var-restart-13-a-off-all-restored-0.jpg)

![A-Off。全表示に戻した後。赤い2、キー64](figures/var-restart-14-a-off-after4-c-0.jpg)

![A-Off。同じプロセスで Close Project を選ぶ](figures/var-restart-15-a-off-readback-close-file-1.jpg)

![A-Off。同じプロセスで Project を開き直した初回。赤い4、キー72](figures/var-restart-16-a-off-reopen-c-0.jpg)

### B-On　Reset オン（PID 18420）

![B-On。Project を開く前の停止画面](figures/var-restart-17-b-on-launch-idle-0.jpg)

![B-On。最初に開いた Segment](figures/var-restart-18-b-on-segment-0.jpg)

![B-On。別起動後の初回。赤い4、キー72](figures/var-restart-19-b-on-first-c-0.jpg)

![B-On。再試聴。赤い4、キー72](figures/var-restart-20-b-on-again-c-0.jpg)

![B-On。4をダブルクリックすると3段のノートが消える](figures/var-restart-21-b-on-isolate-4-0.jpg)

![B-On。4だけを表示。赤い4、キー72](figures/var-restart-22-b-on-only4-c-0.jpg)

![B-On。1・2・3をクリックして4段を表示](figures/var-restart-23-b-on-all-restored-0.jpg)

![B-On。全表示に戻した後。赤い2、キー64](figures/var-restart-24-b-on-after4-c-0.jpg)

![B-On。同じプロセスで Close Project を選ぶ](figures/var-restart-25-b-on-readback-close-file-1.jpg)

![B-On。同じプロセスで Project を開き直した初回。赤い4、キー72](figures/var-restart-26-b-on-reopen-c-0.jpg)

### C-Off　Reset オフ（PID 6420）

![C-Off。Project を開く前の停止画面](figures/var-restart-27-c-off-launch-idle-0.jpg)

![C-Off。最初に開いた Segment](figures/var-restart-28-c-off-segment-0.jpg)

![C-Off。別起動後の初回。赤い4、キー72](figures/var-restart-29-c-off-first-c-0.jpg)

![C-Off。再試聴。赤い4、キー72](figures/var-restart-30-c-off-again-c-0.jpg)

![C-Off。4をダブルクリックすると3段のノートが消える](figures/var-restart-31-c-off-isolate-4-0.jpg)

![C-Off。4だけを表示。赤い4、キー72](figures/var-restart-32-c-off-only4-c-0.jpg)

![C-Off。1・2・3をクリックして4段を表示](figures/var-restart-33-c-off-all-restored-0.jpg)

![C-Off。全表示に戻した後。赤い2、キー64](figures/var-restart-34-c-off-after4-c-0.jpg)

![C-Off。同じプロセスで Close Project を選ぶ](figures/var-restart-35-c-off-readback-close-file-1.jpg)

![C-Off。同じプロセスで Project を開き直した初回。赤い4、キー72](figures/var-restart-36-c-off-reopen-c-0.jpg)

### D-On　Reset オン（PID 16244）

![D-On。Project を開く前の停止画面](figures/var-restart-37-d-on-launch-idle-0.jpg)

![D-On。最初に開いた Segment](figures/var-restart-38-d-on-segment-0.jpg)

![D-On。別起動後の初回。赤い4、キー72](figures/var-restart-39-d-on-first-c-0.jpg)

![D-On。再試聴。赤い4、キー72](figures/var-restart-40-d-on-again-c-0.jpg)

![D-On。4をダブルクリックすると3段のノートが消える](figures/var-restart-41-d-on-isolate-4-0.jpg)

![D-On。4だけを表示。赤い4、キー72](figures/var-restart-42-d-on-only4-c-0.jpg)

![D-On。1・2・3をクリックして4段を表示](figures/var-restart-43-d-on-all-restored-0.jpg)

![D-On。全表示に戻した後。赤い2、キー64](figures/var-restart-44-d-on-after4-c-0.jpg)

![D-On。同じプロセスで Close Project を選ぶ](figures/var-restart-45-d-on-readback-close-file-1.jpg)

![D-On。同じプロセスで Project を開き直した初回。赤い4、キー72](figures/var-restart-46-d-on-reopen-c-0.jpg)

自然終了すると、Transport は緑の再生ボタンに戻り、Offset は 0.000秒。同じ設定の中でも赤い番号が消える回と残る回があった。下の2枚は A-Off の初回と再試聴をそれぞれ自然終了後に撮影したもの。

掲載画面 50 枚、MIDI 20 本。最後は D-On のプロセス1件で Project を閉じ、Wave/MIDI Export Toolbar を非表示、Tempo Modifier を x50% に戻した。 [画像と元の撮影](../../../work/original-gui/SEG-14-variation-reset-restart/20261115T131610093769Z/published-figures.json)

![A-Off の自然終了。Transport が緑に戻り、赤い4は消える](figures/var-restart-47-a-off-first-end-0.jpg)

![A-Off の再試聴が自然終了。Transport が緑に戻り、番号4は赤い](figures/var-restart-48-a-off-again-end-0.jpg)

![終了時の View。調査用4項目にチェック](figures/var-restart-49-98-final-view-1.jpg)

![D-On のプロセスだけで Project を閉じ、x50% に戻した状態](figures/var-restart-50-99-final-idle-0.jpg)
