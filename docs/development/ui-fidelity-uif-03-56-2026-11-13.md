# UIF-03-56 Clocktimeの秒とミリ秒の直接入力

## 原版と比較条件

原版の図6ではSecondに `60` を入力してフォーカスを移すと、Minute 1、Second 0、Millisecond 0と30 Measuresが表示される。図7ではMillisecondへの `1000` が `100` で止まり、31 Measuresになる。資料本文の初期素材は4/4の20小節で、図6・7の背景のPropertiesには `1 Bar` とある。Mac側はUIF-02-10の合成素材からTimeSigだけを残したSegmentBoundsを作り、20小節で入力と取消しを試した。図の配置・表示は同じ素材を1小節にした対照でも比べた。どちらも4/4、1拍4グリッド、Tempo Trackなし、120 BPM。[原版の入力記録](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#length) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-56/original.sha256) · [図6・7との比較](../../local/evidence/ui-fidelity/UIF-03-56/input-comparison.png)

## Releaseでの照合

1280 ptと900 ptの本体から、TreeのSegment1を選んでF11を押し、Segment Lengthを開いた。20小節の初期表示はNumber Measures 20と `0:40:000`。Clocktimeを選んでSecondに `60` をキー入力すると入力中は `60` のまま。TabでMillisecondにフォーカスが移り、1分0秒0ミリ秒と30 Measuresになった。続けてMillisecondに `1000` とキー入力すると4桁目は入らず、Tab後も1分0秒100ミリ秒と31 Measuresを表示した。1小節の対照でも同じ値と右側の参考小節数になり、上段の小節指定には `1` と `0:02:000` が残った。[入力中のSecond](../../local/evidence/ui-fidelity/UIF-03-56/main-second-typed.jpg) · [入力中のMillisecond](../../local/evidence/ui-fidelity/UIF-03-56/main-ms-typed.jpg) · [狭幅の確定後](../../local/evidence/ui-fidelity/UIF-03-56/narrow-ms.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-56/accessibility.json)

通常幅のCancelと狭幅のEscでPropertiesの `20 Bars` に戻った。Projectの再保存後も、PROとSGPは試験前と全バイト一致した。独立したRIFF解析では音楽長61440 ticks、Start 0、参照時間長フラグなし。別プロセスで開き、Number Measures 20と `0:40:000` を確認した。1小節の対照でもCancel後は `1 Bar` だった。[Cancel後](../../local/evidence/ui-fidelity/UIF-03-56/main-cancel.jpg) · [別起動のLength](../../local/evidence/ui-fidelity/UIF-03-56/reopen-initial.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-56/verification.json)

図6・7の入力、換算と取消しを既存実装で受入。タイトルバーの配色・配置と、無効化されたMeasures欄に残る選択色に外観差がある。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。Windowsでの再試験と音声は未試験。Clocktimeのゼロの確定と保存・再読込は次のケースで扱う。[CTest](../../local/evidence/ui-fidelity/UIF-03-56/ctest-release.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-03-56/release.sha256)
