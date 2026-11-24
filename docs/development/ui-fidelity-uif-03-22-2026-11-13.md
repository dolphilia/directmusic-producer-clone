# UIF-03-22 第2 PartのNo CC Tracksと別起動

## 原版の根拠と受入条件

- O。第1 Partを畳み第2 Partを開くと、PChannel 2のピアノロールと `No CC Tracks` が見え、第1 PartとPChannel 10は畳まれている。親窓を閉じるとSegment1の保存確認が出て、Yesで保存した。RIFFリーフの差は第1・第2 Partの `psqc` にあった。[原版の第2 Part](../../legacy/windows/docs/analysis/original-gui/figures/cc-54-part-two-empty.jpg) · [原版の保存確認](../../legacy/windows/docs/analysis/original-gui/figures/cc-55-close-state.jpg) · [原版の保存記録](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md#取消保存別プロセスでの確認)
- O。別起動では第2 Partだけが開き、Offsetは00:00:00.000。第1 Partを再展開すると第2 Partを開いたままPBendとExpressionが戻り、F11でLinearの0→3071とSineの98→36を確認した。[別起動直後](../../legacy/windows/docs/analysis/original-gui/figures/cc-58-reopen-segment.jpg) · [第1 Partの再展開](../../legacy/windows/docs/analysis/original-gui/figures/cc-59-reopen-first-part.jpg) · [Expressionの値](../../legacy/windows/docs/analysis/original-gui/figures/cc-61-reopened-values.jpg) · [PBendの値](../../legacy/windows/docs/analysis/original-gui/figures/cc-62-reopened-pbend-values.jpg)
- L。変更前のMacでも第2 Partに `No CC Tracks` が出た。第1 Partの2本目のCCレーン境界が、第2 Partの鍵盤とロールを横断して残った。表示だけを変えて親窓を閉じると、設定XMLにPartの開閉を記録して終了した。[変更前の第2 Part](../../local/evidence/ui-fidelity/UIF-03-22/before-part-two.jpg) · [変更前の終了時の設定](../../local/evidence/ui-fidelity/UIF-03-22/before.settings)

1. 1280 ptと900 ptで第2 Partだけを開き、ロールと空CC要約の文字・境界・右端の状態を照合する。
2. 表示だけを変更した場合と、実際にSegmentを編集した場合の終了時の保存確認を比べる。SGPとローカル設定の保存値を照合する。
3. 別起動で第2 Partだけが開いた状態を確認する。第1 Partを再展開し、両曲線のF11、開閉状態、SMFを確認する。

## 実装とReleaseでの照合

CCレーンを表示する条件に、所属するPartが開いていることを加えた。これで第1 Partを畳むとそのCC境界線も消え、第2 Partの鍵盤を横断しなくなった。第1 Partに記憶したCCの展開状態は、再度開いたときに使う。CC要約の本文を11 ptとし、画像で測った `No CC Tracks` の幅は65→60 pt。原版は61 px。右端の無効ボタンにも `No CC Tracks, PChannel 2` を設定した。[Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp) · [第2 Partの比較（左から原版、変更前、変更後）](../../local/evidence/ui-fidelity/UIF-03-22/part-two-comparison.png)

原版は1280×752 px・96 DPI。MacはmacOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、4/4・120 BPM・150 pt／小節、停止中。UIF-03-21でUndo後に保存した2曲線付きSGPを使い、操作開始時のカーソルを7148 ticksにした。両幅で第1 Partを畳み、第2 Partだけを開くと空のCC要約と無効な右端ボタンが見え、PChannel 10は畳まれたままだった。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-22/prepare.py) · [通常幅の第2 Part](../../local/evidence/ui-fidelity/UIF-03-22/main-part-two.jpg) · [900 ptの第2 Part](../../local/evidence/ui-fidelity/UIF-03-22/narrow-part-two.jpg)

表示だけを変えて親窓を閉じた両幅のプロセスは、確認画面を出さずに終了した。Macの開閉状態はProjectと文書のパスの組をキーとする設定XMLに記録される。第1 Partの `expanded=0, ccExpanded=1`、第2 Partの `expanded=1, ccExpanded=0`、PChannel 10の `expanded=0` を確認した。両幅のProjectとSGPは入力と全バイト一致。別起動で第2 Partだけが開き、そこから第1 Partを開くとPBendとExpressionが再展開した。狭幅は前回のProjectを読み込んだ後にTreeからSegment1を開いた。F11ではPBend Linear 0→3071、Expression Sine 98→36を確認した。別起動のSMFは前ケースと全バイト一致した。[表示状態の実装](../../apps/desktop/src/Main.cpp) · [通常幅の終了時設定](../../local/evidence/ui-fidelity/UIF-03-22/main-after-close.settings) · [狭幅の終了時設定](../../local/evidence/ui-fidelity/UIF-03-22/narrow-after-close.settings) · [別起動の両Part](../../local/evidence/ui-fidelity/UIF-03-22/reopen-main-both.jpg) · [SMF](../../local/evidence/ui-fidelity/UIF-03-22/main/Part-view-check.mid)

別の検証用コピーでExpressionの終点を36→37に編集して親窓を閉じると、Projectと変更文書を対象とするSave／Discard／Cancelの確認が出た。Cancelで第2 Partの画面と未保存の編集に戻り、ディスクのSGPは入力に一致。再度閉じてSaveを選ぶと、SGPは `curl` の終点の1バイト、Projectは該当ファイルの `filh` の時刻とサイズ情報だけが変わった。別起動で第2 Partだけが開き、第1 PartのF11で終点37を確認した。ReleaseビルドとCTest 144件が成功し、候補ZIP内の実行ファイルは検証済みのものと一致した。[保存確認の比較](../../local/evidence/ui-fidelity/UIF-03-22/close-comparison.png) · [Cancel後](../../local/evidence/ui-fidelity/UIF-03-22/dirty-cancel.jpg) · [Save後の別起動](../../local/evidence/ui-fidelity/UIF-03-22/dirty-reopen-expression.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-22/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-22/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-22/release-archive.sha256)

### 受入と残差

第2 Partの空CC要約、境界の描画、Partごとの開閉と両曲線の復元を受入。原版は開閉変更だけでSegment単位の5ボタンの保存確認が出て、`psqc` に記録した。Macでは既存のローカル設定とProject単位の3ボタンの確認を使った。原版の開閉前後を比較できるSGPの組はcheckoutにないため、保存確認の一致と `psqc` の相互移行は保留。別起動直後のOffsetは原版00:00:00.000、Macはローカル設定の00:00:04.654。実音の録音・聴取は未照合。[アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-22/accessibility.json)
