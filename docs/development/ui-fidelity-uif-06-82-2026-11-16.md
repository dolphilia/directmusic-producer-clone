# UIF-06-82 別起動後のTreeとChordmap Designer

## 原版と比較入力

O。本文では別起動後にファイル行 `Chordmap1.cdp` をダブルクリックすると、枝が展開して子の `Chordmap1` が選ばれ、Transportの対象が切り替わる。子をダブルクリックするとDesignerが前面になる。図101では最大化した子窓の左に、4/4の目盛り、白鍵色と黒鍵色で区別した降順のパレット、空のChord Path、縦横のスクロールバーがある。右には `→ C1 C2 SP 1〜7 A〜F` の表があり、先頭行のC1が青、SPが斜体の `(new)`。メニューの `Chordmap` は `View` と `Add-Ins` の間にある。本文と図のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#参照先の作成esc-と-undoredo) · [図101](../../legacy/windows/docs/analysis/original-gui/figures/harm-101-chordmap-designer-active.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-82/reference.sha256)

L。UIF-06-81でChordmap割当を保存したProject2を幅ごとに複製した。変更前は通常幅の複製を使った。すべて専用の設定ファイルの最終Projectから復元し、`--open` を使わず起動した。変更前はファイル行のダブルクリックでDesignerが直接開き、Transportは `No primary`。画面上部にパレットのコンボ、左に方眼、右に数値設定が表示された。[比較入力](ui-fidelity-uif-06-81-2026-11-16.md#保存値と判定) · [変更前のファイル行ダブルクリック直後](../../local/evidence/ui-fidelity/UIF-06-82/baseline-file-row.jpg)

## Treeの操作とDesignerの初期表示

L。1280／900 pt、Retina 2×のReleaseで、ファイル行のダブルクリックによる枝の展開、子の青い選択、Transportの `Chordmap1.cdp: Chordmap1` を確認した。その時点の前面は本体で、子のダブルクリック後にDesignerが開く。最大化した通常幅では1〜5小節、狭幅では1〜3小節が見え、両方で表がF列まで収まった。狭幅で境界を左へドラッグして右ペインを広げ、縦スクロールの下矢印1回でChord Pathが33 pt進み、パレットの先頭に `A# M` が現れた。[ファイル行直後のTreeとTransport](../../local/evidence/ui-fidelity/UIF-06-82/wide-file-row-detail.png) · [通常幅](../../local/evidence/ui-fidelity/UIF-06-82/wide-designer.jpg) · [狭幅](../../local/evidence/ui-fidelity/UIF-06-82/narrow-designer.jpg) · [境界移動後](../../local/evidence/ui-fidelity/UIF-06-82/narrow-divider.jpg) · [縦スクロール後](../../local/evidence/ui-fidelity/UIF-06-82/narrow-scrolled-detail.png) · [Treeの処理](../../apps/desktop/src/Main.cpp#L5113)

I。図の寸法を参考に4/4、1拍24 pt、パレット幅80 pt・行高33 ptで描画した。水平範囲の下限20小節とドラッグ可能な7 ptの境界はMac側の設計値。既存の共通スクロールバーと表ヘッダーを使用した。従来の編集フォームへの入口を `Chordmap` メニューにまとめ、`Chordmap Properties` の名前とKey Root、`Chord Path and Signposts` での初期画面への復帰を確認した。Segment1を開くとTransportと再生ボタンがSegmentに戻り、そこからChordmapのファイル行を開くとSegmentは前面に残って再生ボタンが無効になった。Segment1の再選択で再生ボタンは再度有効になった。[レイアウト](../../apps/desktop/src/editors/ChordMapEditor.cpp#L539) · [表の実装](../../apps/desktop/src/editors/ChordMapEditor.cpp#L86) · [Chordmapメニュー](../../local/evidence/ui-fidelity/UIF-06-82/wide-chordmap-menu.txt) · [既存フォーム](../../local/evidence/ui-fidelity/UIF-06-82/wide-details.jpg) · [Segmentへの復帰](../../local/evidence/ui-fidelity/UIF-06-82/wide-segment-restored.txt)

## 保存値と判定

L。変更前と最終版の3プロセスで、各コピーのCDP・PRO・SGP 2本は入力と全バイト・更新時刻が一致した。独立したRIFF読取でCDPのパレット24件、空の `cmap` と `spsq`、Segment1の時刻0の `DMRF` とCDPのGUID一致を確認した。最終版は両幅で同じRelease実行ファイルを使い、通常終了した。Release CTest 145件成功。[入力ハッシュと更新時刻](../../local/evidence/ui-fidelity/UIF-06-82/input-state.json) · [検証結果](../../local/evidence/ui-fidelity/UIF-06-82/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-82/ctest-release.log)

図101を目視し、資料は累計16／31。ファイル行と子ノードの操作順、Transportの対象表示、Designerの初期表示、閲覧後の保存値を確認して受入。原版図では再生ボタンが緑で、Mac版は以前のSegmentを誤って再生しないようChordmap選択中の開始を無効にした。ChordmapのTransport試聴、定規の小ボタンと下部の拡大・縮小、原版生CDP・PROとの直接比較は保留。Mac版の `(new)` は既存のSignpostsフォームを開く。空のグラフからの直接作成は保留。最大化やメニュー操作でTreeからフォーカスが外れると、子の選択色は灰色に変わる。[空グラフのSignpostsフォーム](../../local/evidence/ui-fidelity/UIF-06-82/wide-new-signpost-entry.txt) · [資料台帳](../plans/macos-original-gui-source-register.md)
