# UIF-02-09 Segment Lengthの既定ボタンと取消し

## 原版の根拠と受入条件

- O。20 Bars、Start Bar 2からLengthを開くと、背後のSegment Propertiesが操作不可になる。506×230 pxのダイアログでは右上にOKとCancelが縦に並び、21小節を入力中もOKの太枠が残る。Cancel後は20 BarsとStart Bar 2を保持した。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md#入口と-segment-ページ) · [編集途中](../../legacy/windows/docs/analysis/original-gui/figures/props-06-length-unapplied.jpg) · [取消し後](../../legacy/windows/docs/analysis/original-gui/figures/props-07-length-cancel.jpg)
- O。4/4で20 Measuresは40秒、21 Measuresは42秒。Lengthの入力とOKでの保存は原版に記録がある。LengthでEnter／Escを押した直接の記録は資料内で確認できなかった。[Lengthの境界と保存](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#length)
- L。変更前のReleaseではOKとCancelが下段に横並び。Measuresに入力してReturnを押すと数値だけが確定し、Escを押すと入力欄の編集だけを取り消した。[変更前](../../local/evidence/ui-fidelity/UIF-02-09/before-typed.jpg)

1. OKとCancelを原版と同じ右上の順に並べ、既定枠、実フォーカスの点線、無効なOKを区別する。ダイアログ表示中は親に入力せず、閉じるとLengthへ戻る。
2. Start Bar 2を確定した20小節の文書で21小節を入力し、CancelとEscで取り消す。再表示と保存ファイルで長さ・Startが変わらないことを確認する。
3. OKとReturnで確定し、Startを保った21小節を保存、Undo、別起動する。確定できない短縮ではOKが無効で、Returnでも閉じない。新規Segmentからも同じダイアログを使い、取消し後にAdd New Tracksへ進むことを確認する。

## 実装とReleaseでの結果

4/4、20小節、120 BPMの合成Projectを使い、変更前後とも先にStart Bar 2を保存した。macOS 15.6.1、Retina 2倍。ダイアログは旧666×294 ptから506×230 ptへ変更。OKは左上からx405、y35 pt、Cancelはx405、y62 pt、どちらも88×21 pt。391×200 ptの浮動Propertiesから開いた。タイトルバーはmacOSのものを使う。[変更前](../../local/evidence/ui-fidelity/UIF-02-09/before-typed.jpg) · [同寸の原版とMac](../../local/evidence/ui-fidelity/UIF-02-09/length-dialog-comparison.png) · [実装](../../apps/desktop/src/editors/SegmentCreation.cpp)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| 既定と実フォーカス | Measuresに初期フォーカス。21小節の入力中も右上のOKに太枠が出た。TabでClocktime、OK、Cancel。OK／Cancelの実フォーカスは点線枠で区別した。Cancelに入ると太枠も移り、Returnで取消しになった。[OKにTab](../../local/evidence/ui-fidelity/UIF-02-09/focus-ok.jpg) · [CancelにTab](../../local/evidence/ui-fidelity/UIF-02-09/focus-cancel.jpg) |
| モーダルと取消し | Cancelにフォーカスがある状態でCmd+Zを押しても親の確定済みLengthは21小節。モーダルからのReturnで親のLengthへフォーカスが戻った。20小節の別試行で21を入力し、Cancelクリックと編集中のEscで元の20小節・Start Bar 2を保持。開き直すとMeasures 20だった。[Cancel後](../../local/evidence/ui-fidelity/UIF-02-09/cancelled-click.jpg) · [Esc後](../../local/evidence/ui-fidelity/UIF-02-09/cancelled-escape.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-02-09/accessibility.json) |
| 確定と無効なOK | Startを除外する1小節を入力するとOKが灰色になり、Returnでも開いたまま。21小節はOKクリックと入力中のReturnの両方で確定し、親のLengthへフォーカスが戻った。UndoはStartを保ったまま20小節へ戻した。[無効なOK](../../local/evidence/ui-fidelity/UIF-02-09/invalid-before-return.jpg) · [確定後](../../local/evidence/ui-fidelity/UIF-02-09/committed-return.jpg) |
| Clocktimeと新規作成 | 最終ReleaseでClocktimeの3欄が編集可能な入力としてAXに現れ、Secondを43に変えると0:43.000を表示。Escで小節指定21を保持。新規Segment3の20小節から21を入力してEscを押すと、Add New Tracksに進んだ。[Clocktimeの入力](../../local/evidence/ui-fidelity/UIF-02-09/clocktime-draft.jpg) · [新規Segment](../../local/evidence/ui-fidelity/UIF-02-09/new-segment-length.jpg) · [Add New Tracks](../../local/evidence/ui-fidelity/UIF-02-09/new-segment-add-tracks.jpg) |

### 保存、別起動と再演奏

20小節は61440 ticks、Start Bar 2は3072 ticks。Cancel、Esc、Undo後はStart Bar 2保存直後と全バイト一致した。OKとReturnで21小節にしたSGPも互いに一致し、差は`segh`のLength欄の1バイトだけで、読み値は64512 ticks。Project、Segment2、Segment1のGUIDとトラックは一致した。最終Releaseを別プロセスで起動し、21小節・Start Bar 2を復元。最終Releaseでも20→21を一度のReturnで確定し、保存ファイルが一致した。[保存値の独立照合](../../local/evidence/ui-fidelity/UIF-02-09/verification.json) · [復元画面](../../local/evidence/ui-fidelity/UIF-02-09/reopened-21.jpg)

復元したSegment1を先頭から再生。48 kHzのCore Audio callbackでOffset 2秒から始まり、Elapsed 40.000秒・Offset 42.000秒で自然終了。非無音36,687フレームを確認した。Releaseビルド、CTest 144件、候補ZIP内の実行ファイル一致を確認した。[再演奏の観測](../../local/evidence/ui-fidelity/UIF-02-09/replay-series.jsonl) · [CTest](../../local/evidence/ui-fidelity/UIF-02-09/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-02-09/release-archive.sha256)

### 受入と残差

右上のOK／Cancel、既定枠と点線、確定・取消し後の値、親のキーボード操作の遮断を修正して受入。Return／Esc、初期フォーカス、Cancelのフォーカスに既定枠を追従させる挙動はMac側の判断。背後へのポインター直接押下とボタンを押し続けている最中の画像は未採取。音響録音・聴取は未実施。

Number Measures編集中の換算はMacでは非選択側にも即時反映する。モードのラジオ、時刻の区切り、スピンの縁、Extension barsとピックアップの入力には残差がある。次はMeasuresのスピンと入力範囲を照合し、Clocktime境界と追加小節は後続で扱う。[比較画像](../../local/evidence/ui-fidelity/UIF-02-09/length-dialog-comparison.png)

## SEG-10入力境界の画像確認

本文と44枚を掲載順に目視した。Lengthの初期と編集中のボタン配置を拡大し、再読込はA〜Hの条件と画像を照合した。原版の外部ログ・保存物は本文に記録された値を使用した。[1〜8](../../local/evidence/ui-fidelity/UIF-02-09/original-bounds-01.jpg) · [9〜16](../../local/evidence/ui-fidelity/UIF-02-09/original-bounds-09.jpg) · [17〜24](../../local/evidence/ui-fidelity/UIF-02-09/original-bounds-17.jpg) · [25〜32](../../local/evidence/ui-fidelity/UIF-02-09/original-bounds-25.jpg) · [33〜40](../../local/evidence/ui-fidelity/UIF-02-09/original-bounds-33.jpg) · [41〜44](../../local/evidence/ui-fidelity/UIF-02-09/original-bounds-41.jpg) · [資料と素材のSHA-256](../../local/evidence/ui-fidelity/UIF-02-09/inputs.sha256)

| 図 | 読み取った状態（O） | 照合先 |
| --- | --- | --- |
| 01 | 初期20小節と4/4、Startは先頭 | UIF-02-09、UIF-03 |
| 02 | Number Measures 20と0:40:000、右列のOK／Cancel | UIF-02-09 |
| 03 | 入力0はTab後に1、0:02:000 | UIF-02-10 |
| 04 | 999で上向きスピンを押しても999 | UIF-02-10 |
| 05 | 0を直接OKで確定した後に1 Bar | UIF-02-10 |
| 06 | Second 60をMinute 1、Second 0へ繰り上げ | UIF-03 |
| 07 | Millisecond 1000の入力結果は100 | UIF-03 |
| 08 | Clocktime 0の参考換算は1 Measure | UIF-03 |
| 09 | 0:00:000の確定後に目盛りが消失 | UIF-03、UIF-09 |
| 10 | 3.250秒へ変更後も同じ画面の目盛りが空 | UIF-03、UIF-09 |
| 11 | 別Projectで0:00:000を復元 | UIF-03、UIF-09 |
| 12 | 0分3秒250ミリ秒をダイアログに復元 | UIF-03 |
| 13 | Start全欄の下限は1:1:1:0 | UIF-03 |
| 14 | Start Barに範囲外の99を入力中 | UIF-03 |
| 15 | TabでBar 4へ補正しBeatを選択 | UIF-03 |
| 16 | Beat・Grid・Tickも補正され4:4:4:191 | UIF-03 |
| 17 | 短縮直後は2:4:4:191、保存値は旧Start | UIF-03 |
| 18 | 短縮済みのAを開いて同じStartを表示 | UIF-03、UIF-09 |
| 19 | Tickを下げると表示190、保存値12286 | UIF-03 |
| 20 | 有限Repeatの上端32767 | UIF-02、UIF-03 |
| 21 | Infinite時に32767を無効表示 | UIF-02-08、UIF-03 |
| 22 | Infiniteを保存してから解除すると0 | UIF-03 |
| 23 | 保存を挟まずInfiniteを解除すると1 | UIF-02-08 |
| 24 | Endを前に動かすとStartとEndの差が1 tick | UIF-03 |
| 25 | Startを後ろに動かしたときも差が1 tick | UIF-03 |
| 26 | Music TimeのResetで全長 | UIF-02-08、UIF-03 |
| 27 | Clock Timeの1000・500 msを逆順のまま表示 | UIF-03、UIF-09 |
| 28 | 2小節分を超える5000 msを表示 | UIF-03 |
| 29 | 負値で数値の警告を表示 | UIF-03 |
| 30 | 警告を閉じると−1を選択 | UIF-03 |
| 31 | Reset前はClock Time 1000・5000、Music Start Bar 2 | UIF-02-08 |
| 32 | Reset後も時刻を保持、Music StartはBar 1 | UIF-02-08 |
| 33 | End 429496 msを表示 | UIF-03 |
| 34 | End 429497 msの確定直後 | UIF-03 |
| 35 | 保存してLoopに戻るとEnd 0 | UIF-03、UIF-09 |
| 36 | Start修正済みのBで2:4:4:191 | UIF-03、UIF-09 |
| 37 | Cで1000・5000 msを復元 | UIF-03、UIF-09 |
| 38 | 初回異常終了時と同じヘッダーのGでLoopを表示 | UIF-09 |
| 39 | 逆順LoopのDで白い子窓、直後に異常終了 | UIF-09 |
| 40 | 初回の再読込でも白い子窓、直後に異常終了 | UIF-09 |
| 41 | Fの横ズーム縮小後も目盛りが空 | UIF-09 |
| 42 | 表示用データを直したHで白い子窓、異常終了 | UIF-09 |
| 43 | CでProjectを閉じる途中に応答停止 | UIF-09 |
| 44 | 再起動後に空のTreeとViewの4項目 | UIF-01、UIF-09 |
