# VSEG-06 縦型Parameter Controlの途中記録

2026-11-24（日本時間）。Parameter Controlの対象・値の列と曲線を縦型に表示し、選択、曲線の作図メニュー、ドラッグによる移動と端点、Propertiesを既存の編集・文書履歴につないだ。横軸に値、縦軸に時刻を使う。

1280 ptの通常Releaseで `Vertical Parameter.pro` を開いた。この素材はPChannel 1のSequenceと、同じPChannelを対象にしたVelocityの直線カーブ1本を含む。縦型で曲線をドラッグしてEscで取り消した後、保存物は入力と全バイト一致した。再度61 pt上へドラッグすると、曲線の開始／終端は768／1,536 tickから1,536／2,304 tickへ進み、値0.25／0.5は同じだった。横型で1回Undoして保存したファイルは入力と全バイト一致し、Redoで編集済みの値になった。縦型に戻し、別起動後も同じ開始・終端・値を確認した。

`local/evidence/vertical-segment/VSEG-06/` に通常Release候補 `Parameter.app`、`binary.sha256`、`build.log`、157件成功の `ctest.log`、素材作成・保存値照合の `parameter.cpp`、実操作の `verify-parameter.py`、`parameter-1280/` の画面・設定・Projectを置いた。今回の確認範囲は構成済みReleaseでのコンパイル・CTest・起動・GUIと保存物。音声は未照合。

## 900 ptのSegment TriggerとScript

`Vertical References.pro` に、同拍のSegment Trigger 2件と、配送方式が異なる同拍のScript Routine 2件を用意した。通常Releaseの縦型で各列の先頭項目を1拍上へドラッグした。Triggerは論理／物理位置0／23から768／791 tickへ移り、子Segment参照 `01 Child` を保持した。同拍のもう一方は0／55 tickに残った。Scriptの `First` は0から768 tickへ移りAt Timeを保ち、`Second` は96 tickに残りQueueを保った。横型で2回Undoした保存物は入力と全バイト一致した。Redo後に縦型へ戻し、別プロセスで開いて時刻・参照・配送方式を確認した。

保存済みProjectを縦型で別起動してPrimaryを再生し、内蔵出力のCore Audio callbackの診断でTrigger 2件、Script呼出し2件、エラーとTrigger欠落0件、非ゼロ出力32,069 framesを確認した。採取周期内での確認で、発火sampleとWAV／SMFの同一性は未照合。音響録音・聴取と物理MIDIは未実施。

候補は `References.app`（実行ファイルSHA-256 `ff35df0c5315e89135423e6ff2c55843158869012bf9f8ed6dc7c93a84b135f6`）。ケース領域の `reference-build.log`、`reference-ctest.log` に通常Releaseのビルドと157件成功を記録した。素材作成は `references.cpp` と `reference-group-input/`、操作は `verify-references.py` と `verify-reference-play.py`。画面・保存物・Core Audio診断は `references-group-900/` と `references-play-group-900/` にある。Script TrackのGroupは既存の保存時正規化と同じ全Groupに設定した。

追加の範囲操作や参照復旧の比較には、VSEG-00の `input/research/05 Timed Events/Trigger Score.sgp` と `input/research/07 Echo Automation/` を使える。[Segment TriggerとScriptの横型受入](reconstruction-gui-timed-events-2026-11-12.md) · [Parameter Controlの横型受入](reconstruction-gui-parameter-2026-11-12.md)

## 時計時刻のEcho曲線

Reference形式でClocktimeが有効なEchoのCurveを、縦型では既存のテンポマップでミリ秒から共通tickへ投影する。ドラッグした端点を保存するときは、Track GroupのSnapを適用したtickからミリ秒へ戻す。この形式の保存範囲はSegmentのミリ秒長で検査する。CTest `param_codec` で30 BPMの終端と範囲外の変更を照合した。

WGUIのEcho LowOnを複製して、1280 ptの縦型でWetDryMixの704 msにある開始点をドラッグした。Escの試行は入力SGPと全バイト一致。再試行は開始500 ms、終端1,720 ms、値25→55を保存し、縦型の編集カーソルは768 tickだった。横型のUndo／Redoで双方の保存物に全バイト一致し、縦型の別起動でWave 70,235 framesと2,248 tickの自然終了を確認した。

0〜2,248 tickの前後の範囲WAVを48 kHzで照合した。開始を動かした後は24,007 frameから変更前と差があり、編集済みの横型と縦型は70,237 framesが全バイト一致した。変更前のWAVはWGUIのLowOnと同じSHA-256だった。候補 `EchoClockVerified.app` の実行ファイルSHA-256は `5eb9d80cb6ca31b9ea2566444ca854e44f2e8cc365b14308ac5dac818822e331`。同じビルド先でコンパイル・CTest 157件に成功した。`echo-clock-input/`、`verify-echo-clock.py`、`echo-clock-1280/`、`verify-echo-export.py`、`echo-exports/` と `echo-clock-final-*.log` に操作・画面・保存値と音声を置いた。[素材と測定条件](wgui-16-06-2026-11-21.md)

## Scriptファイル行のドロップとTriggerの参照変更

横型のScript列にProject Treeのファイル行をドロップしたときと同じように、縦型の対応する列でもTreeの選択を解除する。900 ptの `VSEG-08/Current.app` で `Cue.spp` を縦型のScript列へドロップすると、Treeの選択が解除され、SGPは全バイト一致した。

同じProjectで、縦型Trigger列からPropertiesを開き、同拍にある2件のうち物理23 tickの参照を `01 Child` から `02 Replacement` へ変更した。もう一方は物理55 tickの `01 Child`、論理時刻は両方0 tickのままだった。横型のUndo／Redoで保存物がそれぞれ全バイト一致し、縦型の別起動で変更値とTrigger 2件・Script呼出し2件・Scriptエラー0件を確認した。`reference-assignment.cpp`、`reference-assignment-input/`、`verify-reference-assignment.py`、`reference-assignment.log` と `reference-assignment-900/` に素材・操作・画像と保存結果がある。

1280 ptの `TimelineMenus.app` では、同じ素材の第2拍の空セルから `02 Replacement` を割り当てた。論理時刻・物理時刻は768 tickで、元の同拍2件を保持した。横型のUndo／Redoで保存物が一致し、縦型で別起動するとTrigger 3件、`Second` のScript呼出し96 tickを確認した。`verify-reference-new.py` と `reference-new-1280/` に結果がある。

## EchoのPropertiesと複数選択

縦型でClocktimeのReference形式を編集する場合は、Propertiesの時刻欄もRIFFのミリ秒値を使う。横型は従来のテンポ投影を使う。曲線用のPropertiesの高さを確保し、Start From CurrentとNeutral Valueの両方を見える位置にした。縦型ではSelect AllとCommandクリックで選んだ複数のEcho曲線を共通のPropertiesへ渡す。

900 ptの `VSEG-08/TimelineMenus.app` で、Echo LowOnのWetDryMixが縦型Propertiesに704 msと表示された。曲線2件をSelect Allし、Start From Currentを2回切り替えた。初期の保存フラグ `0／1` は `1／1`、`0／0` の順に変わり、横型の2回のUndo／Redoは変更前後のSGPと全バイト一致した。縦型の別起動後に `0／0` を確認した。`verify-echo-group.py`、`echo-group.log` と `echo-group-900/` に表示、操作と保存値がある。複数曲線をまとめたドラッグは横型から使える。

## Triggerの発音開始frame

120 BPMの合成Segmentで、子Segmentの先頭に8 kHz・128 samplesの一定値Waveを置いた。1280 ptの縦型でTriggerを論理768／物理791 tickから論理1,536／物理1,559 tickへドラッグし、23 tickの差を保持した。横型でUndo／Redoした保存物はそれぞれ全バイト一致した。縦型の別起動と自然終了で、Core Audio callbackのWave 768 framesと、別のScriptの1,152 tickの呼出しを確認した。

48 kHzの範囲WAVの最初の非ゼロframeは変更前24,719、変更後48,719だった。両方とも物理tickから独立計算した位置と一致し、変更後の横型・縦型のWAVは全バイト一致した。`trigger-frame.cpp`、`trigger-frame-input/`、`verify-trigger-frame.py`、`trigger-frame.log`、`trigger-frame-1280/` に再現手順、保存物、画像、診断とWAVを置いた。
