# UIF-03-28 TimeSigの再編集と取消し

## 原版の根拠と受入条件

- O。第4小節の既存6/8を選び、ダブルクリックではこの試行でPropertiesが開かず、F11で開いた。音符ボタンから `Change Time Signature` を開き、拍数を6から5へ減らす。分母8と3分割は保持される。Cancel後のTime Signature Propertiesには6/8と分割記号3が同じボタンに表示され、点線フォーカスがそのボタンに戻る。Measureは4。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md#time-sig-とグリッド) · [原版の5/8](../../legacy/windows/docs/analysis/original-gui/figures/timed-52-cancel-five-eight.jpg) · [原版のCancel後](../../legacy/windows/docs/analysis/original-gui/figures/timed-53-timesig-cancelled.jpg)
- L。変更前のMacでは既存TimeSigのダブルクリックでPropertiesが開く。Cancelで拍子の値は戻るが、拍子と音符ボタン、分割の表示が別れており、音符ボタンに点線が出ない。変更後はF11、音符ボタン、Cancel／Escとフォーカス復帰を両幅で照合し、取消し前後のカーソルと目盛り、再保存・別起動のバイト一致を確かめる。[変更前のダブルクリック](../../local/evidence/ui-fidelity/UIF-03-28/before-double.jpg) · [変更前のCancel後](../../local/evidence/ui-fidelity/UIF-03-28/before-cancel.jpg)

## 実装と照合

既存TimeSigセルのダブルクリックでは選択を維持し、PropertiesはF11またはコンテキストメニューから開く。空セルの挿入とTempoのダブルクリックは既存経路を使う。Time Signature Propertiesでは拍子と分割記号を74×18 ptのボタンにまとめた。分割記号はダイアログの描画を共有し、ボタンは拍子と分割数をアクセシビリティに公開する。ダイアログを閉じると対象の文書とイベントが同じ場合にボタンへフォーカスが戻る。[取消し後の外観比較](../../local/evidence/ui-fidelity/UIF-03-28/cancel-comparison.png) · [5/8プレビューの比較](../../local/evidence/ui-fidelity/UIF-03-28/preview-comparison.png) · [Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [Properties](../../apps/desktop/src/editors/ProducerProperties.cpp)

UIF-03-27の6/8・3分割を保存したSegmentで照合した。macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、停止中、Timelineの左端4902 ticks。両幅で第4小節の既存TimeSigをダブルクリックしてもPropertiesは開かず、F11で6/8・Measure 4・3分割を表示した。通常幅は拍数スピンの下とCancel、狭幅は下キーとEscで5/8・3分割を取り消した。両幅で点線フォーカスが拍子ボタンに戻った。通常幅ではSpaceで再び開き、編集前の6／8／3を確認した。[入力作成](../../local/evidence/ui-fidelity/UIF-03-28/prepare.py) · [通常幅のCancel後](../../local/evidence/ui-fidelity/UIF-03-28/main-cancel.jpg) · [狭幅のEsc後](../../local/evidence/ui-fidelity/UIF-03-28/narrow-cancel.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-28/accessibility.json)

取消し後のカーソルは4:2:23、Offset 6.313秒、Transportは120.00。両幅のルーラー、Sequence、PBend、Expressionで、取消し前後と別起動後の第4〜6小節の測定線が画素単位で一致した。再保存SGPと別起動後に再保存したSGPは入力と全バイト一致。検証用Projectも変更後の両幅で全バイト一致した。変更前の比較用Projectに限り終了時の保存でファイル参照の時刻・サイズ欄が更新され、SGPは入力と一致した。[取消し後のTimeline](../../local/evidence/ui-fidelity/UIF-03-28/main-timeline.jpg) · [別起動のProperties](../../local/evidence/ui-fidelity/UIF-03-28/reopen-properties.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-28/verification.json)

別起動で書き出したSMFと0〜12288 ticksの48 kHz WAVは前ケースと全バイト一致。ReleaseビルドとCTest 144件が成功し、候補ZIPの解凍検査と実行ファイルの一致を確認した。[SMF](../../local/evidence/ui-fidelity/UIF-03-28/main/Segment1.mid) · [WAV](../../local/evidence/ui-fidelity/UIF-03-28/resaved.wav) · [CTest](../../local/evidence/ui-fidelity/UIF-03-28/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-28/release-archive.sha256)

## 受入と残差

既存TimeSigの選択、F11での再編集、5/8のCancel／Esc、フォーカス復帰、6/8と3分割の保持、保存・別起動を受入。原版のダブルクリックは本文にある1試行を反映した。原版とMacでウィンドウ枠とタイトルバー、文字と分割記号の描画に差が残る。Core Audio callbackと実音の録音・聴取は今回未検証。
