# UIF-03-52 終端を越えたStart atでの先頭再生

## 原版と比較条件

図33のSegment1はClocktime 1.501秒、6/8・1拍3分割。保存Startは4607 ticksで、音楽長2306 ticksを越える。Play From Startの再生中に赤い位置線が本体内を進み、Elapsed 1.213秒・Offset 1.211秒が表示された。図34では自然終了後のElapsedは1.501秒、Offsetは0、赤い線は先頭。Windows側の保存ファイルは手元のcheckoutにないため、図と本文の保存解析を根拠とした。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-10-meter-clock.md#別プロセスでの再読込と先頭再生) · [図33](../../legacy/windows/docs/analysis/original-gui/figures/seg-meter-clock-33-outside-playing.jpg) · [図34](../../legacy/windows/docs/analysis/original-gui/figures/seg-meter-clock-34-outside-ended.jpg)

UIF-03-51で保存した2文書のProjectを複製し、MacのReleaseを各幅で別プロセスとして起動した。TreeからSegment1を開き、Primary Segmentに選ばれていることと、PropertiesのLength 1.501秒・Start at `2:6:3:127` を確認した。通常幅1280 ptと狭幅900 ptで子窓を最大化した。Retina 2倍で本体範囲の表示幅は430 pt、原版は409 px。位置線の比較には各画面の本体幅に対する比率を使った。[原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-52/original.sha256) · [Start at](../../local/evidence/ui-fidelity/UIF-03-52/main-after-properties.jpg)

## ルーラーと再生

修正前は本体の先頭から再生できたが、2 ticksだけ含まれる第2小節の開始線と終端線が同じ画素に丸められ、小節番号2が白い範囲に出ていた。本体内に表示幅がある小節に番号を描くようにし、両幅で6つの拍、終端線とその右側の空白を確認した。変更はルーラーの番号表示に適用した。[実装](../../apps/desktop/src/editors/Timeline.cpp) · [ルーラー比較（上から原版、修正前、修正後の再生中と停止後）](../../local/evidence/ui-fidelity/UIF-03-52/ruler-comparison.png)

Play From Startのクリックで位置線が先頭から進んだ。画像で計測した本体内の進行率は原版のOffset 1.211秒で約81%、Macは通常幅0.544秒で約36%、狭幅0.565秒で約38%。各画面のOffsetを本体長1.501秒で割った値と1ポイント未満の差だった。Macの再生中のElapsedとOffsetは同値で、原版図33の2 ms差を比較記録に残した。自然終了すると両幅でElapsed 1.501秒・Offset 0、位置線は先頭に戻った。[通常幅の再生中](../../local/evidence/ui-fidelity/UIF-03-52/main-playing-early.jpg) · [狭幅の再生中](../../local/evidence/ui-fidelity/UIF-03-52/narrow-playing-early.jpg) · [時刻欄の比較](../../local/evidence/ui-fidelity/UIF-03-52/status-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-52/accessibility.json)

## 保存と受入

48 kHzのCore Audio callbackは両幅で2306 ticks、72048フレームで自然終了した。音符のない素材で非ゼロフレームは0。再生後にPropertiesを開き、Length 1.501秒・Start at `2:6:3:127` を確認して再保存した。両幅ともSGP 2件とPROが入力に全バイト一致し、Segment1の保存Startは4607 ticksだった。[通常幅のcallback](../../local/evidence/ui-fidelity/UIF-03-52/main-callback.json) · [狭幅のcallback](../../local/evidence/ui-fidelity/UIF-03-52/narrow-callback.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-52/verification.json)

図33・34の先頭再生、位置線、自然終了、保存を受入。原版とは横倍率、ツールバーやタイトルバーの外観に差が残る。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。Windowsでの再試験と音響録音・聴取は未実施。次は図35・36で、本体内のStartを持つClocktimeの先頭再生を照合する。[CTest](../../local/evidence/ui-fidelity/UIF-03-52/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-52/release-archive.sha256)
