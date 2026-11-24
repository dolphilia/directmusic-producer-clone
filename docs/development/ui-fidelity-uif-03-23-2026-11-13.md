# UIF-03-23 Tempo Trackの追加と初期表示

## 原版の根拠と受入条件

- O。TimeSigが先頭でTransportのテンポ欄が空のSegmentから、TimeSig行を右クリックしてAdd Track(s)を開き、Tempo Trackを選ぶ。追加後はTempoがTimeSigの上に入り、`1-32: Tempo` と第1小節先頭の `120.00`、Transportの `120.00` が見える。第2小節のTimeSigセルの黒い選択は残る。Tempoのグループは `0xFFFFFFFF`、TimeSigは `0x00000001`。[原版の開始状態](../../legacy/windows/docs/analysis/original-gui/figures/timed-04-baseline.jpg) · [原版の追加ダイアログ](../../legacy/windows/docs/analysis/original-gui/figures/timed-07-select-tempo.jpg) · [原版の追加直後](../../legacy/windows/docs/analysis/original-gui/figures/timed-08-empty-tempo.jpg) · [原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md#tempo-の追加選択数値入力)
- O。SEG-09の掲載画像26点を本文順に確認した。今回の範囲は図04・07・08。図09〜18は空拍からの挿入、図19〜33は同拍内の複数イベント、図34〜53はTimeSig変更と取消し、図46・93はスクロールと別起動の後続比較に使う。[一覧1](../../local/evidence/ui-fidelity/UIF-03-23/original-contact-1.png) · [一覧2](../../local/evidence/ui-fidelity/UIF-03-23/original-contact-2.png) · [一覧3](../../local/evidence/ui-fidelity/UIF-03-23/original-contact-3.png) · [一覧4](../../local/evidence/ui-fidelity/UIF-03-23/original-contact-4.png) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-23/original.sha256)
- L。変更前のMacのTimeSigセルのメニューには追加項目がなく、Editメニューから追加した。TempoとTimeSigは24 pt、追加したグループと `120.00` は原版と同じ。第2小節のセルを右クリックするとカーソルは小節先頭の2.000秒に移った。[変更前のTimeSigセル](../../local/evidence/ui-fidelity/UIF-03-23/before-cell-menu.jpg) · [変更前の追加直後](../../local/evidence/ui-fidelity/UIF-03-23/before-added.jpg)

1. 1280 ptと900 ptでTimeSigセルから追加ダイアログを開き、Cancelで元の状態を確認する。
2. 追加後の行順、2つの `120.00`、TimeSigの選択とカーソルを照合する。SGPのTempo、TimeSig、既存のSequenceを検査する。
3. Undo／Redoと別起動を確認し、既定テンポのまま書き出したSMFとWAVを比較する。

## 実装と照合

TimeSigセルの右クリック位置にメニューを開き、既存の `Add Track(s)...` を呼べるようにした。TimeSigの選択と挿入は小節単位のまま、カーソルはクリック位置に置く。TempoとTimeSigの行高を24→22 ptに変更し、原版の22 pxに合わせた。左のラベルを薄紫の地に太字のセリフ体で描き、値も太字のセリフ体にした。Transportのテンポ欄には既存の凹型枠を使い、幅を59→64 ptにした。[Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [Transport](../../apps/desktop/src/Main.cpp) · [原版・変更前・変更後の比較](../../local/evidence/ui-fidelity/UIF-03-23/tempo-comparison.png) · [追加ダイアログの比較](../../local/evidence/ui-fidelity/UIF-03-23/dialog-comparison.png)

原版は1280×752 px・96 DPI。MacはmacOS 15.6.1、Retina 2倍、1280×828 ptと900×828 ptで、子窓を最大化した。UIF-03-22の2曲線付きSegmentを使い、第1 PartとCCを開いて150 pt／小節、停止中、カーソル0で開始した。両幅で第2小節のTimeSigセルから開き、Tempo Trackを選択。1280 ptではマウスでCancel／OK、900 ptではキーで選択してEsc／Returnを照合した。取消し後はTransportのテンポ欄が空で、文書は未編集のまま。追加後は `1-32: Tempo` が `1: TimeSig` の上に表示され、第1小節先頭とTransportに `120.00` が出た。第2小節のTimeSigセルの黒い選択とカーソル位置を保持した。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-23/prepare.py) · [右クリックメニュー](../../local/evidence/ui-fidelity/UIF-03-23/main-context.jpg) · [取消し後](../../local/evidence/ui-fidelity/UIF-03-23/main-cancel.jpg) · [1280 ptの追加後](../../local/evidence/ui-fidelity/UIF-03-23/main-added.jpg) · [900 ptの追加後](../../local/evidence/ui-fidelity/UIF-03-23/narrow-added.jpg)

追加後のSGPは両幅および変更前のEditメニュー経由と全バイト一致した。元のSGPに対して80バイト増え、増えたRIFFの末端チャンクはTempoの `trkh` と `tetr` の2つ。Tempoは `0xFFFFFFFF`、0 ticksに120.00 BPMが1件。TimeSigの `0x00000001`、0 ticksの4/4と4 grids／拍、既存の音符・CCは入力と一致した。両幅でUndoするとテンポ欄が空に戻り、保存SGPは入力と全バイト一致した。Redo後のSGPは追加直後と全バイト一致。別プロセスで読み直し、Tempo Propertiesの120.00・Measure 1・Beat 1・Tick 0と、TimeSigの4/4を確認した。[追加したSGP](../../local/evidence/ui-fidelity/UIF-03-23/main-added.sgp) · [別起動のTempo Properties](../../local/evidence/ui-fidelity/UIF-03-23/reopen-properties.jpg) · [別起動のTime Signature Properties](../../local/evidence/ui-fidelity/UIF-03-23/reopen-timesig.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-23/verification.json)

別起動から書き出したSMFは、Tempo追加前のUIF-03-22のSMFと全バイト一致した。追加前後の先頭2小節を48 kHz・ステレオ・16 bitで書き出したWAVも全バイト一致し、192,000フレームの非無音PCMを確認した。ReleaseビルドとCTest 144件が成功し、候補ZIPの解凍検査と実行ファイルの一致を確認した。[SMF](../../local/evidence/ui-fidelity/UIF-03-23/main/Tempo-initial-120.mid) · [WAV](../../local/evidence/ui-fidelity/UIF-03-23/added.wav) · [CTest](../../local/evidence/ui-fidelity/UIF-03-23/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-23/release-archive.sha256)

## 受入と残差

TimeSigセルからの追加、行順、初期テンポ、選択の保持、保存・Undo／Redo・別起動を受入。Offsetは原版3.026秒、Mac 3.027秒。原版のTimeSig選択内に見える薄い拍線とTransportテンポ欄のスピンボタンは残差。Macの素材には原版で表示されるBands行がないため、TempoとTimeSigの2行を照合した。原版のキー操作は資料で未観測。Core Audio callbackと実音の録音・聴取は今回の検証範囲外。[アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-23/accessibility.json)
