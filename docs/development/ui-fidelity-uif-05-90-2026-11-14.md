# UIF-05-90 非表示のAlarmに重ねるVariation 2のWave挿入

O。図48・50を個別に目視した。Variation 2だけを表示したレイヤーaの `4:2:4:0` にInsertすると、第4小節のSfxAlarmが隠れたまま、赤いEmptyとWave Propertiesが現れる。ソース欄は空、EndとLengthは灰色。SfxCowを割り当てた後のVariationsタブでは2だけにチェックが付く。第2・第6小節にはVariation 2所属の別のAlarmが見える。原版の調査記録は、追加したCowの物理開始10,560、論理開始9,984、長さ2,225 tick、所属2と、元のAlarmとの重複1,288 tickを報告している。原版SGPは手元のcheckoutに無く、比較する保存値は調査記録の表に基づく。[図48](../../legacy/windows/docs/analysis/original-gui/figures/wavetree-48-insert-on-hidden-alarm.jpg) · [図50](../../legacy/windows/docs/analysis/original-gui/figures/wavetree-50-overlap-hidden-mask.jpg) · [原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tree-variation-drop.md#既存波形と重なる位置への-insert)

L。第4小節にCowを追加する前のUIF-05-87のVariation 2表示のProjectを複製し、macOSのReleaseを1280／900 pt、Retina 2×で操作した。右クリックメニューのInsertから赤いEmptyが現れ、開始 `4:2:4:0`、空のWave欄、End／Lengthの無効化を確認した。選択したWaveの時刻は両幅で `00:06.875`。SfxCowを選ぶと波形が赤くなり、項目の所属は2だけだった。MacではEmptyに点線枠が見える。図48でEmptyの周囲に同じ枠は判別できず、波形名の文字色と描線にも原版との差が残る。[900 ptのEmpty](../../local/evidence/ui-fidelity/UIF-05-90/narrow-empty.jpg) · [EmptyのWave欄](../../local/evidence/ui-fidelity/UIF-05-90/narrow-empty-properties.jpg) · [所属2](../../local/evidence/ui-fidelity/UIF-05-90/narrow-membership.jpg)

L。第4小節では、Variation 2だけの表示でCow、1だけで元のAlarm、1・2の同時表示で両方が同じ行に現れた。両幅で表示ボタンの状態と波形の画素を照合した。第2・第6小節のAlarmは表示2と1・2で確認した。[1280 ptの表示2](../../local/evidence/ui-fidelity/UIF-05-90/wide-two.jpg) · [1280 ptの表示1](../../local/evidence/ui-fidelity/UIF-05-90/wide-one.jpg) · [900 ptの同時表示](../../local/evidence/ui-fidelity/UIF-05-90/narrow-both.jpg)

L。表示2に戻して保存。両幅のSGPは全バイト一致した。追加したCowのレイヤーはa、所属2、物理開始10,560、論理開始9,984、長さ2,225 tickで、Alarmとの重なりは1,288 tick。第4小節のAlarmを含む既存Wave項目4件のRIFFチャンクは同一だった。表示マスクも2で保存された。入力から変わったファイルは `FarmGameProject.pro` と `Segment1.sgp` の2件だった。[照合値](../../local/evidence/ui-fidelity/UIF-05-90/verification.json) · [保存後のSGP](../../local/evidence/ui-fidelity/UIF-05-90/wide/Segment1.sgp)

現行実装で受入。Release CTest 145件成功。次のケースでは表示1・2を保存し、別起動で重なりを復元する。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-90/ctest-release.log)
