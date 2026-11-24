# UIF-03-48 Clocktimeの端数小節でのStart at上限

## 原版と比較条件

図19のSegment1はClocktime 1.501秒、音楽長2306 ticks、6/8・1拍3分割。第2小節は2304 ticksから始まり、原版のPropertiesではその小節の末尾 `2:6:3:127` まで指定できる。Windows側のSGP実体は手元のcheckoutにないため、保存Start 4607 ticksは調査本文の解析結果と照合した。Macの素材はUIF-03-47で保存したTimeSigと空のMarkerを持つSegment1。Start 0、Repeat 0、既定120 BPM。Releaseで1280×828 ptと900×828 ptを使用した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-10-meter-clock.md#clocktime-の1-ms刻みと参考小節数) · [図19](../../legacy/windows/docs/analysis/original-gui/figures/seg-meter-clock-19-fixed-short-start.jpg) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-48/original.sha256)

## 入力と保存

修正前の上限は本体末尾の `2:1:1:1`、2305 ticksだった。ClocktimeのStart atはTrack Group 1の拍子を使い、本体がかかる最後の小節の末尾まで入力・保存できるようにした。ちょうど小節線で終わるClocktimeの上限はその直前のtick。小節指定の上限は本体の最終tick。正の参照時間長、端数小節の上限、直後の小節の拒否を既存のSegment編集試験で検査した。[GUIの入力処理](../../apps/desktop/src/editors/ProducerProperties.cpp) · [保存処理](../../modules/formats/src/segment_edit.cpp) · [回帰試験](../../tests/segment_edit_tests.cpp)

両幅でTreeの論理行からF11でPropertiesを開き、Bar 99、Beat 99、Grid 99、Tick 999を順に入力し、Tabで確定した。表示は `2:1:1:0` → `2:6:1:0` → `2:6:3:0` → `2:6:3:127`。通常幅では最終Tickで上向きスピンを押しても127で、編集中の値をEscで取り消しても127に戻った。小節指定の対照文書では上限が `4:6:3:127`、9215 ticksで、UIF-03-45の保存結果と一致した。[原版・修正前・修正後の比較](../../local/evidence/ui-fidelity/UIF-03-48/start-comparison.png) · [狭幅の上限](../../local/evidence/ui-fidelity/UIF-03-48/narrow-max.jpg) · [小節指定の対照](../../local/evidence/ui-fidelity/UIF-03-48/music-control.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-48/accessibility.json)

独立したRIFF解析で、Start 4607 ticksを保存したときの差分は `segh` のStartだけと確認した。Undoは4480 ticks、Redoは4607 ticks。両幅の最終SGP、別起動前後のSGPとPROがそれぞれ一致し、別起動でLength 1.501秒と `2:6:3:127` が復元された。[別起動の表示](../../local/evidence/ui-fidelity/UIF-03-48/reopen-start.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-48/verification.json)

## 再生と受入

終端外のStartを持つClocktimeの素材でPlay From Startを使い、開始位置を先頭として扱った。通常幅と別プロセスの48 kHz Core Audio callbackで本体終端2306 ticks、72048フレームでの自然終了を確認した。再生中のElapsedとOffsetは同じ値で、保存上のStartは4607 ticksのまま。原版本文にある終端外のStartからの先頭再生に沿った。Macでは同じ開始位置の判断をSegment参照とScriptの再生準備でも共有した。本体内に保存したStartの再生は後続の図35〜42で照合する。[再生素材の組み立て](../../apps/desktop/src/playback/SegmentPlayback.cpp) · [再生中の画面](../../local/evidence/ui-fidelity/UIF-03-48/reopen-playing.jpg) · [自然終了](../../local/evidence/ui-fidelity/UIF-03-48/reopen-ended.jpg) · [Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-48/reopen-callback.json)

図19の入力上限、保存と別起動を受入。macOSのタイトルバー、NameとLength欄の寸法、Track Groupの表示、Initial Tempo欄に外観差が残る。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と実行ファイルの一致を確認した。Windowsでの再試験と音響録音・聴取は未実施。次は図20〜24のClocktimeの桁上がり・桁下がりと取消しを照合する。[CTest](../../local/evidence/ui-fidelity/UIF-03-48/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-48/release-archive.sha256)
