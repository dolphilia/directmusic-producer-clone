# UIF-06-12 Partタブの名前とPChannel

## 原版と入力

O。SEG-14の図10とPart追試の図20・21・22・23・37を個別に目視した。Partタブ上段は左からName、PChannelの数値と上下スピン、プロジェクトのPChannel名。原版では13→12で音符のある行が空の12より上に、12→11で元の11の表示より上に移った。Tabで `Bird Edit` を確定し、別起動後は先頭行のPChannel 10と名前を選択して確認している。原版の最終表示は4行、保存時の `prfc` は11・12・10の3参照だった。[初期Partタブ](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-10-pattern-properties.jpg) · [13のPartタブ](../../legacy/windows/docs/analysis/original-gui/figures/partf-20-part-properties.jpg) · [12への移動](../../legacy/windows/docs/analysis/original-gui/figures/partf-21-move-to-12.jpg) · [11への移動](../../legacy/windows/docs/analysis/original-gui/figures/partf-22-move-to-11.jpg) · [改名](../../legacy/windows/docs/analysis/original-gui/figures/partf-23-rename.jpg) · [別起動](../../legacy/windows/docs/analysis/original-gui/figures/partf-37-reopened-bird-edit.jpg) · [観測手順](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md)

D・L。配布物の `SSBird.sgp` を取得台帳のSHA-256で照合した。内蔵Patternは1/4・8小節でPChannel 11にPartRefが1件。元のPartRefの `pref/UNFO/UNAM` に `Pattern` があり、対応する `part` に名前欄はなかった。これを含む以前のFarmGame作業コピーから、元の11、空の12、音符を持つ独立した13の3参照を作った。12と13には別々のGUIDを付け、11の `Ocarina`、12の `SFX` は既存のプロジェクト名を使った。この作業コピーでは各参照を1回表示する。[取得台帳](../../legacy/windows/docs/acquisition-manifest.json) · [比較用コピーの作成手順](../../local/evidence/ui-fidelity/UIF-06-12/prepare.py) · [原版HelpのPart Properties](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/partproperties.htm) · [Microsoft SDKのPattern Track Form](https://documentation.help/DirectMusic/patterntrackform.htm)

## macOS Release版での表示と操作

L・I。修正前のPartタブは `Unknown / PChannel 13` の要約と子窓への入口だった。391 × 200 ptの浮動窓に元資料と同じ順で上段3欄を配置した。PartRefに名前がある場合はその名前を読み、従来のMac保存データではPartの名前を使う。上段の下でPartの拍子と長さを表示し、他の既存設定へはPart Settingsから進む。TimelineはトラックごとにPChannelの昇順とし、同番号は後ろのPartRefを上に出す。観測した移動順を再現するために採用した規則で、RIFF内の参照順を保持する。[修正前](../../local/evidence/ui-fidelity/UIF-06-12/baseline.jpg) · [1280 ptの上段](../../local/evidence/ui-fidelity/UIF-06-12/wide-part.jpg) · [900 ptの上段](../../local/evidence/ui-fidelity/UIF-06-12/narrow-part.jpg)

L。1280 ptでF11からPartを選び、下スピンで13→12→11と変更した。PChannel名は13→SFX→Ocarinaに追従し、12の空行より、同番号の11行より、編集中の行が上に移った。入力欄の外にフォーカスを移してUndo／Redoし、同じ参照の表示が12と11を往復した。名前をEscで取り消した後、Tabで `Bird Edit` を確定。両方の11を選び直して名前を比較し、編集対象だけを10へ移した。900 ptでは番号を直接入力し、Escで13へ復帰、Tabで11へ確定。PChannel名を `Bird Bus`、編集したPartRefの名前を `Bird Other` とし、PartRef名のUndo／Redoを確認した。[12の上段](../../local/evidence/ui-fidelity/UIF-06-12/wide-moved-12.jpg) · [12の行順](../../local/evidence/ui-fidelity/UIF-06-12/wide-two-twelves.jpg) · [11の行順](../../local/evidence/ui-fidelity/UIF-06-12/wide-two-elevens.jpg) · [操作と対象の記録](../../local/evidence/ui-fidelity/UIF-06-12/accessibility.json)

## 保存・別起動と残項目

L。1280 ptの別起動では10・11・12の順で先頭の `Bird Edit` を復元。900 ptでは11・11・12の順で、11の `Bird Other` と `Pattern` が別の名前のまま、どちらもプロジェクトの `Bird Bus` を表示した。独立RIFF読取りでは対象 `prfc` のPChannelと `pref/UNAM` が変わり、保存順は11・12・10／11・12・11。参照GUID、残り2参照、3つのPart本体、Group・Flagsと他トラックをバイト照合した。PROの変更は対象SGPの時刻・サイズと、900 ptで変更した11の `pjpn` の名前。別の20ファイルは入力と一致した。Release CTest 145件成功。[1280 ptの復元](../../local/evidence/ui-fidelity/UIF-06-12/wide-reopened.jpg) · [900 ptの行順](../../local/evidence/ui-fidelity/UIF-06-12/narrow-timeline-reopened.jpg) · [900 ptの復元](../../local/evidence/ui-fidelity/UIF-06-12/narrow-reopened.jpg) · [独立検証](../../local/evidence/ui-fidelity/UIF-06-12/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-12/ctest-release.log)

UIF-06-12はPartタブ上段の配置、名前と番号、同番号での行移動を修正して受入。保存した順と画面の順の対応は今回の3参照で照合した。原版の同一参照の複数表示、Broadcast PChannelの編集、変更後の演奏は未照合。Partタブの下段は既存の設定画面への入口を使う。次はUIF-06-13でVariationsのPlayとLock IDを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
