# UIF-05-68 無名行へのWave挿入とレイヤーb

## 原版の観測

O。SEG-14の3枚を個別に目視した。Variation 1だけを表示すると、Variation 2〜32のSfxCowが見えなくなる。TreeのSfxSheep.wvpファイル行とSfxSheep子ノードから無名行へドラッグした2回では項目が増えず、子ノードの操作後にはTransportがSfxSheepを示した。同じ無名行の第4小節で右クリックからInsertすると、2行目の名前がbになり、赤いEmptyが現れる。浮動PropertiesのVariationsでは1だけがチェック済み。Wave欄でSfxSheepを選ぶと波形が現れ、Startは `4:1:1:0`、EndとSourceの終端は `4:3:2:59`、Lengthは配置51,306／音源51,309サンプルだった。[子ノードのドロップ](../../legacy/windows/docs/analysis/original-gui/figures/wave-47-sheep-child-drop.jpg) · [Emptyの挿入](../../legacy/windows/docs/analysis/original-gui/figures/wave-49-layer-b-created.jpg) · [SfxSheepの割当](../../legacy/windows/docs/analysis/original-gui/figures/wave-52-sheep-assigned.jpg)

O、D。別の追試では、Variation 2の単独表示でファイル行を先に選択して無名行へドロップすると追加できた。同じ選択数で失敗した試行もある。配布版Helpにはファイル行と子ノードの両方からドラッグする手順がある。今回の不成立を再現する条件は特定できていない。[Treeドロップの追試](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-drop-overlap.md) · [複数Variationでの再試行](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tree-variation-drop.md) · [同梱Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/insertingwavesinthewavetrack.htm)

D。Windows配布版のWaveStripMgr.dllを静的に調べると、Wave項目の `wvcu`（28バイト）の先頭DWORDは0始まりのレイヤー番号。保存処理はレイヤーのリストから番号を取り出して書き、読込処理は同じDWORDを回収する。別の原版調査も `wvcu` からレイヤーを照合している。[DLLの該当箇所とSHA-256](../../local/evidence/ui-fidelity/UIF-05-68/reference-layer.txt) · [保存内容の既存調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-drop-overlap.md#保存値と再読込)

## macOS Release版の変更と照合

L。Music TimeのWave Partを縦2行にし、レイヤー名をグリッドの左、専用の上下矢印付きスクロールバーをその左に置いた。空いている2行目を使うとbが現れ、次の無名行には下矢印で進める。浮動Wave Propertiesは同じ起動中に直前の項目で開いたタブを引き継ぐ。新規項目と移動・挿入でレイヤーが変わった項目は `wvcu` の先頭に番号を保存する。既存のMac項目の `qWLd` は読み込み、レイヤー編集時に両方を同期する。空レイヤーも含むPartの総数は引き続きPartの `qWLd` で保持する。[Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [Properties](../../apps/desktop/src/Main.cpp) · [Wave形式](../../modules/formats/src/wave_track.cpp)

L。1280／900 ptで、Variation 1だけを選んだ状態からファイル行と子ノードを同じ無名行へ順にドロップした。Macでは両方ともSfxSheepが加わり、毎回Undoで無名行に戻った。子ノードの操作ではTransportがSfxSheepを表示した。両幅で前の項目のVariationsタブを開いてから右クリックでInsertし、第4小節のレイヤーbと、Emptyで1だけにチェックが付くことを確認した。Wave欄でSfxSheepを選ぶと波形がすぐに現れ、Start・End・Lengthと配置／音源のサンプル数が原版画像と一致した。[通常幅のファイル行](../../local/evidence/ui-fidelity/UIF-05-68/wide-file.jpg) · [狭い幅の子ノード](../../local/evidence/ui-fidelity/UIF-05-68/narrow-child.jpg) · [Emptyの所属](../../local/evidence/ui-fidelity/UIF-05-68/wide-membership.jpg) · [SfxSheepの時刻](../../local/evidence/ui-fidelity/UIF-05-68/narrow-assigned.jpg)

L。両幅の保存SGPは全バイト一致。独立したRIFF検査で、既存のSfxCow項目と20の依存文書が全バイト一致し、SfxSheepの `wvcu` がレイヤー番号1、`waih` が開始9,216 tick・長さ1,787 tick・所属マスク1で、参照GUIDはSfxSheep.wvpと一致した。保存した900 ptの作業コピーを独立したプロセスの既定幅で開き、レイヤーb、波形、Variation 1の単独表示と所属、時刻を復元した。Release CTestは145件成功。実行時の再生確認は配置時刻より前に終了したため、このケースでSfxSheepのCore Audio出力や実音は未確認。[別起動後の波形](../../local/evidence/ui-fidelity/UIF-05-68/reopen-solo.jpg) · [別起動後の所属](../../local/evidence/ui-fidelity/UIF-05-68/reopen-membership.jpg) · [保存値の独立検査](../../local/evidence/ui-fidelity/UIF-05-68/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-68/ctest-release.log)

無名行へのInsert・Wave割当・保存と復元を修正して受入。Treeドロップは同梱Helpに沿う既存の動作を継続し、原版で追加されなかった試行との差を保留とする。Macで書いたレイヤーのWindows原版での読み込みは未確認。次にSfxSheepの波形中央と右境界からのドラッグを照合する。
