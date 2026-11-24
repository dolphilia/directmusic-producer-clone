# UIF-04-31 C-Pickupの初回表示と再起動後の再表示

## 原版の記録

O。SEG-10の図29・30を目視した。図29では初回にC-Pickupを開いた際に白い子窓が出て、その直後に原版が異常終了した。本文のApplication Event 1000は`SegmentDesigner.ocx`、例外`0xc0000005`と`0xc000041d`、オフセット`0x0002b8a5`を記録している。原版のプロセスが0件になった後、同じコピーを1件起動するとC-Pickupを開けた。図30には論理ノード、最大化した子窓、ピックアップ領域と本体の格子が写る。原版の保存物とイベントログの生データはチェックアウトに含まれていない。[原版の初回の異常終了と復旧](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md#初回の異常終了と復旧) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-31/original.sha256)

## Macでの表示、再起動、再演奏

L。UIF-04-30と同じReleaseと比較用Projectを使用した。通常幅の初回はCの子窓が開いていない状態から始め、Project Treeの`C-Pickup.sgp`をダブルクリックした。子窓にPChannel 3／Piano 1と論理ノード`C-Pickup`が出た。子窓を最大化すると、第1小節線より前の灰色領域にピックアップ2音、後ろに本体音が見えた。先頭再生と停止の後にCommand+Qで終了し、終了コード0とプロセスの消失を確認した。再起動には同じPRO・SGPのパスと同じ設定ファイルを指定し、別PIDで同じ操作を行った。900 ptは入力のバイト一致を確認した別コピーで照合した。3試行とも白い子窓のままになる現象や異常終了は観測されず、終了コードは0だった。[原版とMacの表示比較](../../local/evidence/ui-fidelity/UIF-04-31/open-comparison.png) · [初回のプロセス](../../local/evidence/ui-fidelity/UIF-04-31/main-process.txt) · [再起動のプロセス](../../local/evidence/ui-fidelity/UIF-04-31/reopen-process.txt) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-31/accessibility.json)

初回と再起動後で、3音の画素位置は一致した。Macの通常幅で第1小節線からの相対位置はMIDI 67が−58 px、73が−10 px、60が+50 px。900 ptでは−46、−8、+40 px。横表示の開始は3試行とも−3072 ticks。再起動後のMacでは停止位置のOffset 1.689秒が表示され、原版の図30はOffset 0秒。先頭再生ではCのOffset 0から始まった。[画素・再生位置・保存物の独立検査](../../local/evidence/ui-fidelity/UIF-04-31/verification.json)

3本の48 kHz・16 bit・ステレオWAVで、MIDI 67の発音から0.500秒で73、1.125秒で本体の60が鳴った。通常幅の初回と再起動後の演奏SMFで、PPQ 768のNote Onは0、768、1728 ticks、Note Offは96、864、1919 ticksで一致した。停止後のCore Audio callbackピークと発音数は0。PROと両SGPは入力とバイト一致した。[初回のWAV](../../local/evidence/ui-fidelity/UIF-04-31/main.wav) · [再起動のWAV](../../local/evidence/ui-fidelity/UIF-04-31/reopen.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-31/narrow.wav) · [初回の演奏SMF](../../local/evidence/ui-fidelity/UIF-04-31/main.mid) · [再起動の演奏SMF](../../local/evidence/ui-fidelity/UIF-04-31/reopen.mid)

図29は原版の異常終了として記録し、図30に対応する子窓の表示、同じProjectの正常終了・再起動・再演奏を現行Releaseで受入。原版の異常終了の原因は未特定。Release CTest 145件成功。実音の録音・聴取と物理MIDIは未検証。次は図31・32のTransition Optionsの復帰とProject閉鎖後のViewを照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-31/ctest-release.log) · [検証したReleaseとZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-31/release.sha256)
