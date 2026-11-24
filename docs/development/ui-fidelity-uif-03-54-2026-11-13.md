# UIF-03-54 同じStartでNumber MeasuresとClocktimeの先頭再生を比較

## 原版と比較条件

図37〜42は6/8・1拍3分割、1小節・2304 ticks、Start at `1:3:1:0`（768 ticks、120 BPMで0.500秒）。原版のNumber Measuresでは再生中のElapsed／Offsetが0.954／1.454秒、自然終了後のElapsedは1.009秒。Clocktime 1.500秒へ切り替えると再生中は1.264／1.263秒、自然終了後は1.504秒。図39・42の停止後はOffset 0で、赤い位置線は先頭に戻る。Windows側のSGP実体は手元のcheckoutにないため、図と本文の保存解析を根拠とした。[原版の2モードの対照](../../legacy/windows/docs/analysis/original-gui/seg-10-meter-clock.md#別プロセスでの再読込と先頭再生) · [図37〜42](../../local/evidence/ui-fidelity/UIF-03-54/original.jpg) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-54/original.sha256)

UIF-03-53で保存したProjectを複製した。Segment1はTimeSigと空のMarkerを持ち、既定120 BPM、Repeat 0。同じProjectにMixedMeterを含む。Releaseで通常幅1280 pt、狭幅900 pt、Retina 2倍、子窓最大化、本体表示幅409 ptで比較した。

## モード切替と先頭再生

Segment Lengthを開き、Number Measuresを選んで1を入力した。通常幅ではOK、狭幅ではReturnで確定し、PropertiesにLength 1 BarとStart at `1:3:1:0` を確認して保存した。次に同じ文書のLengthでClocktimeを選ぶと、0分1秒500ミリ秒と1 Measureが表示された。値を編集せず確定・保存し、Start atも照合した。[小節指定のProperties比較](../../local/evidence/ui-fidelity/UIF-03-54/music-properties-comparison.png) · [ClocktimeのLength比較](../../local/evidence/ui-fidelity/UIF-03-54/clock-length-comparison.png)

両幅と別プロセスでPlay From Startを実行した。Number Measuresでは0.500秒から始まり、再生中のOffsetがElapsedより0.500秒先行した。Clocktimeでは先頭から始まり、ElapsedとOffsetが同値で増えた。両幅で再生中の赤い位置線が本体内にあり、停止後は先頭に戻ることを画素で確認した。原版画像とMac画像はそれぞれの撮影時点のOffsetに応じた位置を示した。[位置線（上から小節指定の再生中・停止後、Clocktimeの再生中・停止後）](../../local/evidence/ui-fidelity/UIF-03-54/timeline.png) · [小節指定の時刻欄](../../local/evidence/ui-fidelity/UIF-03-54/music-status-comparison.png) · [Clocktimeの時刻欄](../../local/evidence/ui-fidelity/UIF-03-54/clock-status-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-54/accessibility.json)

| モード | 開始Offset | 自然終了のElapsed | 48 kHzの経過フレーム |
| --- | ---: | ---: | ---: |
| Number Measures 1 | 0.500秒 | 1.000秒 | 48000 |
| Clocktime 1.500秒 | 0.000秒 | 1.500秒 | 72000 |

## 保存と受入

独立したRIFF解析で、両モードの音楽長2304 ticks、Start 768 ticks、TimeSigとMarkerの一致を確認した。Clocktimeを選んだSGPでは `segh` の参照時間長15000000（100 ns単位）と参照時間長フラグ1を保存し、小節指定では両方0。各モードのSGPは通常幅と狭幅で全バイト一致し、MixedMeterも入力と一致した。各モードを別起動してStartと再生を照合し、Clocktimeの無変更再保存後はPROと両SGPが一致した。幅間のPROの差はSegment1の参照ファイル更新時刻だけだった。[独立検査](../../local/evidence/ui-fidelity/UIF-03-54/verification.json) · [別起動の小節指定callback](../../local/evidence/ui-fidelity/UIF-03-54/reopen-music-callback.json) · [別起動のClocktime callback](../../local/evidence/ui-fidelity/UIF-03-54/reopen-clock-callback.json)

図37〜42を既存実装で受入。Macの自然終了表示は原版の観測より小節指定で9 ms、Clocktimeで4 ms短かった。Clocktimeの再生中には原版で1 msのElapsed／Offset差があり、Macでは同値だった。タイトルバーや罫線の外観差も残る。Releaseの構成・ビルド、CTest 144件、候補ZIPと収録実行ファイルの一致を確認した。Windowsでの再試験と音響録音・聴取は未実施。次は図43のProjectを閉じた後のViewを照合する。[CTest](../../local/evidence/ui-fidelity/UIF-03-54/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-54/release-archive.sha256)
