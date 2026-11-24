# UIF-03-50 混在拍子のClocktimeと小節指定への切替

## 原版と比較条件

図25〜28のMixedMeterは4/4・4分割、6/8・3分割、3/4・2分割が各2小節で、Start atは `1:1:1:0`。初期のClocktimeは10.000秒、参考表示は6 Measures。図29では4.001秒を保存してLengthを開き直し、Number Measuresに切り替えると、上段は3小節・5.500秒、無効な下段は4.001秒・3 Measures。図30のCancel後はLength 4.001秒。原版のSGP実体は手元のcheckoutにないため、保存値は調査本文と照合した。[原版本文と図25〜30](../../legacy/windows/docs/analysis/original-gui/seg-10-meter-clock.md#clocktime-の1-ms刻みと参考小節数) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-50/original.sha256)

UIF-03-46の合成Projectを使った。MixedMeterは音楽長15360 ticks、Start 0、Repeat 0、Track Group 1、TimeSigと空のMarker、既定120 BPM。拍子イベントの時刻は0・6144・10752 ticks。同じProjectには固定6/8のSegment1がある。MacのReleaseをRetina 2倍、1280×828 ptと900×828 ptで照合した。[比較素材の生成記録](../development/ui-fidelity-uif-03-46-2026-11-13.md)

## 入力と表示

Clocktimeに切り替えて10.000秒を確認し、Second 3とMillisecond 999を入力して保存した。再表示してミリ秒を1ずつ上げ、4.000秒と4.001秒を保存した。通常幅ではスピンとOK、狭幅では上キーとReturnを使用した。先行ケースで実装した丸めとスピンで、3点の参考表示、音楽長と参照時間長が原版の記録と一致した。[3.999秒](../../local/evidence/ui-fidelity/UIF-03-50/narrow-3999.jpg) · [4.000秒](../../local/evidence/ui-fidelity/UIF-03-50/narrow-4000.jpg) · [4.001秒](../../local/evidence/ui-fidelity/UIF-03-50/narrow-4001.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-50/accessibility.json)

| 入力（秒） | 参考小節数 | 音楽長（ticks） | 参照時間長（100 ns単位） |
| ---: | ---: | ---: | ---: |
| 3.999 | 2 | 6142 | 39990000 |
| 4.000 | 2 | 6144 | 40000000 |
| 4.001 | 3 | 6146 | 40010000 |

修正前はNumber Measuresに切り替えると下段の入力欄も5.500秒に置き換わっていた。Clocktimeを使ったダイアログでは、上段の小節と換算を更新しつつ、下段の時刻と参考小節数を保持するよう修正した。両幅で上段3小節・5.500秒、下段4.001秒・3 Measuresを確認。狭幅では小節数を4に変えて上段を7.000秒にした後、Clocktimeへ戻すと4.001秒を再編集できた。小節指定の画面から最初にClocktimeを選ぶときは、小節数から換算した時刻を使う。[実装](../../apps/desktop/src/editors/SegmentCreation.cpp) · [原版・修正前・修正後の比較](../../local/evidence/ui-fidelity/UIF-03-50/measures-comparison.png) · [小節数を変えた試行](../../local/evidence/ui-fidelity/UIF-03-50/narrow-measures-draft.jpg)

## 保存・別起動と受入

Cancel／Esc後のPropertiesはLength 4.001秒、Start at `1:1:1:0`。独立したRIFF解析で、各段階で変化したのはMixedMeterの `segh` の音楽長、参照時間長、参照時間長フラグ。全3段階のSGPは両幅で一致し、短縮後の本体範囲より後ろにある拍子イベントも含めてTimeSig Trackが一致した。固定6/8のSegment1にも差分はなかった。通常幅のSGP・PROは別起動で再保存した後も全バイト一致。通常幅と狭幅のPROの差は、各幅で独立に保存したMixedMeterの参照ファイル更新時刻だけだった。[Cancel後](../../local/evidence/ui-fidelity/UIF-03-50/reopen-cancel.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-50/verification.json)

狭幅と別プロセスでPlay From Startを実行し、48 kHzのCore Audio callbackで6146 ticks、192048フレーム、4.001秒での自然終了を確認した。音符のない素材で非ゼロフレームは0。図25〜30を受入。タイトルバーや文字の太さに外観差が残る。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。Windowsでの再試験と音響録音・聴取は未実施。次は図31・32の2文書を同じProjectで別起動して照合する。[Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-50/reopen-callback.json) · [自然終了](../../local/evidence/ui-fidelity/UIF-03-50/reopen-ended.jpg) · [CTest](../../local/evidence/ui-fidelity/UIF-03-50/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-50/release-archive.sha256)
