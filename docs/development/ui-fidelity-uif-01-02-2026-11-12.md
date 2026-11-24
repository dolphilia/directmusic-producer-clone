# UIF-01-02 Windowメニューでの2文書切替

2026-11-12（日本時間）。アプリ内の `Window` に開いている子窓を番号付きで並べ、アクティブな窓をチェック付きで先頭に表示する。項目を選ぶと、その子窓にキー入力が戻る。1280 ptのReleaseで切替と入力を受け入れ、900 ptでも2文書の一覧を確認した。

## 原版と変更前

SEG-02・03本文と掲載8枚を順に確認した。1〜6枚はSequenceを展開した直後、最大化、ズームイン、途中への横送り、右端、右端でのズームアウト。7・8枚ではSegment2が先頭でチェック付き、その下にSegment1が並ぶ。Segment1を選ぶと親タイトルとTransportがSegment1に戻り、展開と右端側の11〜20小節表示を保持した。原版のUIAは切替直後にSegment2を報告しており、キー入力まで届いたかは資料から判定できない。別ケースのSEG-02のメニュー画像ではSegment1がチェック付きで先頭にある。以上は原版の観測（O）。3文書以上の並びは今回の原版資料では確認していない。[SEG-02・03](../../legacy/windows/docs/analysis/original-gui/seg-02-03-viewport.md) · [Segment2が先頭](../../legacy/windows/docs/analysis/original-gui/figures/seg-01-40-window-menu-two-segments.jpg) · [Segment1へ切替後](../../legacy/windows/docs/analysis/original-gui/figures/seg-01-41-window-back-to-segment1.jpg) · [Segment1が先頭](../../legacy/windows/docs/analysis/original-gui/figures/mdi-02-window-menu.jpg)

UIF-01-01のReleaseでは、プロジェクトに属するSegment1・Segment2をプロジェクト順で表示し、Segment2の子窓を開く前から両方が載った。アプリ内のWindowで矢印とEnterを使ってSegment2からSegment1に戻すと、親タイトル・Transport・横位置は復元された。続けてTimeline用のCtrl+Eを押してもSnapはGridのままで、切替直後にキー入力が届かなかった。変更前の項目名と順序は、アプリ内と同じ項目モデルを使うmacOSメニューのアクセシビリティで取得した。[変更前後の画面状態](../../local/evidence/ui-fidelity/UIF-01-02/accessibility.json) · [変更前のReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-01-02/before-release.sha256)

## 変更と受入

既存の `View` の描画を共用し、`Window` の最小幅を原版画像の211に合わせた。Macの表示幅も両画面で211 pt。子窓の一覧は作業領域から得て、現在の子窓を先頭に置き、残りは重なり順（I）で列挙する。子窓が最小化されている場合も対象に含める。項目は表示時点の子窓を指し、選択時にその窓を前面にしてエディターにフォーカスを戻す。MacのMinimise ChildとRestore／Maximise Childは一覧の下に置いた。原版にあるArrange Iconsは今回の照合範囲外。[一覧の生成と選択](../../apps/desktop/src/Main.cpp#L729) · [子窓の順序](../../apps/desktop/src/appearance/Workspace.cpp#L94) · [Segment2のチェック](../../local/evidence/ui-fidelity/UIF-01-02/segment2-first.jpg) · [900 ptの一覧](../../local/evidence/ui-fidelity/UIF-01-02/900-window.jpg)

macOS 15.6.1、Apple Silicon、Retina 2×。UIF-00-01で使った合成Projectの作業コピーを使用した。両Segmentは4/4の20小節で、96 pt／小節。Segment1の子窓を最大化して右端に置き、Segment2は先頭に置いた。次をReleaseで確認した。[初期設定](../../local/evidence/ui-fidelity/UIF-01-02/initial.settings) · [変更後のReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-01-02/after-release.sha256) · [変更したソースのSHA-256](../../local/evidence/ui-fidelity/UIF-01-02/after-sources.sha256)

| 操作 | 画面と結果 |
| --- | --- |
| Segment1だけを開く | 一覧は `1 Segment: Segment1` の1件でチェック付き。Treeには閉じたSegment2も残る。 |
| Segment2を開く → WindowでSegment1をクリック | 一覧の先頭はチェック付きのSegment2。クリック後はタイトルとTransportがSegment1になり、横位置29,632 ticks、11小節目のカーソル、PChannel 10の展開を保持した。次に開くとSegment1がチェック付きで先頭。[戻った画面](../../local/evidence/ui-fidelity/UIF-01-02/segment1-returned.jpg) · [切替後の一覧](../../local/evidence/ui-fidelity/UIF-01-02/segment1-first.jpg) |
| WindowでSegment2に矢印で移動 → Esc／Enter | EscではSegment1に留まる。再度選んでEnterを押すと、Segment2の横位置0と先頭カーソルに戻る。両方向の切替直後に子窓へマウスを動かさず、Ctrl+EでSnapがGridからNoneになり、Ctrl+GでGridに戻った。 |
| Segment2を最小化 → Windowから復元 → 閉じる | 最小化したSegment2を一覧から復元でき、直後のCtrl+Eが届いた。閉じると一覧はSegment1だけになる。[最小化した文書](../../local/evidence/ui-fidelity/UIF-01-02/minimised-menu.jpg) · [閉じた後](../../local/evidence/ui-fidelity/UIF-01-02/after-close.jpg) |

共有描画を使う `View` でも通常表示のチェックと項目を確認した。通常終了後、Projectと2本のSegmentは採取前と同じSHA-256だった。ReleaseのCTestは144件成功。比較対象は同一プロセスでの切替と画面状態で、演奏と別起動での窓復元はこのケースでは測定していない。[Viewの回帰](../../local/evidence/ui-fidelity/UIF-01-02/view-regression.jpg) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-01-02/input.sha256) · [CTest](../../local/evidence/ui-fidelity/UIF-01-02/ctest-release.log)

次は **UIF-02-01**。Treeで同じSegmentのファイル行と内側の文書行を開き、展開記号・アイコン・分岐線・行の選択範囲を比べる。ファイル行と文書行を1つずつ選び、編集窓・Properties・Transportの対象を記録する。[原版のTreeと再生対象](../../legacy/windows/docs/analysis/original-gui/seg-15-multiple-documents.md#project-tree-と-transport-の再生対象)
