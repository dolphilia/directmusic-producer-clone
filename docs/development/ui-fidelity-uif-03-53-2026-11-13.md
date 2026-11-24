# UIF-03-53 本体内のStart atを持つClocktimeの先頭再生

## 原版と比較条件

図35のSegment1はClocktime 1.501秒、6/8・1拍3分割、Start at `1:3:1:0`（768 ticks、既定120 BPMで0.500秒）。原版のPlay From Startでは再生中のElapsedとOffsetが1.357秒と1.356秒、図36の自然終了後はElapsed 1.506秒・Offset 0。本文は本体の全長約1.5秒を再生したと記録している。Windows側のSGP実体は手元のcheckoutにないため、図と本文を根拠とした。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-10-meter-clock.md#別プロセスでの再読込と先頭再生) · [図35](../../legacy/windows/docs/analysis/original-gui/figures/seg-meter-clock-35-valid-start.jpg) · [図36](../../legacy/windows/docs/analysis/original-gui/figures/seg-meter-clock-36-valid-clock-ended.jpg)

UIF-03-51で保存した2文書のProjectを複製し、Segment1のStart atを変更した。音楽長2306 ticks、Repeat 0、TimeSigと空のMarker、Tempo Trackなし。通常幅1280 ptと狭幅900 ptのReleaseで、Retina 2倍、子窓最大化、本体幅約409 ptとして照合した。[原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-53/original.sha256) · [Properties比較](../../local/evidence/ui-fidelity/UIF-03-53/properties-comparison.png)

## 先頭再生

修正前は保存Startの0.500秒から始まり、Elapsed 1.001秒で自然終了した。Play From Startでは、Clocktime指定のSegmentを本体の先頭から再生し、編集位置も先頭へ戻すようにした。変更箇所はデスクトップの再生入口。Clock Time Loopingを選択した文書は、その参照時刻のStartを使う。[実装](../../apps/desktop/src/Main.cpp) · [修正前の再生中](../../local/evidence/ui-fidelity/UIF-03-53/baseline-playing.jpg) · [自然終了の時刻比較（上から原版、修正前、修正後）](../../local/evidence/ui-fidelity/UIF-03-53/elapsed-comparison.png)

通常幅と狭幅で赤い位置線が本体内を進み、ElapsedとOffsetが同じ値で増えた。自然終了後はElapsed 1.501秒・Offset 0、赤い線は先頭。別起動でも同じ値を確認した。48 kHzのCore Audio callbackで全3回とも2306 ticks、72048フレームで自然終了した。通常のPlayの対照では、ルーラー上で表示Offsetが0.500秒になる位置をクリックして再生し、OffsetがElapsedより約0.500秒先行し、約1.000秒で自然終了した。[位置線の画像](../../local/evidence/ui-fidelity/UIF-03-53/timeline.png) · [別起動のCore Audioの結果](../../local/evidence/ui-fidelity/UIF-03-53/reopen-callback.json) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-53/accessibility.json)

## 保存と受入

独立したRIFF解析で、Segment1は元のSGPから `segh` のStartだけが4607から768 ticksに変わり、参照時間長は15010000（100 ns単位）を保持したことを確認した。両幅と別起動のSegment1が全バイト一致し、同じProjectのMixedMeterにも差分がなかった。通常幅のPROと両SGPは別起動後の再保存でも一致した。幅間のPROの差は各幅で保存したSegment1の更新時刻だけだった。[独立検査](../../local/evidence/ui-fidelity/UIF-03-53/verification.json)

図35・36の入力・保存と本体全長の先頭再生を受入。原版との終了表示には5 ms差があり、約1 msの再生中のElapsed／Offset差も記録した。Macのルーラーは第2小節に表示幅が残る倍率で番号2を表示し、今回の原版画像には番号2がない。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。Windowsでの再試験と音響録音・聴取は未実施。次は図37〜42で同じStartを持つNumber MeasuresとClocktimeを比較する。[CTest](../../local/evidence/ui-fidelity/UIF-03-53/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-53/release-archive.sha256)
