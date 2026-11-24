# UIF-05-60 SfxCowのWave Track表示と折りたたみ

## 原版の観測

O。FarmGameProjectのTreeから既存SfxCowを開くと、グループ1、PChannel 12、Layer aが展開され、青い名前と波形が表示された。短いSegmentの初期表示にはVariation 1〜3と17〜20があり、横ズームを上げると右端の折りたたみボタンまで上段1〜15、下段17〜32が見えた。波形をクリックすると名前と波形が赤、Partの背景が薄黄色になり、赤い位置線がクリック位置へ移る。ヘッダーを選ぶと波形は青に戻る。折りたたむと1行になり、名前とレイヤー、Variationが消える。青い波形と右端の再展開ボタンは残る。[初期表示](../../legacy/windows/docs/analysis/original-gui/figures/wave-04-cow-editor.jpg) · [横ズーム](../../legacy/windows/docs/analysis/original-gui/figures/wave-07-cow-variation-all.jpg) · [波形選択](../../legacy/windows/docs/analysis/original-gui/figures/wave-08-cow-selected.jpg) · [折りたたみ](../../legacy/windows/docs/analysis/original-gui/figures/wave-20-collapse-cow.jpg)

D。配布版FarmGameのSfxCow.sgpは、Track Groupsが1、PChannelの保存値が11、Clock Timeが有効。Wave Partの `wplu/wpcu` は56バイトで、先頭の表示マスクが `0xFFFFFFFF`、オフセット24の表示状態が0。WaveStripMgr.dllではこの値を読み、通常表示で0、最小表示で1を設定する処理を確認した。これを初期表示に使い、既存のMacの文書別View設定があればそちらを復元する。[配布素材の取得](ui-fidelity-uif-05-34-2026-11-14.md) · [原版コードの確認箇所](../../local/evidence/ui-fidelity/UIF-05-60/original-wavepart-view-disassembly.txt) · [保存値の読み取り](../../modules/formats/src/wave_track.cpp#L171)

## macOS Release版の変更と照合

L。修正前は既存SfxCowが折りたたまれ、波形の代わりに名前だけが出ていた。展開すると全32ボタンがSegmentの外まで並んでいた。Segmentの見えている右端に開閉ボタンを置き、収まるVariationだけを固定幅の2段に表示した。1桁と2桁の番号を同じ幅で読み取れるようにした。波形を青、選択した名前と波形を赤、選択されたPartを薄黄色で描く。折りたたみ時は縮めた波形を1行に表示する。[修正前の初期状態](../../local/evidence/ui-fidelity/UIF-05-60/before-open.jpg) · [修正前の展開](../../local/evidence/ui-fidelity/UIF-05-60/before-expanded.jpg) · [ボタンの配置](../../apps/desktop/src/editors/Timeline.cpp#L1322) · [波形の描画](../../apps/desktop/src/editors/Timeline.cpp#L2138)

L。1280／900 ptで元のFarmGameProjectを開き、TreeのSfxCow.sgpの子をダブルクリックした。初期に1〜3と17〜20、横ズームを6段上げると1〜15と17〜32が表示された。波形クリックで赤い位置線が1:2:440へ移り、波形と名前が赤になった。ヘッダーに切り替えると青に戻り、位置線は残った。右端のマイナスで青い波形だけの1行になり、四角ボタンで再展開した。900 ptでは1段さらに拡大するとVariation 16も表示され、別プロセスでMacの折りたたみ設定が復元されることも確認した。[1280 ptの初期表示](../../local/evidence/ui-fidelity/UIF-05-60/main-initial.jpg) · [900 ptの拡大](../../local/evidence/ui-fidelity/UIF-05-60/narrow-zoomed.jpg) · [900 ptの波形選択](../../local/evidence/ui-fidelity/UIF-05-60/narrow-wave-selected.jpg) · [900 ptのヘッダー選択](../../local/evidence/ui-fidelity/UIF-05-60/narrow-header-selected.jpg) · [900 ptの折りたたみ](../../local/evidence/ui-fidelity/UIF-05-60/narrow-collapsed.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-05-60/narrow-reopened.jpg)

修正して受入。Macは `1: 12: Wave` と表示し、原版のPChannel名SFXは試験時のMac設定に登録されていない。波形には既存の128区間のピークを使っているため、原版より細部が粗い。原版の拡大時のボタン位置を見ながらMacの横ズーム段数を選んだ。両幅でSGP・WVPを含む入力21ファイルは全バイト一致し、Release CTest 145件に成功した。既存の `wave_parts` に表示チャンクの有無・短い形式・不明な表示値の確認を追加した。[検証結果](../../local/evidence/ui-fidelity/UIF-05-60/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-60/ctest-release.log) · [形式の回帰試験](../../tests/wave_playback_tests.cpp#L171)
