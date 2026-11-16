# SEG-15 複数トラックの同時選択と貼り付け

DirectMusic Producer 5.3.0.900 の原版コピーで、同時に選んだトラックを別の Segment に貼り付けた。2本の Marker Track と、Marker・Sequence 各1本の組み合わせを比較した。本体は 946 × 352 px、倍率 x50%。座標は本体画像の左上を原点とする。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。黒い矢印と青い光は操作ツールによる表示。 [1本の Marker Track での範囲選択](seg-15-marker-range-paste.md)

## 入力と位置

各 Project の名前は **TrackPaste**。それぞれ Donor（`A-Source.sgp`）と Receiver（`B-Other.sgp`）があり、4/4、6小節、1 Grid は192クロック。TimeSig と Band0 は Group 1–2 に共通。コピー元の第2小節（3072〜6144）を使い、貼り付け先は第2小節第3拍（4608、Offset **00:00:03.000**）。通常時の Marker は上段が青、Enter Switch Point は下段が緑。Sequence のノートは青。 [固定入力とトラックの値](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/fixture.json)

| 試験 | 1本目 | 2本目 |
| --- | --- | --- |
| 2本の Marker Track | Group 1 Marker | Group 2 Marker |
| 混在 | Group 1 Marker | Group 2 Sequence（Keys）。PChannel は Donor が3、Receiver が5 |

## 1. トラック左端とルーラーの同時選択

1. Donor の **1: Marker** で、トラック名の左にある細い欄 `(187,198)` を左クリックする。ルーラーを `(370,137) → (467,137)` へドラッグすると、第2小節の濃色表示に加えて、Group 1 の左端が赤くなり、横方向の同じ区間が上下段とも暗くなる。区間内のイベントが赤くなる。
2. 続けて **2: Marker** の左端 `(187,220)` をクリックする。修飾キーなしのクリックで Group 2 が選択に加わり、Group 1 とルーラーの範囲は保持される。両トラックの外側のイベントは通常色。
3. 同じ左端を再度クリックすると Group 2 の赤い欄と暗い区間が消え、Group 1 の表示はそのまま。もう一度 Group 2 を選び、Ctrl+C。
4. 両方の左端をいったん解除し、Group 2 → Group 1 の順にクリックし直した回も、同じ2本・同じ1小節が選択された。その順序でコピーした内容は、後述の Overwrite で確認した。

![Donor の初期状態。Group 1 と Group 2 の2本に異なるイベントを配置](figures/seg-multi-track-01-dual-donor.jpg)

![Group 1 の左端を選び、第2小節のルーラー範囲を作成](figures/seg-multi-track-02-first-strip.jpg)

![Group 2 の左端をクリック。Group 1 と両トラックの範囲選択が共存](figures/seg-multi-track-03-two-strips.jpg)

![Group 2 の左端を再クリック。Group 1 の範囲は選択されたまま](figures/seg-multi-track-04-second-off.jpg)

## 2. 同種の2本をコピーした場合の貼り付け先

次の結果は、Receiver 側の選択を変えながら、同じ Clipboard の内容を **Edit → Paste → Merge** か Ctrl+V で貼り付け、.sgp を保存して比較したもの。位置はルーラーで `(419,137)` 付近をクリックし、Offset 3.000秒を確認した。左端をクリックした後も位置線は同じだった。

| Receiver の選択と入口 | Group 1 の結果 | Group 2 の結果 |
| --- | --- | --- |
| 左端が未選択、ルーラーをクリック → Edit の Merge | 変化なし | 変化なし |
| 両方の左端を選択 → Edit の Merge | Donor の先頭トラックを追加 | Donor の2本目を追加 |
| Group 1 の左端だけを選択 → Edit の Merge | Donor の先頭トラックを追加 | 変化なし |
| Group 2 の左端だけを選択 → Edit の Merge | 変化なし | Donor の先頭トラックを追加 |
| 左端が未選択、Group 2 の下段 `(420,229)` をクリック → Ctrl+V | 変化なし | Donor の先頭トラックを追加 |

左端を選ばずにルーラー上から実行した回は、Paste と Merge を選べた状態でもイベントの保存値が一致した。2本を選んだときの Merge では、既存の青い Marker と緑の Enter Switch Point が残り、追加したイベントは赤く表示された。両方の左端を選んで行った Merge を Ctrl+Z すると、既存データに戻り、左端の赤い選択表示も両方消えた。

| Donor のトラック | 4608を基準に貼り付いた Marker | 4608を基準に貼り付いた Enter Switch Point |
| --- | --- | --- |
| Group 1、上のトラック | 4800、5760 | 4992 |
| Group 2、下のトラック | 5184、6528 | 5376、6912 |

Receiver で Group 2 だけを指定した2条件では、上のトラックの3件が上下段を保持して Group 2 に入り、下のトラックの4件は追加されなかった。コピー元と貼り付け先の両方で2本を指定した場合は、上から順に対応した。 [左端を選ばない Merge](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/snapshots/Dual/ruler-merge/B-Other.sgp) · [Group 2 の左端を選んだ Merge](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/snapshots/Dual/second-only-merge/B-Other.sgp) · [Group 2 の下段からの Merge](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/snapshots/Dual/second-row-merge/B-Other.sgp)

![Receiver のルーラーだけに位置を指定して Merge。Marker と Enter Switch Point の表示は操作前と同じ](figures/seg-multi-track-05-ruler-without-strip.jpg)

![Receiver の Marker Track の左端を2つ選んだ状態](figures/seg-multi-track-06-receiver-selected.jpg)

![2本への Merge 直後。両トラックの上下段に赤い貼り付け項目](figures/seg-multi-track-07-two-strip-merge.jpg)

![2本への Merge の Undo 後。既存項目が戻り、左端の赤は消える](figures/seg-multi-track-08-undo-strips-cleared.jpg)

![Group 1 の左端だけを選択して実行した Merge](figures/seg-multi-track-09-first-only.jpg)

![Group 2 の左端だけを選択して実行した Merge。Group 2 にコピー元先頭の内容が入る](figures/seg-multi-track-10-second-only.jpg)

![左端を選ばず Group 2 の下段をフォーカスして Ctrl+V](figures/seg-multi-track-11-second-active.jpg)

### コピー元の選択順を逆にした Overwrite

Donor の左端を **Group 2 → Group 1** の順に選び直してコピーし、Receiver の左端は **Group 1 → Group 2** の順に選んだ。**Edit → Paste → Overwrite** の結果は、先頭同士および2本目同士に対応した。Receiver の両トラックで範囲内の既存イベントが消え、前後の比較用イベントは残った。貼り付け先の7680には上下段とも比較用イベントが残った。Overwrite した .sgp を別プロセスで開くと、両トラックの上下段は通常色で復元された。 [同種の2本の Overwrite](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/snapshots/Dual/overwrite/B-Other.sgp) · [再読込したファイル](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/snapshots/Dual/reopened/B-Other.sgp)

![Group 2 → Group 1 の順に選び直した Donor。第2小節の両トラックを選択](figures/seg-multi-track-12-reverse-selected.jpg)

![受け側は Group 1 → Group 2 の順に選び、Overwrite を確定](figures/seg-multi-track-13-dual-overwrite.jpg)

![Receiver を別起動で再読込。選択の赤がなく、上下段を通常色で表示](figures/seg-multi-track-14-dual-reopened.jpg)

## 3. Marker と Sequence を同時にコピー

Donor の **1: Marker** と **2: 3 (3): Keys** の左端をクリックし、同じルーラー範囲をドラッグした。Sequence の左端はピアノロールの高さ全体に赤くなり、Marker と同じ小節のグリッドが暗くなる。この状態で Ctrl+C。

| Receiver の選択 | Group 1 Marker | Group 2 Sequence |
| --- | --- | --- |
| Sequence の左端のみ → Merge | 既存値を保持 | コピー元 Sequence の2音を追加 |
| Sequence → Marker の順に左端を選択 → Merge | Marker 2件と Enter Switch Point 1件を追加 | 同じ2音を追加 |
| Marker → Sequence の順に左端を選択 → Overwrite | 既存イベントを範囲内で置換 | 既存ノートを範囲内で置換 |

各回の間に Merge を Ctrl+Z すると、Marker・Sequence ともに基準値へ戻った。貼り付け先を Sequence だけにした回でも、上に並んでいた Marker の内容は混入せず、コピーした Sequence が貼り付いた。

Sequence の追加音は、クロック **4992** の **A5（MIDI 69）** と **6528** の **B5（MIDI 71）**。範囲先頭からの384・1920クロックの差、長さ144、Velocity 100、オフセット0を保持した。PChannel は両音とも貼り付け先の5。Marker の貼り付けは両方を選択した回で 4800、5760、Enter Switch Point は4992。

同時 Overwrite では、Sequence の既存ノートのうち 4608、5184、5952、6720 が消え、手前の4416と範囲末尾の7680は残った。Marker でも両端の外側に置いた比較用イベントが残った。TimeSig と Band0 のトラックデータは、保存後も入力とバイト単位で一致した。 [Sequence だけを選んだ Merge](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/snapshots/Mixed/sequence-only-merge/B-Other.sgp) · [両方への Merge](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/snapshots/Mixed/both-merge/B-Other.sgp) · [両方への Overwrite](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/snapshots/Mixed/overwrite/B-Other.sgp)

![Marker と Sequence を含む Donor の初期画面](figures/seg-multi-track-15-mixed-donor.jpg)

![Marker と Sequence の左端と第2小節を選択。ピアノロールの区間も濃色](figures/seg-multi-track-16-mixed-range.jpg)

![Sequence だけを選んだ Merge。Marker Track は操作前と同じ](figures/seg-multi-track-17-sequence-only.jpg)

![2本への Merge。Marker の上下段とピアノロールが同時に更新される](figures/seg-multi-track-18-mixed-merge.jpg)

![2本への Merge を Undo。既存の Marker とノートが復元](figures/seg-multi-track-19-mixed-undo.jpg)

![複数のトラックを選んでも Paste の Merge と Overwrite を選択できる](figures/seg-multi-track-20-paste-menu.jpg)

![Marker と Sequence への Overwrite 直後。区間外の既存イベントが残る](figures/seg-multi-track-21-mixed-overwrite.jpg)

## 4. 再読込と終了状態

それぞれ Project を閉じて Producer を通常終了し、別起動。Overwrite の保存結果が両方の Project で復元され、再読込前後の .sgp の SHA-256 が一致。混在入力で A5 を選び F11 を開くと、**Start Time 2 / 3 / 3 / 0**、**Duration 0 / 0 / 1 / −48**、Velocity 100。Grid の192と表示上の −48 から、保存した長さ144を確認した。

同種試験の Group 2 の下段からの貼り付けでは、Donor へ戻ってコピーし直し、Receiver に戻った直後の Ctrl+Z で基準値への復元を確認できなかった。そこで採取した .sgp は下段からの Merge とバイト単位で一致した。他の Merge の直後に実行した Undo の結果は基準値を復元したことを確認済み。切り替え後に Undo が届く条件は追試に残る。 [文書を切り替えた後の操作](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/captures/27-dual-row-undo-a11y.json) · [ステージ別の保存値](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/audit.json)

2ケース、21時点、63ファイルを照合した。Donor は全時点で凍結入力と一致。最後は元の原版コピー1件のみ、Project を閉じ、最大化、x50%、View は冒頭の4項目。 [試験入力の作成コード](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/prepare_track_paste.py) · [照合コード](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/audit_track_paste.py) · [24枚の出典と寸法](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/published-figures.json) · [終了時のプロセス](../../../work/original-gui/SEG-15-multi-track-paste/20261116T032753806Z/captures/99-original-processes.json)

![別起動で混在入力の Overwrite の結果を復元](figures/seg-multi-track-22-mixed-reopened.jpg)

![再読込後に選んだ A5 の Start Time、Duration、Velocity](figures/seg-multi-track-23-note-properties.jpg)

![終了時の View。Project Tree、Standard Toolbar、Status Bar、Transport Controls のみオン](figures/seg-multi-track-24-view.jpg)
