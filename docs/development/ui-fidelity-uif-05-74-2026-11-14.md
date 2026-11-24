# UIF-05-74 再起動後のSfxSheepとView

## 原版の観測

O。SEG-14の残り3枚を個別に目視した。VariationsタブではSfxSheepの1だけにチェックがある。Waveタブの参照は `FarmGameProject: SfxSheep`、Startは `4:4:2:0`、EndとSourceは `5:2:3:59`、配置51,306／音源51,309サンプル。ViewのチェックはProject Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目だった。本文では別起動後の表示はレイヤーaから始まり、下矢印でcへ進む。PChannel 2は空。[Variations](../../legacy/windows/docs/analysis/original-gui/figures/wave-86-reopen-sheep-variation.jpg) · [Wave](../../legacy/windows/docs/analysis/original-gui/figures/wave-87-reopen-sheep-wave.jpg) · [View](../../legacy/windows/docs/analysis/original-gui/figures/wave-89-view-baseline.jpg) · [原版の保存値と手順](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#保存と-producer-の再起動)

## macOS Release版の照合

L。UIF-05-73の保存済みProjectと設定を検証用の2組に複製し、起動引数でProjectを指定せずに異なるプロセスで復元した。1280／900 ptでSegment1を開くと第1 Partにaと空行、第2 PartのStringsに空の2行が見えた。第1 Partの下矢印1回で上段が空行、下段がcに変わり、SfxSheepが表示された。通常幅では波形を選んでF11、狭幅では選んでViewのPropertiesを開いた。[1280 ptの起動後](../../local/evidence/ui-fidelity/UIF-05-74/wide-initial.jpg) · [900 ptでcを表示](../../local/evidence/ui-fidelity/UIF-05-74/narrow-layer-c.jpg)

L。両幅のWaveとVariationsで、原版と同じ参照、Start、End、配置と音源のサンプル数、Variation 1だけのチェックを確認した。Propertiesを閉じると選択したSfxSheepが赤いままで、Viewには原版と同じ4項目にチェックがあった。範囲照合の対象は停止中の表示と選択。Wave Propertiesは幅391 ptで、原版の200 px高に対しMacは274 pt。macOSのタイトルバーと下部の3ボタンがあり、Viewの末尾にはZoom In、Zoom Out、Transportがある。[1280 ptのWave](../../local/evidence/ui-fidelity/UIF-05-74/wide-wave.jpg) · [900 ptのVariations](../../local/evidence/ui-fidelity/UIF-05-74/narrow-variation.jpg) · [1280 ptのView](../../local/evidence/ui-fidelity/UIF-05-74/wide-view.jpg) · [900 ptのView](../../local/evidence/ui-fidelity/UIF-05-74/narrow-view.jpg)

L。両幅でCmd＋S後に通常終了した。終了時は個別保存後のProjectメタデータ更新を保存せずに閉じた。Segment1.sgp、PROと参照元を含む各22ファイルは入力と全バイト一致した。RIFFを独立に読み、SfxSheepが物理開始11,712 tick、論理開始11,520 tick、長さ1,787 tick、レイヤー番号2、マスク1で、参照GUIDがSfxSheep.wvpと一致することを確認した。両参照元の `smpl` と `wsmp` のループ件数は0。第2 Partに項目データはなかった。Release CTestは145件成功。[独立検査](../../local/evidence/ui-fidelity/UIF-05-74/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-74/ctest-release.log)

SfxSheepの所属と時刻、第2 Part、Viewの復元を現行実装で受入。SEG-14のWave Track編集記録は47枚すべて目視した。既存の検証用SfxCowは物理開始が原版と同じ6,144 tickで、論理開始には原版6,144 tickとMacの3,072 tickの差があった。再読込で値は維持された。次はSfxCowの追試画像を入口に、Start変更時の論理開始と既存文書の扱いを照合する。
