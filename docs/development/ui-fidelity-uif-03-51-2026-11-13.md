# UIF-03-51 混在拍子と固定6/8の2文書を別起動で復元

## 原版と比較条件

原版はMeterClockを閉じて通常終了し、別プロセスで両文書を読み直した。図31のMixedMeterはClocktime 4.001秒・3 Measures、上段の換算は5.500秒。図32のSegment1は1.501秒・2 Measures、上段の換算は3.000秒、Start atは `2:6:3:127`。原版本文には再読込前後の両SGPが同一とある。参照先の実ファイルは手元のcheckoutにないため、保存値は調査本文を根拠とした。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-10-meter-clock.md#別プロセスでの再読込と先頭再生) · [図31](../../legacy/windows/docs/analysis/original-gui/figures/seg-meter-clock-31-mixed-reload.jpg) · [図32](../../legacy/windows/docs/analysis/original-gui/figures/seg-meter-clock-32-fixed-reload.jpg)

UIF-03-46の合成Projectを複製してMacのReleaseで開いた。MixedMeterをClocktime 4.001秒、Segment1をClocktime 1.501秒と第2小節末のStartに変更し、FileのSave Projectで同じProjectに保存した。両文書の拍子・グリッドは先行ケースと同じで、既定120 BPM、空のMarkerを持つ。Save Project後にFileのClose Projectを実行し、空のTreeを確認して通常終了した。終了コードは0で、別起動の前に該当プロセスが消えたことを確認した。

## 復元と保存

新しいプロセスで空のTreeを確認し、FileのOpen Projectで `MeterClock.pro` を指定した。両文書をTreeから選んでPropertiesとSegment Lengthを確認し、無変更のOKを経てSave Projectを実行した。1280 ptの本体でMixedMeter、Segment1の順に確認し、900 ptへ縮めて逆順に確認した。比較画像は再保存後に同じProjectをもう一度開いて採取した。[MixedMeterの比較](../../local/evidence/ui-fidelity/UIF-03-51/mixed-comparison.png) · [Segment1の比較](../../local/evidence/ui-fidelity/UIF-03-51/fixed-comparison.png) · [Segment1のStart at](../../local/evidence/ui-fidelity/UIF-03-51/fixed-properties.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-51/accessibility.json)

| 文書 | Length | 参考小節数 | 音楽長（ticks） | 保存Start（ticks） |
| --- | ---: | ---: | ---: | ---: |
| MixedMeter | 4.001秒 | 3 | 6146 | 0 |
| Segment1 | 1.501秒 | 2 | 2306 | 4607 |

独立したRIFF解析で、2件のProject参照が異なる識別子を持ち、それぞれのSGPのGUIDとファイルサイズに一致することを確認した。参照時間長は40010000と15010000（100 ns単位）。両SGPとPROは通常終了前と再保存後で全バイト一致した。拍子イベントも保存済みのまま復元された。[独立検査](../../local/evidence/ui-fidelity/UIF-03-51/verification.json) · [別プロセスの記録](../../local/evidence/ui-fidelity/UIF-03-51/reopen-process.txt)

図31・32の2文書の復元と再保存を、既存実装で受入。タイトルバーやダイアログの配置に外観差が残る。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。Windowsでの再試験は未実施。再生は次の図33・34で照合する。[CTest](../../local/evidence/ui-fidelity/UIF-03-51/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-51/release-archive.sha256)
