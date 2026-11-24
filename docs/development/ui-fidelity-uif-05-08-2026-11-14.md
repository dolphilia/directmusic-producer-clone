# UIF-05-08 Add/Remove PChannelsで2と10を追加する

## 原版の観測

O。DirectMusic Producer 5.3.0.900の3枚を目視した。Band0の行から開く幅340 px、高さ194 pxのダイアログは、左に白地のPChannels一覧とRemove Selected、右にAdd PChannelの枠と候補番号のスピン、右下にOKとCancelを置く。初期状態は一覧1、候補2。操作記録ではAddで2が増えて候補3になり、10を入力してAddすると一覧1・2・10、青い選択行10、候補11になる。OK後はOrgan 1、灰色のPiano 1、灰色のStandardが並ぶ。格子では赤い1が右上、灰色の10が中央付近にあり、右下は `Pan R29 Vol 92`。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#pchannel-210ドラムキットと-dls) · [初期状態](../../legacy/windows/docs/analysis/original-gui/figures/timed-73-band-pchannels-dialog.jpg) · [確定前](../../legacy/windows/docs/analysis/original-gui/figures/timed-78-band-pchannels-ready.jpg) · [確定後](../../legacy/windows/docs/analysis/original-gui/figures/timed-79-band-three-channels.jpg)

## macOS Release版の修正と照合

L。UIF-05-07でOrgan 1を保存したSegment1とBand Studyを3組に複製した。macOS 15.6.1、Retina 2×、Band0を最大化。修正前も候補2→3→11とCancelで1行への復帰を確認した。ダイアログは512×302 ptで、番号入力にスピンがなかった。[修正前の確定前画面](../../local/evidence/ui-fidelity/UIF-05-08/baseline-ready.jpg)

340×194 ptの浮動ダイアログに詰め、左の一覧とRemove Selected、右のAdd PChannelとスピン、右下のOK／Cancelを原版の配置に近づけた。行を右クリックした位置に共通のメニュー描画で4項目を表示する。候補欄のReturnはAdd、Escは取消し。OKで編集中の一覧をまとめてBandに適用する。スピンと上下キーで候補を1ずつ変更できる。[ダイアログの実装](../../apps/desktop/src/editors/PChannelListDialog.h) · [右クリックの実装](../../apps/desktop/src/editors/BandEditor.cpp) · [Macのメニュー](../../local/evidence/ui-fidelity/UIF-05-08/main-menu.jpg) · [Macの確定前](../../local/evidence/ui-fidelity/UIF-05-08/main-ready.jpg)

1280／900 ptで右クリックから開き、候補2→3→11と一覧1→1・2→1・2・10を確認した。1280 ptではスピンをクリックし、Cancelボタンで取り消した。900 ptでは候補欄からReturnで追加し、Escで取り消した。両幅で1行に戻り、取消し後に保存したSGPは入力と全バイト一致。再度追加してOKを押すと、Organ 1と未割当のPiano 1・Standard、右上の赤い1と中央付近の灰色の10、`Pan R29 Vol 92` を確認した。1280 ptではUndo 1回で1行に戻り、Redoで3行に復元した。900 ptの別起動でも3行が復元された。[1280 ptの確定後](../../local/evidence/ui-fidelity/UIF-05-08/main-ok.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-05-08/narrow-reopened.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-08/ax.json)

両幅で保存したSGPは全バイト一致。RIFFの葉を独立に比較すると `bins` が2件増え、既存の葉は一致した。保存PChannelは0・1・9。元のOrgan 1はパッチ16、フラグ `0x1163`、Pan／Vol 92。追加した2件のパッチは0と `0x80000000`、フラグはともに `0x1100`、Pan／Volは64。イベント時刻の論理2304・実2303 ticksと3組のPROを保持した。[独立照合](../../local/evidence/ui-fidelity/UIF-05-08/verification.json)

共用するToolGraphのInsert PChannel GroupとMute TrackのAdd/Remove PChannelsでAdd Next 16と取消しを確認し、MuteのRemapも開いて取り消した。回帰用素材7ファイルのSHA-256が一致。Release CTestは145件成功。Macはネイティブタイトルバーを使い、Band一覧の下に操作ボタンとDLS Download Keysが残る。追加と取消し、確定、保存と復元を修正して受入。PChannel 10のInstrument有効化とドラム音色の選択は後続ケースで照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-08/ctest-release.log)
