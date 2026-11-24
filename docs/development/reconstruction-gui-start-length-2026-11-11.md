# GUI-02 SegmentタブのStartとLength

2026-11-11 JST。Windowsで記録された原版5.3.0.900のSEG-10（O）を、Apple M1 Pro・macOS 15.6.1のRelease（L）と照合した。原版ではBarを2にした後にLengthで21小節を試し、取り消すと20小節とStart 2・1・1・0が表示された。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md) · [Segmentタブ](../../legacy/windows/docs/analysis/original-gui/figures/props-02-main.jpg) · [Length取消し後](../../legacy/windows/docs/analysis/original-gui/figures/props-07-length-cancel.jpg)

## 実装

- Segmentタブの上段にNameとLengthを置き、Start TimeのBar・Beat・Grid・Tickを独立した数値欄にした。スピンと上下キーは欄の値を1ずつ変え、Return・Tab・フォーカス移動で入力を確定する。Escapeで未確定の入力を戻す。位置換算にはTrack Group 1のTimeSigと、1拍のticksを均等に割れない場合のグリッド境界を使う。Start変更は `segh.mtPlayStart` に書き込む。[Propertiesの実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [グリッドの換算](../../modules/music/src/time.cpp)
- 既存文書のLengthも新規作成と同じダイアログを使う。Number MeasuresとClocktimeを切り替えられ、Track Group 1のTimeSigと主テンポマップで換算値を表示する。Clocktimeから音楽時刻に換算するときは、指定時刻以降の最初のtickを使う。値を変えずに確定した場合は、端数のある小節やミリ秒未満の参照時間を保持する。短縮で音楽時刻のStartまたはLoopが範囲外になる値は受け付けない。トラックのイベントは保持する。[Lengthダイアログ](../../apps/desktop/src/editors/SegmentCreation.cpp) · [LengthとStartの保存](../../modules/formats/src/segment_edit.cpp)
- TimeSigのグループは1を表示し、Extend Primary TimeSigと埋め込みAudioPathの切替は表示のみ。Initial Tempoの入力を残した。Clocktimeの厳密な再生終端、Clock Time Loopと組み合わせた挙動はGUI-04の照合対象。[原版GUI照合計画](../plans/original-gui-fidelity-plan.md)

## Releaseでの照合

1. 合成Project `Start Length Proof.pro` のSegment1は4/4・20小節、120 BPMから第2小節で60 BPMに変わる。Barのスピンで2にし、TabでBeatへ移った。Lengthで21小節にすると換算表示が1:18.000から1:22.000に変わった。Cancel後のLengthは20小節、Startは2・1・1・0。BeatとGridの入力をUndoし、21小節を確定した後のUndo／RedoでもStartを保持した。
2. Segment2は6/8・1拍5グリッド。第2小節第3拍のGrid 4・Tick 3をGrid 5・Tick 3へ変更した。Clocktimeを1秒にするとStartが範囲外になるためOKが無効になった。5.001秒へ変更して保存した。別プロセスでClocktimeの値とStart 2・3・5・3を確認し、同じ値でダイアログを確定した。
3. 独立したRIFF検査で、Segment1は `mtLength=64512`、`mtPlayStart=3072`。Segment2は `mtLength=7682`、`mtPlayStart=3382`、`rtLength=50010000`、参照時間の長さフラグ1だった。両文書の差分は `segh` の対象フィールドに限られた。
4. 別プロセスのSegment1でPlay From Startを実行した。画面は第2小節を示し、48 kHzのCore Audio callbackでは3,129 ticks・60 BPMで最大振幅0.075024を確認した。音響録音・聴取は未実施。新規Segmentは引き続き20小節・40秒でLengthを開き、CancelからAdd New Tracksに進んだ。

DebugとReleaseのCTestは各127件、core ASan／UBSanのCTestは126件成功した。既存の回帰試験に不均等グリッド、複数の拍子・テンポ、変更なしでの部分小節と精密なClocktimeの保持、短い旧ヘッダー、範囲外入力を追加した。合成素材、独立検査、Core AudioとCTestのログは `local/evidence/gui02-start-length/` にある。[回帰試験](../../tests/segment_edit_tests.cpp)

次はGUI-03で、Timelineのヘッダー選択・開閉と、複数のSequence Partを同時に表示する操作を進める。[原版GUI照合計画](../plans/original-gui-fidelity-plan.md)
