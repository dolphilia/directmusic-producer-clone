# UIF-05-01 Bands行で空の拍からBand0の拍へ選択を移す

## 原版の観測

O。DirectMusic Producer 5.3.0.900の1280×752 pxの2枚を目視した。空の第2拍をクリックするとBands行が淡黄色になり、第2拍が黒くなる。第4拍のBand0は淡黄色の上に黒い字で表示され、Sequence Part 1の楽器欄は `No In...`。第4拍のBand0をクリックすると黒い範囲が第4拍へ移り、`Band0` は白字、楽器欄は `Pian...` になる。どちらも赤い位置線は黒い拍の途中を通る。Elapsedは0、Offsetは0.866秒と1.706秒。原版の保存値はBand0の論理時刻2304 clocks、実時刻2303 clocks。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#イベント選択時刻と親からの入口) · [空の拍](../../legacy/windows/docs/analysis/original-gui/figures/timed-56-before-band.jpg) · [Band0の拍](../../legacy/windows/docs/analysis/original-gui/figures/timed-57-band-selected.jpg)

## Macでの修正と照合

L。UIF-03-29の合成Segment1にグループ1のBandsトラックとBand0を追加した。Band0の論理／実時刻は2304／2303 ticks、PChannel 1の有効な割当はGMのPiano 1。TempoとTimeSig、PChannel 1・2・10、PBendとExpressionを含む。macOS 15.6.1、Retina 2×、停止中、標準ツールバー、Segment子窓最大化、先頭表示。横ズームを第1小節で1拍50 ptに設定した。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-05-01/fixture.cpp) · [設定の生成元](../../local/evidence/ui-fidelity/UIF-05-01/prepare.py)

修正前も黒い拍と楽器名は切り替わった。空の拍を押すとSnap Gridで手前のグリッドへ寄り、Band0の拍を押すと位置線が実時刻2303 ticksへ戻った。Bands行を28 ptから22 ptに詰め、左見出しの地色、淡黄色の勾配、見出しと項目の字形をTiming行に合わせた。黒い選択範囲は論理時刻を含む拍で決め、赤い位置線と停止中の楽器表示は押した位置の時刻を使う。保存データの論理時刻と実時刻はそのまま使う。[修正前の空拍](../../local/evidence/ui-fidelity/UIF-05-01/baseline-empty.jpg) · [修正前のBand0](../../local/evidence/ui-fidelity/UIF-05-01/baseline-third-check.jpg) · [Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp)

1280 ptと900 ptで同じ2箇所をクリックした。両幅とも空の第2拍は `1:2:568`・Offset 0.869秒・`No Instrument`、Band0の第4拍は `1:4:323`・Offset 1.710秒・`Piano 1`。位置線はクリックしたx=716、884 pxを通り、黒は1拍だけ。第4拍を選ぶと `Band0` が白字になった。原版とのOffset差は3／4 msで、撮影とMacの横倍率・クリック座標は異なる。原版の楽器欄には省略名と別アイコンがあり、Macのボタンにはフルネームが表示される。[1280 ptの空拍](../../local/evidence/ui-fidelity/UIF-05-01/main-empty.jpg) · [1280 ptのBand0](../../local/evidence/ui-fidelity/UIF-05-01/main-selected-clear.jpg) · [900 ptの空拍](../../local/evidence/ui-fidelity/UIF-05-01/narrow-empty.jpg) · [900 ptのBand0](../../local/evidence/ui-fidelity/UIF-05-01/narrow-selected.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-05-01/ax.json)

選択だけでSGPに変更表示は出なかった。Command-S後も試験開始時とSGPのSHA-256が一致し、`bd2h` の2304／2303とPChannelの値をRIFFから独立に照合した。Command-Sの後は子文書の保存履歴を受けてProject行に変更表示が出た。終了時にテスト用Projectの再保存を破棄し、SGPとPROのハッシュが一致した。Release CTest 145件成功。今回は停止中の操作を照合した。再生、録音、聴取、別起動後の表示は試験範囲外。[画像・保存値の検証結果](../../local/evidence/ui-fidelity/UIF-05-01/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-01/ctest-release.log)

空拍からBand0の拍への選択を修正して受入。次はBand0を右クリックし、項目の有効状態とPropertiesの論理／実時刻の表示を照合する。横スクロール時の薄いBand0は別ケースに引き継ぐ。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-05-banddlswaveの個別ケース) · [資料台帳](../plans/macos-original-gui-source-register.md#uif-05-banddlswave16文書)
