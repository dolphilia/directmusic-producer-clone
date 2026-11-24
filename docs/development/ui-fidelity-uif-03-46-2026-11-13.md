# UIF-03-46 混在拍子でBarを移したときのStart at補正

## 原版と比較条件

図8のMixedMeterはTimeSigと空のMarkerを持つ6小節。第1小節から4/4・1拍4分割、第3小節から6/8・3分割、第5小節から3/4・2分割。拍子イベントは0・6144・10752 ticks、小節幅は96・96・72・72・72・72 px、拍線間隔は各区間で24・12・24 px。図9〜13の補正値は本文に記載された保存値と照合した。Windows側の保存ファイルは手元のcheckoutにないため、MacのSGPは本文と図から再現した合成素材を使用した。[原版本文と図8〜13](../../legacy/windows/docs/analysis/original-gui/seg-10-meter-clock.md#start-at-の上限と拍子変更) · [図8](../../legacy/windows/docs/analysis/original-gui/figures/seg-meter-clock-08-mixed-timeline.jpg)

UIF-03-45の固定6/8 Segmentを基にMixedMeterを作成した。長さ15360 ticks、Start 0、Repeat 0、Track Group 1、Tempo Trackなし、既定120 BPM。固定6/8のSegment1を同じProjectに置いた。macOS 15.6.1のRelease、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、96 pt／4/4小節相当の倍率で比較した。[素材生成](../../local/evidence/ui-fidelity/UIF-03-46/prepare.py) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-46/original.sha256)

## ルーラーとStart at

Macの小節幅と拍線間隔は原版と同じ数値だった。SequenceのないTimelineに残っていた高さ26 ptの空白を詰め、Measureルーラーを上端に置いた。ルーラー、トラック描画、クリック判定、縦スクロールで同じ上端を使う。修正後の両幅で図8と同じ並びを確認した。第3小節のTimeSig行をクリックしてF11を押すと6/8・1拍3分割が表示された。Sequenceを持つ別文書を開き、Part・Snap・PChannelの操作欄が表示されることも確認した。[実装](../../apps/desktop/src/editors/Timeline.cpp) · [ルーラー比較（上から原版、修正前、修正後の通常幅と狭幅）](../../local/evidence/ui-fidelity/UIF-03-46/timeline-comparison.png) · [TimeSigの選択](../../local/evidence/ui-fidelity/UIF-03-46/reopen-timesig-hit.jpg) · [Sequence付き文書](../../local/evidence/ui-fidelity/UIF-03-46/sequence-control.jpg)

Project TreeのMixedMeter論理行からF11でSegment Propertiesを開き、範囲外の値を入力してTabで確定した。第2小節から第3小節へはBarの上向きスピン、第4小節から第5小節へは直接入力とTabを使用した。5段階の表示は両幅で一致した。[操作のアクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-46/accessibility.json) · [原版と再表示したStart Time](../../local/evidence/ui-fidelity/UIF-03-46/start-comparison.png)

| 操作 | Start at | 保存Start（ticks） |
| --- | --- | ---: |
| 第2小節でBeat 99・Grid 99・Tick 999を確定 | `2:4:4:191` | 6143 |
| Barの上向きスピンで第3小節へ移動 | `3:4:3:127` | 7679 |
| 第4小節に移りBeat 99を確定 | `4:6:3:127` | 10751 |
| Bar 5を入力してTabで確定 | `5:3:2:127` | 12799 |
| 第5小節でTick 999を確定 | `5:3:2:383` | 13055 |

## 保存・別起動と受入

各段階のSGPを独立にRIFF解析し、差分は `segh` のStartだけと確認した。最後のSGPは通常幅・狭幅・別プロセスで再保存したもので全バイト一致。別起動時はLength 6 Barsと `5:3:2:383` が復元され、同じProject内のSegment1にもバイト差分はなかった。[独立検査](../../local/evidence/ui-fidelity/UIF-03-46/verification.json) · [別起動](../../local/evidence/ui-fidelity/UIF-03-46/reopen-start.jpg)

別プロセスでPlay From Startを実行し、48 kHzのCore Audio callbackで15360 ticksでの自然終了と、残り2305 ticksに相当する72031フレームの経過を確認した。音符のない素材で非ゼロフレームは0。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。[自然終了](../../local/evidence/ui-fidelity/UIF-03-46/reopen-ended.jpg) · [Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-46/callback.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-46/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-46/release-archive.sha256)

図8〜13の小節・拍の配置とBar移動時の補正、保存・別起動を受入。ルーラー左端のアイコン、罫線の濃さ、Markerの背景色、ウィンドウ枠に外観差が残る。Windowsでの再試験と音響録音・聴取は未実施。次は図14〜18の固定6/8のClocktimeと参考小節数を照合する。
