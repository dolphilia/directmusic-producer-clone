# UIF-03-47 固定6/8のClocktimeと参考小節数

## 原版と比較条件

図14〜18は6/8・1拍3分割、4小節、Start at `1:1:1:0` のSegment1。Clocktimeに切り替えた直後は0分6秒0ミリ秒。1.499・1.500・1.501秒の参考小節数は順に1・1・2。本文の保存解析では参照時間長を100 ns単位で保持し、音楽長は120 BPM相当で最も近いtickに丸めている。図16では、500の直接入力を試した1回だけTab後に499が残った。WindowsのSGP実体は手元のcheckoutにないため、図と本文の解析結果を参照した。[原版本文と図14〜18](../../legacy/windows/docs/analysis/original-gui/seg-10-meter-clock.md#clocktime-の1-ms刻みと参考小節数) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-47/original.sha256)

UIF-03-45の合成SegmentとProjectを使用した。TimeSigと空のMarkerを持ち、Start 0、Repeat 0、既定120 BPM。macOSのReleaseをRetina 2倍、1280×828 ptと900×828 ptで操作した。

## 実装と照合

修正前は1.499秒の音楽長を2303 ticksに切り上げていた。Clocktimeの保存と換算に使う音楽長を、主テンポマップで最も近いtickへ丸めるよう変更した。正の時間を指定した場合の音楽長は最低1 tickとし、変更なしの確定では読み込んだ値を保持する。1.499・1.500・1.501秒の保存と、テンポ変更をまたぐ換算を既存のSegment編集試験で検査した。[保存処理](../../modules/formats/src/segment_edit.cpp) · [回帰試験](../../tests/segment_edit_tests.cpp)

Clocktimeの編集中は、上段に直前の小節指定とその時間換算を表示し、下段右の参考小節数を更新する。ダイアログを開き直したときの上段は保存済みの長さから求める。ラジオはBoundaryと同じ円と点の描画を使い、ラベルを11 ptに揃えた。図18とMacの修正後では、上段は1小節・1.500秒、下段は1.501秒・2 Measures。macOSのタイトルバーと文字の太さには外観差が残る。[実装](../../apps/desktop/src/editors/SegmentCreation.cpp) · [原版・修正前・修正後の比較](../../local/evidence/ui-fidelity/UIF-03-47/clock-comparison.png)

通常幅と狭幅で、Clocktimeに切り替えて6.000秒と4 Measuresを確認し、Second 1とMillisecond 499を入力して保存した。500の直接入力は両幅でTab後も500を保持した。通常幅ではEscで499へ戻し、上向きスピンで500にして保存。狭幅は直接入力をReturnで確定し、両方のSGPが全バイト一致した。次の上向きスピンで501と2 Measuresになった。図16の499への戻りは単発の観測として記録し、Macでは500の直接入力を確定できる挙動を採用した。[初期表示](../../local/evidence/ui-fidelity/UIF-03-47/main-clock.jpg) · [1.499秒](../../local/evidence/ui-fidelity/UIF-03-47/main-1499.jpg) · [500の直接入力](../../local/evidence/ui-fidelity/UIF-03-47/narrow-direct-1500.jpg) · [500へのスピン](../../local/evidence/ui-fidelity/UIF-03-47/main-spin-1500.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-47/accessibility.json)

| 入力（秒） | 参考小節数 | 音楽長（ticks） | 参照時間長（100 ns単位） |
| ---: | ---: | ---: | ---: |
| 1.499 | 1 | 2302 | 14990000 |
| 1.500 | 1 | 2304 | 15000000 |
| 1.501 | 2 | 2306 | 15010000 |

## 保存・別起動と受入

独立したRIFF解析で、3点の保存差分が `segh` の音楽長・参照時間長・参照時間長フラグだけと確認した。Undo／Redoは1.500秒／1.501秒を復元。別プロセスで1.501秒・2 MeasuresとStart at `1:1:1:0` を復元し、Number Measuresへ切り替えると2小節・3.000秒になった。Escで取り消し、無変更のOKと再保存の後もSGPとPROは全バイト一致した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-47/verification.json) · [別起動](../../local/evidence/ui-fidelity/UIF-03-47/reopen-clock.jpg) · [Number Measuresの表示](../../local/evidence/ui-fidelity/UIF-03-47/reopen-measure-preview.jpg)

先頭から再生し、別起動前後の48 kHz Core Audio callbackで2306 ticks、参照時間長に相当する72048フレームでの自然終了を確認した。音符のない素材で非ゼロフレームは0。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と実行ファイルの一致を確認した。Windowsでの再試験と音響録音・聴取は未実施。[Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-47/reopen-callback.json) · [自然終了](../../local/evidence/ui-fidelity/UIF-03-47/reopen-ended.jpg) · [CTest](../../local/evidence/ui-fidelity/UIF-03-47/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-47/release-archive.sha256)

図14〜18の参考表示と保存・別起動を受入。次は図19で、端数小節におけるStart atの入力上限と保存値を照合する。
