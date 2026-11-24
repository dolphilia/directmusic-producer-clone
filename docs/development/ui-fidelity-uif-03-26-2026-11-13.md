# UIF-03-26 TimeSigの空小節と初期4/4

## 原版の根拠

- O。第4小節の空のTimeSigセルをクリックすると、行が淡黄色になり、1小節が濃紺から黒で選ばれる。中の3本の拍線と、押した位置のカーソルが見える。図34のOffsetは6.300秒。[原版の空小節](../../legacy/windows/docs/analysis/original-gui/figures/timed-34-timesig-empty-bar.jpg)
- O。InsertでTime Signature Propertiesが開き、初期値は4/4・Measure 4。値の右の音符ボタンから `Change Time Signature` を開く。拍数4が選択され、分母4と1拍の分割欄、右上にOKとCancelがある。4分割は既存の4/4から継承するMacの照合値。掲載資料で実際に保存した原版の第4小節は、後続操作で確定した6/8・3分割。[原版のProperties](../../legacy/windows/docs/analysis/original-gui/figures/timed-35-timesig-insert.jpg) · [原版のダイアログ](../../legacy/windows/docs/analysis/original-gui/figures/timed-36-timesig-change-dialog.jpg) · [原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md#time-sig-とグリッド)

## 実装と照合

変更前のReleaseでも第4小節に4/4を挿入できた。選択の塗りで拍線が隠れ、挿入直後にカーソルが小節頭の4:1:0へ移った。選択を濃紺から黒のグラデーションにし、選んだTimeSigトラックの拍線を内側に描いた。Insert後もクリック位置を保持し、イベントは小節頭に置く。拍数や分割だけを編集した場合も同じカーソルを保ち、Measureを変更した場合は移動先を選ぶ。[選択の比較](../../local/evidence/ui-fidelity/UIF-03-26/selection-comparison.png) · [変更前の挿入後](../../local/evidence/ui-fidelity/UIF-03-26/before-insert-closed.jpg) · [Timeline](../../apps/desktop/src/editors/Timeline.cpp)

Time Signature Propertiesに角形タブと凹型の値欄を使い、音符ボタンとMeasureスピンの位置を原版に合わせた。拍子ダイアログは377×162 ptの内容領域にし、角形のTime Signature／Grid枠、拍数の上下スピン、右上のOK／Cancelを配置した。開いたときは拍数の値を選択し、数値キー・上下キー・Return／Escを入力欄から使える。Beatは既存のクラシックコンボに接続し、保存済みの値と数値での分割入力を引き継いだ。[Propertiesの比較](../../local/evidence/ui-fidelity/UIF-03-26/properties-comparison.png) · [ダイアログの比較](../../local/evidence/ui-fidelity/UIF-03-26/dialog-comparison.png) · [ダイアログの実装](../../apps/desktop/src/editors/SegmentCreation.cpp)

UIF-03-25の3件のTempoと2曲線を含むSegmentを使った。macOS 15.6.1、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、Tree幅120 pt、150 pt／小節、停止中。第4小節が操作できるよう比較時にTimelineの左端を4902 ticksに置いた。両幅で第4小節のTimeSigセルをクリックし、淡黄色の行、1小節の黒い選択、内部の3本の拍線を確認。右クリックのInsertで4/4・Measure 4・4分割が入り、クリック位置の4:1:407とTransportの120.00を保持した。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-26/prepare.py) · [通常幅の挿入後](../../local/evidence/ui-fidelity/UIF-03-26/main-insert-closed.jpg) · [狭幅の挿入後](../../local/evidence/ui-fidelity/UIF-03-26/narrow-insert-closed.jpg)

音符ボタンで開いたダイアログの拍数、分母、分割がすべて4であることを両幅で確認した。通常幅はスピンで拍数を5にしてCancel、狭幅は上キーで5にしてEscで取り消した。いずれもPropertiesの4/4とMeasure 4へ戻った。保存SGPは両幅と変更前で全バイト一致。`tims` に9216 ticksの4/4・4分割が8バイト増え、先頭のTimeSigとTempo、Sequenceの音符・CCのチャンクは入力と一致した。通常幅のUndo後のSGPは入力に、Redo後は挿入直後に全バイト一致。別起動で4/4・Measure 4・4分割を読み直し、同じ値でReturn確定した後のSGPも一致した。[取消し前の拍数5](../../local/evidence/ui-fidelity/UIF-03-26/main-preview.jpg) · [Escで戻ったProperties](../../local/evidence/ui-fidelity/UIF-03-26/narrow-cancel.jpg) · [別起動のProperties](../../local/evidence/ui-fidelity/UIF-03-26/reopen-properties.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-26/verification.json)

別起動のSMFは9216 ticksの4/4メタイベントだけが増え、Tempo・音符・CCは前ケースと一致した。先頭4小節の48 kHzステレオWAVは挿入前後で386,283フレーム、全バイト一致した。ReleaseビルドとCTest 144件が成功し、候補ZIPの解凍検査と実行ファイルの一致を確認した。[SMF](../../local/evidence/ui-fidelity/UIF-03-26/main/Segment1.mid) · [WAV](../../local/evidence/ui-fidelity/UIF-03-26/after-meter.wav) · [CTest](../../local/evidence/ui-fidelity/UIF-03-26/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-26/release-archive.sha256)

## 受入と残差

空小節の選択と拍線、4/4の挿入、ダイアログ初期値と取消し、保存・履歴・別起動を受入。クリック位置のOffsetは原版6.300秒、Mac 6.313秒。Time Signature PropertiesにはMacで4分割を確認できる表示を残した。Gridの分割欄は原版の音符記号に対しMacは数値表示で、分母の候補と6/8への変更は次のケースで扱う。原版の4/4挿入直後のSGPは資料にない。Core Audio callbackと実音の録音・聴取は今回未検証。[アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-26/accessibility.json)
