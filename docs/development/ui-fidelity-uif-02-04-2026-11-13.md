# UIF-02-04 Project Treeの右境界

## 原版の根拠と比較条件

- O。1280×752 px、標準とTransportの2段。BGDawnのSegmentエディターを開いた状態で、Treeの右境界を `(178,380) → (260,380)` にドラッグして広げ、左へ戻した。y=280で境界の明暗が強い縦線はx=176〜182から255〜261へ、エディターの黒い左枠はx=189から268へ移った。ポインターの移動量は82 px、画像上の境界の移動量は79 px。カーソルの別ハンドルは採取済みで形状は未特定。押下中と修飾キーの状態は未観測。[SEG-14本文](../../legacy/windows/docs/analysis/original-gui/seg-14-trigger-drag.md) · [初期画像](../../legacy/windows/docs/analysis/original-gui/figures/trigdrag-01-initial.jpg) · [右に移動した画像](../../legacy/windows/docs/analysis/original-gui/figures/trigdrag-08-tree-control.jpg)
- O。別セッションでもTreeを広げ、深い階層のScript Contentを展開した。境界の暗い縁はx=314〜315、次のエディター枠はx=321〜322。濃淡の並びとTree側の幅調整を確認した。[UI11冒頭](../../legacy/windows/docs/analysis/original-gui/ui-11-container-editing.md#farmmusic-の-script-content) · [拡張直後](../../legacy/windows/docs/analysis/original-gui/figures/con-04-tree-divider.jpg) · [参照一覧](../../legacy/windows/docs/analysis/original-gui/figures/con-06-script-reference-list.jpg)
- MacはmacOS 15.6.1（24G90）、Retina 2倍、1280×828 pt（画像2560×1656 px）。UIF-02-01の合成Projectを別フォルダーへ複製した。2段、停止中、Segment1を最大化し、4/4のTimeline横位置を6144 clocksに固定する。Segment Trigger素材とエディターの内容は異なる。境界から隣接エディターが動く量、横位置、選択対象を比べる。
- 修正前のUIF-02-03検証用ReleaseはTree右端の1本線がx=178 pt、作業領域の左端がx=184 pt。x=178から260 pt相当へのドラッグ後も両方が固定されていた。

## 受入条件

1. Tree右端の狭い帯に原版画像に沿った明暗の縁を描く。初期位置と表示中の高さを測る。Tree内の行とTimelineの操作領域を残す。
2. 1280 pt幅と900 pt幅で境界を右へ82 pt動かし、Treeの右端とTimelineの左端が同じ量だけ動く。左へ戻すと開始幅に戻る。途中の横位置、選択Part、表示中のSegment、Tree選択とTransport対象を保持する。
3. 矢印キーで幅を変えられ、Treeの非表示中は境界も消える。再表示と別起動で幅が戻る。狭い窓でもTimelineの操作領域を残す。変更前後のProjectとSegmentをハッシュで照合する。
4. I。横リサイズカーソル、幅の上下限、矢印キーの調整量、表示設定への保存はMac側で定める。原版のキー操作・最小幅・再起動時の復元は資料で未確認。

## 実装とReleaseでの結果

Treeと作業領域の間に8 ptの操作帯を置き、x=176 ptから明暗の縁を描いた。初期幅は184 pt。左右矢印は8 pt刻みで、幅をアクセシビリティから数値で指定できる。マウス押下でTreeやエディターからキーボードフォーカスを移さず、ドラッグ開始位置からの変位で幅を計算する。最小幅は120 ptで、作業領域用に480 ptを確保する。設定ファイルに希望幅を保存し、窓の縮小による一時的な制限の後も復元する。[境界の入力と描画](../../apps/desktop/src/Main.cpp#L64) · [幅と作業領域の配置](../../apps/desktop/src/Main.cpp#L1191)

| 操作 | Releaseの観測（L） |
| --- | --- |
| 1280×828 ptで右へ82 pt、左へ82 pt | Treeの内容右端は176→258→176 pt、Timeline左端は184→266→184 pt。濃い線は181→263→181 pt。操作帯の縦範囲は窓画像の上端から116〜798 pt。選択はSegment1、Part 1／PChannel 1と横位置6144 clocks（第3小節）を保持した。[前後比較](../../local/evidence/ui-fidelity/UIF-02-04/divider-comparison.png) · [右移動](../../local/evidence/ui-fidelity/UIF-02-04/after-right.jpg) |
| 900×828 ptで往復と上下限 | 同じ184→266→184 pt。帯の直前のTree内からドラッグしても幅184 ptを保持。限界まで動かすと120／420 ptとなり、最大幅でもTimelineに480 ptが残った。TreeでSegment1が選択されたままで、横位置とPartを保持した。[最小幅](../../local/evidence/ui-fidelity/UIF-02-04/after-900-min.jpg) · [最大幅](../../local/evidence/ui-fidelity/UIF-02-04/after-900-max.jpg) |
| キーとView | TreeからTabで境界へ移動し、右→左で184→192→184 pt。900 ptでProject Treeを隠すと境界も消え、再表示で266 ptに戻った。1280 ptで設定した550 ptは窓を900 ptに縮めると420 ptになり、1280 ptに戻すと550 ptへ復元した。[フォーカス](../../local/evidence/ui-fidelity/UIF-02-04/after-key-first.jpg) · [非表示](../../local/evidence/ui-fidelity/UIF-02-04/after-hidden.jpg) · [再表示](../../local/evidence/ui-fidelity/UIF-02-04/after-shown.jpg) |
| 2文書と通常終了 | Segment2に切り替えて266→184 ptと動かし、Segment2の横位置0とTransport対象を保持。幅266 ptに戻してWindowからSegment1を選ぶと横位置6144 clocksとTransportのSegment1が復元された。通常終了後に同じ設定で別プロセスを起動し、Tree幅266 ptを確認した。[第2文書](../../local/evidence/ui-fidelity/UIF-02-04/after-peer-left.jpg) · [第1文書に復帰](../../local/evidence/ui-fidelity/UIF-02-04/after-peer-return.jpg) · [別プロセス](../../local/evidence/ui-fidelity/UIF-02-04/after-reopen.jpg) |

製品のReleaseビルドで照合し、同じバイナリをZIPに保存した。ReleaseのビルドとCTest 144件が成功。Projectと2つのSegmentは前後でSHA-256が一致した。通常終了前の診断で編集カーソルは0 clocks、Transportは停止。画像の座標、幅、選択、設定を採取記録から再計算した。[ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-02-04/after-release.sha256) · [ソースのSHA-256](../../local/evidence/ui-fidelity/UIF-02-04/after-sources.sha256) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-02-04/accessibility.json) · [照合結果](../../local/evidence/ui-fidelity/UIF-02-04/verification.json) · [照合手順](../../local/evidence/ui-fidelity/UIF-02-04/verify.py) · [CTest](../../local/evidence/ui-fidelity/UIF-02-04/ctest-release.log)

境界を左右に動かすケースを受け入れた。原版の濃い線は初期x=181 pxでMacのx=181 ptと対応する。エディター左枠は原版x=189 pxに対してMacはx=184 ptで、既存の子窓配置に合わせた。右移動時の差は原版画像の79 pxとMacの82 pt。縁の色はJPEGの濃淡を参照した近似。原版のカーソル形状、ドラッグ途中の表示、修飾キーの差は未確定。次はUIF-02-05で浮動Segment Propertiesのタブ見出しを照合する。[次の原版観測](../../legacy/windows/docs/analysis/original-gui/seg-10-info-keyboard.md)

## SEG-14の画像確認

本文と27枚を掲載順に確認した。境界の2枚は個別に拡大し、ほかの画像は編集や貼り付けの前後が見える一覧で確認した。UI11は境界の2枚と関連本文を参照した。[一覧1](../../local/evidence/ui-fidelity/UIF-02-04/original-contact-1.jpg) · [一覧2](../../local/evidence/ui-fidelity/UIF-02-04/original-contact-10.jpg) · [一覧3](../../local/evidence/ui-fidelity/UIF-02-04/original-contact-19.jpg) · [原版資料と画像のSHA-256](../../local/evidence/ui-fidelity/UIF-02-04/original.sha256)

| 原版画像（O） | 画面の状態 | 照合先 |
| --- | --- | --- |
| `trigdrag-01-initial.jpg` | BGDawnを表示。Treeは初期幅で、2件のTriggerが別の拍にある | UIF-02-04、UIF-07 |
| `trigdrag-02-unselected-bird.jpg` | 未選択からドラッグしたSSBirdが元の拍で反転 | UIF-07 |
| `trigdrag-03-bird-properties.jpg` | F11でSSBirdの開始が2:2:300と表示 | UIF-07 |
| `trigdrag-04-selected-bird.jpg` | 再ドラッグ後、元の選択を保持し、位置線が左へ移動 | UIF-07 |
| `trigdrag-05-motif-stem.jpg` | 所属拍内からドラッグしたMotifの全ラベルが反転 | UIF-07 |
| `trigdrag-06-motif-tail.jpg` | はみ出した文字からのドラッグで隣の拍だけ反転。Propertiesは無効 | UIF-07 |
| `trigdrag-07-before-motif.jpg` | Motifの前の空セルが反転 | UIF-07 |
| `trigdrag-09-motif-on-occupied.jpg` | SSBirdへドラッグした後もMotifの選択が元の拍にある | UIF-07 |
| `trigdrag-10-motif-outside-track.jpg` | 下段Sequenceが淡い黄色。Sequence Propertiesへ切替 | UIF-07 |
| `trigdrag-08-tree-control.jpg` | Treeとエディターの境界が右へ移動 | UIF-02-04 |
| `trigdrag-11-copy-source.jpg` | コピー前のMotifを選択。開始は3:2:300 | UIF-07 |
| `trigdrag-12-copy-target.jpg` | 貼り付け先の空セルを反転表示 | UIF-07 |
| `trigdrag-13-copied-motif.jpg` | コピーされたMotifを4:3:300で選択 | UIF-07 |
| `trigdrag-14-cut-bird.jpg` | 切り取り後は2:2のSSBirdが消える | UIF-07 |
| `trigdrag-15-occupied-target.jpg` | 貼り付け前の3:2:300のMotifを選択 | UIF-07 |
| `trigdrag-16-default-paste.jpg` | Ctrl+V後の同一Tickに直立したSSBirdが1件 | UIF-07 |
| `trigdrag-17-cycle-disabled.jpg` | コンテキストメニューのCycle Itemsは無効 | UIF-07 |
| `trigdrag-18-paste-menu.jpg` | Paste配下にMergeとOverwrite | UIF-07 |
| `trigdrag-19-undo-paste.jpg` | Undo後にMotifが復帰。2:2は空 | UIF-07 |
| `trigdrag-20-same-tick-merge.jpg` | 同一Tickへ明示的にMergeするとSSBirdが1件 | UIF-07 |
| `trigdrag-21-motif-tick301.jpg` | MotifのStart Timeを3:2:301へ変更 | UIF-07 |
| `trigdrag-22-different-tick-merge.jpg` | Tickの異なるMergeでSSBirdが斜体 | UIF-07 |
| `trigdrag-23-cycle-enabled.jpg` | 同一拍のCycle Itemsが有効 | UIF-07 |
| `trigdrag-24-cycled-motif.jpg` | Cycle Itemsで斜体のMotifに切替 | UIF-07 |
| `trigdrag-25-different-tick-overwrite.jpg` | Overwrite後にSSBirdが直立。後の拍のMotifは残る | UIF-07 |
| `trigdrag-26-final-view.jpg` | 終了時のViewは標準4項目にチェック | UIF-01 |
| `trigdrag-27-final-workspace.jpg` | Projectを閉じた後のTreeと作業領域 | UIF-01 |
