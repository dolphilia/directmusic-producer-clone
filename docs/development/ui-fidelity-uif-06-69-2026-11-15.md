# UIF-06-69 Chord・Chordmap・Signpostの追加と配置

## 原版の資料と比較入力

O。図09はルーラーから開いたSegment1のAdd New Tracks。Chord Trackを選び、Shift+↓でChordmap Trackも選ぶ。青い選択は2行で、OKとCancelが右に縦並び。図15ではSignpost Trackを追加した後、TimeSigの下にChordmap、Signposts、Chordsが並び、3行のグループは1。SequenceはPChannel 1、2、10の3行とも折り畳まれ、Band0と既存のテンポ・拍子が見える。本文と2図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容とSHA-256が一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md#追加と拍単位の挿入) · [図09](../../legacy/windows/docs/analysis/original-gui/figures/harm-09-select-chord-and-map.jpg) · [図15](../../legacy/windows/docs/analysis/original-gui/figures/harm-15-signpost-added.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-69/reference.sha256)

L・I。原版のSEG-09時刻付き素材とSEG-14の凍結ファイルは作業ツリーとGit履歴で見つからなかった。UIF-06-08の生成手順を基に、和声トラック追加前のSegment1と空のSegment2を持つ合成Project2を作った。Segment1はTempo 120.00→96.50、4/4→6/8、PChannel 1・2・10のSequence、Band0の6トラック。4音は原版画像の青い印を目安に配置した合成値。macOS 15.6.1のReleaseで子窓を最大化し、1280／900 pt（画像2560×1656／1800×1656 px）で比較した。1280 ptは2段拡大して第1小節の論理幅を約150 ptに合わせ、900 ptは1段縮小した。[先行素材の来歴](ui-fidelity-uif-06-08-2026-11-15.md#原版と入力) · [合成入力の生成](../../local/evidence/ui-fidelity/UIF-06-69/fixture.cpp)

## 追加操作と行の表示

L。修正前のルーラーは右クリック位置をメニューに渡さず、ポップアップの項目を画面採取できなかった。ルーラーからはクリック位置を渡し、本体内に既存のメニューを表示するようにした。両幅でSequenceを折り畳み、ルーラーを右クリックしてAdd Track(s)...を選択。Chord TrackのクリックとShift+↓で青い2行を確認した。1280 ptはCancelボタン、900 ptはEscで取り消し、Treeの未保存マークが付かず、Segment1.sgpが全バイト一致することを確認した。再度同じ2項目を選び、1280 ptはOK、900 ptはReturnで確定した。Add New Tracksの窓は原版310×294 px、Macの両幅で論理310×294 pt。ナビゲーションと選択数が一致した。[ルーラーの変更](../../apps/desktop/src/editors/Timeline.cpp#L5377) · [修正後のメニュー](../../local/evidence/ui-fidelity/UIF-06-69/wide-ruler-fixed.txt) · [2行選択](../../local/evidence/ui-fidelity/UIF-06-69/wide-two-selected.jpg) · [900 ptの取消し後](../../local/evidence/ui-fidelity/UIF-06-69/narrow-cancelled.txt)

L。次のAdd New TracksではSignpost Trackだけを選んだ。TimeSigの下にChordmap、Signposts、Chords、Sequence 3行、Bandsの順が両幅で見え、和声3行はグループ1。背景が一面の灰色だった和声3行に既存の帯と見出しの描画を適用し、空セルの淡いグラデーション、薄紫の見出し、Chordmap第2小節以降の網掛けを照合した。原版の和声行は約22 px、Macは24 pt。MacのSequence操作行、Chord見出しのKey表記、網掛けの模様、ルーラーメニュー全体の項目構成は外観差として記録した。[描画の変更](../../apps/desktop/src/editors/Timeline.cpp#L4599) · [修正前の和声3行](../../local/evidence/ui-fidelity/UIF-06-69/before-harmony-surface/wide-harmony-detail.jpg) · [修正後の行順](../../local/evidence/ui-fidelity/UIF-06-69/wide-harmony-detail.jpg) · [原版ルーラーメニューの参考図](../../legacy/windows/docs/analysis/original-gui/figures/loop-12-ruler-menu.jpg)

## 保存と判定

L。2行追加後とSignpost追加後を保存した。独立したRIFFの読取で、既存6トラックとトラック一覧以外のチャンクが全バイト一致。物理順ではChord、Chordmap、Signpostが末尾へ追加され、3件ともグループ1でイベントなし。PROはSegment1の参照にある更新時刻とサイズのみ更新され、Segment2.sgpは全バイト一致した。両幅の最終Segment1.sgpは同一。別プロセスでProject2を復元し、和声3行とSequenceの折り畳みを確認した。Releaseを再ビルドし、CTest 145件すべて成功した。[別起動後の900 pt](../../local/evidence/ui-fidelity/UIF-06-69/narrow-reopened-detail.jpg) · [RIFFとプロセスの照合](../../local/evidence/ui-fidelity/UIF-06-69/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-69/ctest-release.log)

図09・15を目視（2／22）。ルーラーからの入口と和声3行の描画を修正し、複数選択・取消し、行順、グループ、保存と別起動を受入。原版の生SGPとの直接比較、レイアウトとメニューの残差は保留。次は図36・37で第2小節第2拍の空セルからChordを挿入し、選択とPropertiesの初期表示を照合する。[資料台帳](../plans/macos-original-gui-source-register.md)
