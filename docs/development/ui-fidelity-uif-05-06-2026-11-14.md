# UIF-05-06 Band0のPChannel(s) Propertiesで保存値を確認する

## 原版の観測

O。DirectMusic Producer 5.3.0.900の `timed-67-band-ch1-properties.jpg` を目視した。Piano 1の行をダブルクリックすると `Band0: PChannel(s) Properties` が開く。幅391 pxの切り出しにPChannelタブ、番号1、Instrumentのチェック、Piano 1と `GM (0, 0, 0)` が見える。Instrumentの下にVol 92とPan R29が縦に並び、両方のチェックが入っている。右にはTranspose、PB Range、Rangeが並ぶ。原版画像はPropertiesの切り出しで、親窓に対する位置は写っていない。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#パン音量と-organ-1) · [原版のProperties](../../legacy/windows/docs/analysis/original-gui/figures/timed-67-band-ch1-properties.jpg)

## macOS Release版の修正と照合

L。UIF-05-05で保存したBand StudyとSegment1を3組に複製した。macOS 15.6.1のRetina 2×で、各組を別のプロセスで開いた。修正前は同じダブルクリックでPropertiesが開き、保存されたパンの生値92を読めた。縦長フォームの表示範囲はPanまでで、Volと適用状態の確認にはスクロールが必要だった。[修正前の表示](../../local/evidence/ui-fidelity/UIF-05-06/baseline.jpg)

原版の並びに沿ってPChannelタブを設け、Instrumentの下にチェックとスピン付きのVol・Pan欄、右にTranspose、PB Range、Rangeを置いた。パン表記はBandの格子と共通の変換を使う。Program、Bank、Percussion、DLS Download Keys、半音単位の移調、Band名、イベント時刻の既存欄はDetailsに置いた。行をダブルクリックして開き直すとPChannelタブに戻る。浮動ウィンドウを幅391 ptで開き、PChannel用の位置とサイズを他のPropertiesとは別に記憶する。PB Rangeの表示はBandの保存フィールドと有効フラグを読む。今回の素材では適用フラグがオフのため、既定値の2半音を表示した。[フォームの実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [ウィンドウ配置の実装](../../apps/desktop/src/Main.cpp) · [Bandの保存形式](https://learn.microsoft.com/en-us/previous-versions/ms807928(v=msdn.10))

1280／900 ptの両方で、別起動後にBand0のPiano 1をダブルクリックし、PChannel 1、Instrument有効、Piano 1、GM (0, 0, 0)、Pan R29、Vol 92、両チェックをスクロールなしで確認した。閉じると最大化したBand0に戻り、一覧とステータスバーの `Pan R29 Vol 92` を保持した。1280 ptではVolをスピンで93にしてUndo、900 ptではPanのチェックを外して欄が無効になることを確認してUndoした。再表示で両チェックと保存値に戻った。[1280 ptでの配置](../../local/evidence/ui-fidelity/UIF-05-06/main-reopened.jpg) · [900 ptでの配置](../../local/evidence/ui-fidelity/UIF-05-06/narrow-reopened.jpg) · [Propertiesの拡大](../../local/evidence/ui-fidelity/UIF-05-06/narrow.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-06/ax.json)

保存後のSGPは両幅でUIF-05-05の入力と全バイト一致し、3組のPROとSGPは計6ファイルとも入力時のSHA-256に一致した。RIFFの `bins` は保存PChannel 0、GMパッチ0、Pan／Vol 92、フラグ `0x1163`。論理2304・実2303 ticksを保持した。Release CTestは145件成功。既存のBand編集試験に、ピッチベンド範囲と未知データをパン編集で保持する確認を追加した。[独立照合](../../local/evidence/ui-fidelity/UIF-05-06/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-06/ctest-release.log)

PChannelタブの配置、値、両チェック、子窓への復帰と保存を修正して受入。Mac版にはネイティブタイトルバーとDetailsタブがある。比較素材ではTransposeとPB Rangeの適用フラグがオフで、原版画像では両チェックがオン。PriorityとPB RangeはMacでは表示のみで、Rangeの詳細編集はDetailsのDLS Download Keysを使う。今回の照合範囲は保存済みのパン・音量とPropertiesの操作で、再生、録音、聴取は未実施。
