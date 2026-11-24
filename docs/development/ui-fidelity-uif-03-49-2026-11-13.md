# UIF-03-49 Clocktimeのミリ秒スピンとCancel

## 原版と比較条件

図20〜22の固定6/8 Segmentでは、0分59秒999ミリ秒からミリ秒スピンを1回上げると1分0秒0ミリ秒、1回下げると0分59秒999ミリ秒。どちらも右側の参考表示は40 Measures。図23でMinuteに12345を入力すると123と表示され、参考表示は4960 Measures。図24のCancel後はLength `0:01:501`、Start at `2:6:3:127`。Mac側はUIF-03-48で保存したTimeSigと空のMarkerを持つSegment1を使用した。120 BPM、6/8・1拍3分割、音楽長2306 ticks、Start 4607 ticks。ReleaseをRetina 2倍、1280×828 ptと900×828 ptで照合した。[原版本文と図20〜24](../../legacy/windows/docs/analysis/original-gui/seg-10-meter-clock.md#clocktime-の1-ms刻みと参考小節数) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-49/original.sha256)

## 修正とGUI照合

修正前は999で上向きスピンを押しても変化せず、続けて下げると998。Minuteには12345が入った。Clocktimeのスピンと上下キーで、3欄を合計した時間を対象欄の単位で増減してから分・秒・ミリ秒に戻す。直接入力はMinuteとMillisecondを3桁、Secondを2桁とし、確定時に秒を分へ繰り上げる。文書から読み込む値や小節指定から換算した値は入力欄へそのまま表示できる。[実装](../../apps/desktop/src/editors/SegmentCreation.cpp) · [繰り上がりの比較（左から原版、修正前、修正後）](../../local/evidence/ui-fidelity/UIF-03-49/carry-comparison.png) · [Minute欄の比較（同順）](../../local/evidence/ui-fidelity/UIF-03-49/minute-comparison.png)

通常幅ではミリ秒欄の上下スピンをクリックし、狭幅では欄にフォーカスして上下キーを押した。両幅で `0:59:999` → `1:00:000` → `0:59:999` と40 Measuresを照合。Minuteの入力は123で止まり、右側に4960 Measures、上段に2小節と `0:03:000` が表示された。狭幅でSecond 60をTabで確定すると1分0秒に繰り上がり、Millisecond 1000は100になった。[狭幅の繰り上がり](../../local/evidence/ui-fidelity/UIF-03-49/narrow-up.jpg) · [狭幅の繰り下がり](../../local/evidence/ui-fidelity/UIF-03-49/narrow-down.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-49/accessibility.json)

## 取消しと受入

通常幅のCancel、狭幅のEscの後はLength `0:01:501` とStart at `2:6:3:127` が表示された。再表示と別プロセスでもClocktime 1.501秒・2 Measuresを確認した。両幅で再保存し、別起動では無変更のOKを経て再保存した。SGPとPROは元のファイルと全バイト一致した。Play From Startは48 kHzのCore Audio callbackで72048フレーム、2306 ticksで自然終了した。[Cancel後](../../local/evidence/ui-fidelity/UIF-03-49/main-cancel.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-03-49/reopen-length.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-49/verification.json) · [Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-49/reopen-callback.json)

図20〜24の表示と操作を受入。macOSのタイトルバーと文字の太さに外観差が残る。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。Windowsでの再試験と音響録音・聴取は未実施。次は図25〜30の混在拍子で4秒前後の換算と保存を照合する。[CTest](../../local/evidence/ui-fidelity/UIF-03-49/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-49/release-archive.sha256)
