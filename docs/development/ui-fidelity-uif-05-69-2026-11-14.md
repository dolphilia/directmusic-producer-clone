# UIF-05-69 SfxSheepの波形中央と右境界のドラッグ

## 原版の観測

O。SEG-14の3枚を個別に目視した。レイヤーbのSfxSheepの中央を右へドラッグした後、縦の位置線は押下位置にあり、赤い波形は第4小節の先頭に残った。続く右境界付近からのドラッグで波形全体が移動した。Wave PropertiesはStart `4:4:2:0`、EndとSource `5:2:3:59`、Length `0:2:1:59`、配置51,306／音源51,309サンプルを示した。後の作業でレイヤーcに移して保存した項目の物理開始は11,712 tick、論理開始は11,520 tick、長さは1,787 tickだった。[中央の操作](../../legacy/windows/docs/analysis/original-gui/figures/wave-54-sheep-move-drag.jpg) · [右境界の操作](../../legacy/windows/docs/analysis/original-gui/figures/wave-55-sheep-edge-drag.jpg) · [Properties](../../legacy/windows/docs/analysis/original-gui/figures/wave-56-sheep-drag-result.jpg) · [保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#保存と-producer-の再起動)

O、D。別の倍率での追試ではSfxCowの名前の左端からのドラッグで波形全体が1拍移動し、右端付近と右端内側の2試行では時刻と長さに変化がなかった。Windows配布版DLLではWave項目を矩形で判定し、選択済みの項目をOLEのドラッグ・ドロップに渡す処理を確認した。原版画像の矢印は操作ツールによる表示で、押下中のカーソル、矩形の端の正確な幅、右端で移動が成立する条件は未確定。[SfxCowの追試](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-followup.md#波形のドラッグと選択) · [関連するDLLの命令とSHA-256](../../local/evidence/ui-fidelity/UIF-05-69/reference-drag.txt)

## macOS Release版の変更と照合

L。変更前は中央のドラッグで開始が `5:1:2:0` へ移り、右端のドラッグは開始を保ったまま長さを変えた。Music Timeの展開済みレイヤーで音源付きの単一項目を扱う場合、中央の押下では項目を選択し、その位置に編集カーソルを置く。左右の境界付近から同じPart内へドラッグすると、解放位置をSnapに沿って揃え、長さを保ったまま項目全体を移す。既存の上下移動と結合できる。物理開始が別の拍に移る場合は、論理開始を拍境界間の差だけ進める。変更は同じUndoに入る。境界の幅は6 ptを上限に波形幅の3分の1までとした。Music Timeの終了位置の編集はWave Propertiesで行える。[変更前の中央](../../local/evidence/ui-fidelity/UIF-05-69/before-center-sheet.jpg) · [変更前の右端](../../local/evidence/ui-fidelity/UIF-05-69/before-edge-sheet.jpg) · [Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [保存処理](../../modules/formats/src/wave_track.cpp)

L。1280／900 ptの実操作では、中央を右へドラッグしても波形の開始は `4:1:1:0` のままで、赤い線とOffsetは押下位置に移った。右境界付近からのドラッグ後はStart `4:4:2:0`、End `5:2:3:59`、配置51,306／音源51,309サンプルだった。1280 ptでUndoとRedoを1回ずつ行い、第4小節先頭と移動先を往復した。保存した2本のSGPは一致し、入力と比べてSfxSheepの物理開始と論理開始の2フィールドだけが変わった。レイヤーb、Variation 1、参照、音源と20の依存文書を維持し、別起動で波形、時刻、所属が復元された。[中央の保持](../../local/evidence/ui-fidelity/UIF-05-69/wide-center.jpg) · [右境界からの移動](../../local/evidence/ui-fidelity/UIF-05-69/wide-edge.jpg) · [900 ptの移動後のProperties](../../local/evidence/ui-fidelity/UIF-05-69/narrow-edge-sheet.jpg) · [別起動後の所属](../../local/evidence/ui-fidelity/UIF-05-69/reopen-membership.jpg) · [画像・RIFFの独立検査](../../local/evidence/ui-fidelity/UIF-05-69/verification.json)

L。保存版を別起動して先頭から再生し、7.625秒の配置で48 kHzのCore Audio callbackが55,844 Waveフレームを処理した。停止後のブロックは無音。既存Waveテストに物理開始・論理開始だけの更新とUndoを追加し、Release CTestは145件成功した。実音の録音・聴取は未実施。[Core Audioの診断](../../local/evidence/ui-fidelity/UIF-05-69/reopen-monitor.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-69/ctest-release.log)

観測した中央と右境界の操作、移動量、保存・再読込を修正して受入。原版のヒット領域とカーソルを特定するまで、境界の幅は近似とする。次は全Variation表示からbの上へ空レイヤーを挿入し、下矢印でcへ進む操作を照合する。
