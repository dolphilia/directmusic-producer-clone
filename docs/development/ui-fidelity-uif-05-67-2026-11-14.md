# UIF-05-67 Wave PartのVariation全解除と挿入

## 原版の観測

O。番号列の左端のバーで全解除すると、Partの波形が消える。空セルの右クリックではInsertとMerge Variationsが灰色。Select Allは有効で、波形面のメニューにInsert Layerはない。原版画像を目視し、先行する全表示と単独表示の操作は調査本文で確認した。[全解除時のメニュー](../../legacy/windows/docs/analysis/original-gui/figures/wave-42-no-variation-menu.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#表示する-variation-と項目の所属)

D。配布版の同梱Helpを展開し、Insertキーと右クリックのInsertはいずれも、少なくとも1つのVariationを選んでから実行することを確認した。Merge Variationsは複数のVariationを表示し、いずれかに所属するWaveをそのすべてへ所属させる操作。[挿入のHelp](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/insertingwavesinthewavetrack.htm) · [MergeのHelp](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/mergingandcopyingvariations.htm) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-05-67/reference.sha256)

## macOS Release版の変更と照合

L。変更前から、表示全解除ではInsertとMerge Variationsが灰色だった。原版に合わせ、全解除時もSelect Allを有効にし、Insert Layerはレイヤーの見出し側に置いた。右クリックとOption＋Returnは同じ条件で、Waveの入力位置と対象Variationを判定する。Mergeは表示中の有効なVariationを2つ以上選ぶと有効になる。同じPartで選択範囲のVariationに所属する各項目をその表示中のVariationに加え、既存の所属を維持する。Mergeの実行結果は同梱Helpに基づく。[変更前](../../local/evidence/ui-fidelity/UIF-05-67/before-menu.jpg) · [全解除のメニュー](../../local/evidence/ui-fidelity/UIF-05-67/wide-disabled-menu.jpg) · [単独表示のメニュー](../../local/evidence/ui-fidelity/UIF-05-67/narrow-enabled-menu.jpg) · [Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [Mergeの実装](../../modules/formats/src/wave_track.cpp)

L。1280／900 ptでSfxCowの波形について、全表示、左端バーによる全解除、全表示への復帰を画像で照合した。全解除ではOption＋Returnを押してもWave Propertiesが開かず、項目は増えなかった。900 ptでSelect Allを実行しても隠れた波形の選択は現れなかった。Variation 1だけを表示すると右クリックのInsertが再び有効になり、1280 ptではメニュー、900 ptではOption＋Returnから、第4小節に所属が1だけのEmptyを作成した。900 ptの保存版を別プロセスで開き、単独表示とEmptyの所属を復元した。保存データではSfxCowの所属0xFFFFFFFEと元の全項目データを維持し、9,216 tickに参照未割当の項目1件が増えた。既存の20依存文書は両幅で全バイト一致。[全解除後のキー操作](../../local/evidence/ui-fidelity/UIF-05-67/narrow-off-key.jpg) · [別起動後のEmpty](../../local/evidence/ui-fidelity/UIF-05-67/reopen-membership.jpg) · [画面と保存値の独立検査](../../local/evidence/ui-fidelity/UIF-05-67/verification.json)

L。1280 ptでは全表示でMergeし、SfxCowがVariation 1にも所属することをPropertiesで確認。Undoで単独表示の波形が消え、挿入のUndoも行って終了した比較用Segmentは入力と全バイト一致した。既存のWaveテストに、0件・1件・Partで無効なVariationの拒否、異なる所属のWaveを同じVariationで再生できること、表示外の所属の保持とUndoを追加。Release CTestは145件成功。このケースの再生条件はオフラインで照合した。[Merge後の所属](../../local/evidence/ui-fidelity/UIF-05-67/wide-merged-item.jpg) · [Undo後の単独表示](../../local/evidence/ui-fidelity/UIF-05-67/wide-merge-undo.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-67/ctest-release.log)

全解除、右クリックとキー操作での挿入条件、複数表示でのMergeを修正して受入。Merge後の原版保存ファイルは未確認。Delete Wave Part(s)とDelete Track(s)の有効条件の差は保留し、対象に項目がある場合の削除とUndoを後続の照合に引き継ぐ。
