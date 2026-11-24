# UIF-03-30 Segment LengthのExtension bars入力と取消し

## 原版の根拠と受入条件

指定コミットのうち `4eb8218` で追加されたSEG-10の本文と掲載49枚を本文順に確認した。今回の照合対象は図1〜10。TimeSig 4/4・4分割と空のMarker Trackを持つ4小節のSegmentで、Extension barsは0、Display pick-up barはオフ。下矢印で0→32767、上矢印で32767→0。入力中の `-1` はTabで0に戻り、フォーカスがチェック欄へ進む。9999から上矢印で10000、10桁の9999999999を確定すると32767。32767・オンからCancelすると、Lengthを開き直した時点で0・オフ。全段階で4 Measuresと0:08:000を表示し、取消し後はルーラーと保存値が元の状態になることを受入条件とした。[原版の本文](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#ダイアログの上下限と-cancel) · [原版の初期値](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-02-length-dialog.jpg) · [原版の取消し直前](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-09-cancel-preview.jpg) · [49枚の資料一覧](../../local/evidence/ui-fidelity/UIF-03-30/original-files.txt)

Macの入力は新規の `PickupLength.pro` と `Segment1.sgp` を現行の形式ライブラリで作成した。長さ12288 ticks、Start 0、TimeSig 4/4・4分割、空のMarker 1トラック、Tempo・Sequenceなし。macOS 15.6.1のRetina 2倍で、本体1280×828 ptと900×828 pt、子窓最大化、停止中、96 pt／小節。Treeの文書行を選んでF11を押し、Segment PropertiesのLengthから開いた。修正前のMacはExtension barsが固定ラベルでチェック欄も無効。ルーラーと格子は4小節目の後にも続いていた。[入力の作成コード](../../local/evidence/ui-fidelity/UIF-03-30/make-input.cpp) · [比較用設定](../../local/evidence/ui-fidelity/UIF-03-30/prepare.py) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-30/original.sha256)

## 修正とReleaseでの照合

Extension barsに61×16 ptの数値欄と上下矢印を設け、Display pick-up barには12 pt角のチェック欄を使った。スピンと上下キーは0〜32767で循環し、文字入力はフォーカスを離れたときに範囲内へ補正する。MeasuresやClocktimeの計算から追加小節の入力を独立させた。Sequence Partがない状態で編集でき、図11〜15のとおり各値を個別にOKしても、開き直すと0・オフに戻った。Timelineの共通ルーラーとTempo・TimeSig・Marker側の表示に本体終端を反映し、この素材では第4小節の後が白くなる。原版は96 px／小節、Macは192実ピクセル＝96 pt／小節で、取消し前後のルーラー、TimeSig、Markerの終端位置が一致した。[ダイアログ実装](../../apps/desktop/src/editors/SegmentCreation.cpp) · [原版とMacのダイアログ比較](../../local/evidence/ui-fidelity/UIF-03-30/dialog-comparison.png) · [ルーラー比較](../../local/evidence/ui-fidelity/UIF-03-30/timeline-comparison.png)

通常幅では上下のスピンをクリックして0↔32767、負数入力→Tabで0、9999→上スピンで10000、9999999999→Tabで32767を確認した。Spaceでチェックを入れ、CancelでLengthボタンへフォーカスが戻った。狭幅ではMeasuresからClocktimeを経由してExtension barsへTabで移動し、上下キーで両端を循環させた。負数入力とTab補正、上限超過の補正、チェック欄のクリック、Escを確認した。両幅で再表示は0・オフ。通常幅の再保存後に別プロセスで同じProjectを開き、4小節・8秒と初期値0・オフを確認した。SGPとPROは入力と全バイト一致した。File Save後の終了時には検証用Projectの保存確認が出たため、保留中のProject変更を破棄して別起動した。[負数からTab](../../local/evidence/ui-fidelity/UIF-03-30/main-negative-tab.jpg) · [10000](../../local/evidence/ui-fidelity/UIF-03-30/main-five-digits.jpg) · [狭幅の取消し前](../../local/evidence/ui-fidelity/UIF-03-30/narrow-preview.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-03-30/reopen-dialog.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-30/accessibility.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-30/verification.json)

UIF-03-29のSegmentを同じ横位置で開き、12:3:159でTransportが120.00を示すことと、薄い96.50・4/4、Sequenceと両CCの目盛りを再照合した。対象画像領域は前ケースと画素一致した。Releaseのビルド、起動、CTest 144件、候補ZIPの展開検査と実行ファイルの照合が成功した。[第12小節の再確認](../../local/evidence/ui-fidelity/UIF-03-30/regression-ruler.jpg) · [CTest](../../local/evidence/ui-fidelity/UIF-03-30/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-30/release-archive.sha256)

## 受入と残差

TimeSigとMarkerのみの素材で、入力境界、Cancel／Esc、4小節と換算、再保存と別起動を受入。Sequenceを持つSegmentでは既存の無効状態を維持し、保存と行の表示は図16以降のケースへ引き継ぐ。ダイアログのタイトルバーとラジオの選択印、Markerの地色に原版との差が残る。原版の上下キーとEscの直接観測、再生・録音は今回の検証範囲外。
