# UIF-07-40 Mute欄の折りたたみ

## 原版と比較入力

O。図65を目視した。1280×752 px、96 DPI。PChannel 2〜5を表示したMute欄を右端のボタンで閉じると、高さ約22 pxの1行になり、左寄りに `PChannel(s): 1-16.` が出る。拍の縦線、PChannelの番号列と専用スクロールは消え、時刻線はx=481、Offsetは `00:00:02.746`。上のBands行と小節の位置は保たれ、下のLyricとMarkerは上に詰まる。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#remap-と-pchannel-一覧) · [図65](../../legacy/windows/docs/analysis/original-gui/figures/evt-65-mute-collapsed.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-40/original-collapsed-crop.png)

L。UIF-07-39のProject2と幅別の設定を複製した。変更前のReleaseを1280 ptで開くとPChannel 2〜5が復元された。折りたたむと22 ptの1行になったが、拍の縦線が残り、要約の末尾にピリオドがなかった。要約を先に修正した候補でも、右端のボタンをマウスで押すとTimelineからフォーカスが外れ、Option＋→で時刻が進まなかった。[比較入力](ui-fidelity-uif-07-39-2026-11-16.md#保存と別起動) · [変更前の画面](../../local/evidence/ui-fidelity/UIF-07-40/baseline-collapsed-crop.png) · [フォーカス修正前のキー入力後](../../local/evidence/ui-fidelity/UIF-07-40/before-focus-pointer-right.txt)

## 表示と操作

I・L。折りたたみ行の拍線を除き、先頭に小さい字で `PChannel(s): 1-16.` を出した。Mute欄のマウス押下でTimelineにフォーカスを渡す処理を右端のボタンにも適用した。両幅で実際にボタンを押し、行が50 ptから22 ptへ縮み、Bandsは同じ位置、LyricとMarkerは28 pt上へ移ることを画像で照合した。時刻線の横位置とOffset 2.746秒を保持し、Timelineの縦・横スクロール位置は0のままだった。クリックの直後もOption＋→／←で4219→4220→4219 clocksと移動した。要約の濃い画素は原版88×9 px、Mac約75×7.5 ptで、字形・幅、右端ボタンの枠と背景の濃淡に差が残る。[折りたたみ行の描画](../../apps/desktop/src/editors/Timeline.cpp#L3797) · [ボタン押下](../../apps/desktop/src/editors/Timeline.cpp#L2613) · [1280 ptの表示](../../local/evidence/ui-fidelity/UIF-07-40/wide-collapsed-crop.png) · [900 ptの表示](../../local/evidence/ui-fidelity/UIF-07-40/narrow-collapsed-crop.png) · [900 ptのOption＋→](../../local/evidence/ui-fidelity/UIF-07-40/narrow-right.txt)

## 保存と別起動

L・D。幅別の表示設定に折りたたみ状態と、それまでの先頭PChannel 2を記録した。別プロセスでSegment1を開き、両幅で要約行と時刻線が復元された。`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` は比較入力とバイト列・更新時刻が一致した。Group 1のMute区間2件、PChannel 3から6へのRemapとOriginalへの復帰、PChannel一覧1〜16をRIFFでも照合した。Releaseのコンパイル・リンクとCTest 145件が成功した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-40/wide-reopened-crop.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-40/narrow-reopened-crop.png) · [画像とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-40/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-40/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-40/ctest-release.log)

図65を目視し、MarkerとMute資料は累計19/27。次は今回のProject2と折りたたみ状態を復元する幅別の設定を使い、図66の再展開を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-66-mute-expanded.jpg)
