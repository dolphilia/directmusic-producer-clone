# UIF-03-02 TimeSigヘッダーの選択表示

## 原版の根拠と受入条件

- O。5.3.0.900、96 DPI、4/4、約96 px／小節。TimeSigのラベルを押すと右側の時間領域が薄黄色になる。図07のカーソル強調を避けて採色すると上部はおよそRGB 255・255・200、下端は白に近い。F11でTimeSig Track Propertiesが開く観測がある。[ヘッダー](../../legacy/windows/docs/analysis/original-gui/figures/sel-07-timesig-header.jpg) · [Properties](../../legacy/windows/docs/analysis/original-gui/figures/props-26-f11-show.jpg)
- O。ルーラー単独クリックでルーラーが薄黄色になり、Offsetは5秒。2〜4小節目の境界間をドラッグした黒い範囲はルーラー内に収まる。Sequenceの空セルではピアノロールが薄黄色になり、ノートのPropertiesはダッシュ表示・入力不可。TimeSig自身の空セルには1小節分の黒い選択が出る。[選択操作](../../legacy/windows/docs/analysis/original-gui/seg-05-selection.md) · [TimeSigの空セル](../../legacy/windows/docs/analysis/original-gui/figures/timed-34-timesig-empty-bar.jpg)
- L。変更前はTimeSig全体を橙色寄りのグラデーションで描き、ラベルからF11でTimeSig Track Propertiesが開いた。Sequenceの空セルからF11を押すとSegment Propertiesが開いた。[旧版のヘッダー選択](../../local/evidence/ui-fidelity/UIF-03-02/before-header.jpg) · [旧版の空セルのProperties](../../local/evidence/ui-fidelity/UIF-03-02/before-empty-properties.jpg)

1. 1280 ptと900 ptでTimeSigラベルの選択帯を比べ、TimeSig Track Propertiesとクリック前のカーソルを確認する。
2. TimeSigの空小節、ルーラーのクリック・範囲、Sequenceの空セル・ノート間で選択面とPropertiesが移ることを確認する。空セルは編集不可のSequence値を表示し、既存のダブルクリックによる挿入も確認する。
3. 選択だけの操作の前後でProjectとSegmentのSHA-256を照合する。ノート挿入の確認には別の作業コピーを使う。

## 実装とReleaseでの照合

TimeSigの時間領域を、選択時は薄黄色から白、通常時は灰色から白のグラデーションにした。図07の選択帯上部の中央値はRGB 255・255・200。Macの対応位置は変更前255・235・175、変更後255・254・201。Sequenceの空セルではSequenceの編集コンテキストに入り、未選択のノート欄をダッシュで無効表示する。選択中のノート欄と、空セルのダブルクリック挿入は従来の操作を使う。[原版・変更前・変更後の比較](../../local/evidence/ui-fidelity/UIF-03-02/timesig-comparison.png) · [Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [Properties](../../apps/desktop/src/editors/ProducerProperties.cpp)

macOS 15.6.1、Retina 2倍。本体1280×828 ptと900×828 pt。UIF-03-01の単一Part用Projectを複製し、4/4、20小節、96 pt／小節、全9段、子窓最大化とした。位置の比較にはSnap None、挿入用の別コピーにはSnap Gridを使用した。[初期表示設定](../../local/evidence/ui-fidelity/UIF-03-02/initial.settings) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-03-02/input.sha256)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| TimeSigラベル | ラベルを押すと時間領域だけに薄黄色の帯が出る。カーソルは3264 ticks（2:1:192）のまま。F11でTimeSig Track Propertiesが開き、Track Groupsは1だった。900 ptで横に512 ticks移動した状態でも、ラベルを押した前後で横位置とカーソル9472 ticksを保った。[通常幅](../../local/evidence/ui-fidelity/UIF-03-02/after-header.jpg) · [900 pt](../../local/evidence/ui-fidelity/UIF-03-02/narrow-header.jpg) · [Properties](../../local/evidence/ui-fidelity/UIF-03-02/after-header-properties.jpg) |
| TimeSigの空小節 | 第4小節の空セルを押すと、薄黄色の帯の中で第4小節だけが黒くなり、カーソルは小節先頭の9216 ticks。F11でTime Signature Propertiesが開き、未作成のためChange Time Signatureは無効だった。[選択](../../local/evidence/ui-fidelity/UIF-03-02/after-meter-cell.jpg) · [Properties](../../local/evidence/ui-fidelity/UIF-03-02/after-meter-properties.jpg) |
| ルーラー | 第3小節後半をクリックすると選択色がルーラーに移り、7680 ticks（5.000秒）になった。第2小節の先頭から第4小節の先頭へドラッグすると黒い範囲はルーラー内に収まった。TimeSigラベルに戻ると黒い範囲が消え、カーソルは3072 ticks（2.000秒）に残った。[クリック](../../local/evidence/ui-fidelity/UIF-03-02/after-ruler.jpg) · [範囲](../../local/evidence/ui-fidelity/UIF-03-02/after-ruler-range.jpg) · [TimeSigへ戻る](../../local/evidence/ui-fidelity/UIF-03-02/after-range-to-header.jpg) |
| Sequenceの空セル | 選択色がピアノロールへ移り、9472 ticks（4:1:256）になった。F11でSequence Propertiesが開き、Pitch、Velocity、時刻欄はダッシュで入力不可。ノートのない状態での選択と、挿入済みノートから空セルへ移った後の両方で確認した。[空セル](../../local/evidence/ui-fidelity/UIF-03-02/after-empty.jpg) · [無効欄](../../local/evidence/ui-fidelity/UIF-03-02/after-empty-detail.jpg) · [挿入後の選択解除](../../local/evidence/ui-fidelity/UIF-03-02/scratch-cleared-properties.jpg) |
| ノート挿入の回帰 | 別コピーで空セルをダブルクリックするとC5、Velocity 100、192 ticksから191 ticks長のノートが1件作成され、Propertiesに編集可能な値が出た。保存した`seqt/evtl`を独立に読み、Undoして上書き保存するとSegmentは初期と全バイト一致した。[ノートのProperties](../../local/evidence/ui-fidelity/UIF-03-02/scratch-note-properties.jpg) · [保存値の検査](../../local/evidence/ui-fidelity/UIF-03-02/verification.json) |

選択の照合に使ったProjectと2文書のSHA-256は終了後も一致した。ReleaseビルドとCTest 144件が成功し、候補ZIP内の実行ファイルは検証候補と一致した。[アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-02/accessibility.json) · [色・位置・バイト列の検査](../../local/evidence/ui-fidelity/UIF-03-02/verify.py) · [CTest](../../local/evidence/ui-fidelity/UIF-03-02/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-02/release-archive.sha256)

### 受入と残差

TimeSigの選択帯、ラベルからF11の対象、時間領域と他ストリップの選択切替、編集カーソルの保持を受入。MacのPropertiesは現行の縦並びで、選択変更のたびにF11で開き直して確認した。原版の浮動窓を開いたままの更新手順と各欄の配置は後続。空セルをクリックしたときのOffsetはMacで6.167秒（9472 ticks）、原版画像で6.166秒。原版のクリック位置のticks値は未採取。音声試験は未実施。

## SEG-05の図版確認（15/15）

[本文](../../legacy/windows/docs/analysis/original-gui/seg-05-selection.md)と掲載画像15点を確認した。SEG-04の図07・14、TimeSigの図34とPropertiesの図26も参照した。[図08〜10の一覧](../../local/evidence/ui-fidelity/UIF-03-02/original-contact-1.jpg) · [図21〜27の一覧](../../local/evidence/ui-fidelity/UIF-03-02/original-contact-6.jpg) · [図28〜35の一覧](../../local/evidence/ui-fidelity/UIF-03-02/original-contact-11.jpg) · [参照資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-02/original.sha256)

| 図 | 目視した状態 |
| --- | --- |
| 08 | ルーラーだけが薄黄色になり、Offsetは5秒。 |
| 09 | Sequenceのピアノロールが薄黄色になり、4小節目付近に位置線。 |
| 12 | ルーラーの2〜3小節に黒い範囲。 |
| 13 | 黒い範囲は同じ位置で、縦線とOffsetが右へ移動。 |
| 10 | 空セルのメニューでInsert Noteが有効、Cut・Copy・Deleteが無効。 |
| 21 | C5のProperties。Velocity 100、Start 1:1:2:0。 |
| 22 | ノート未選択の各欄にダッシュ。 |
| 24 | D5のDurationのBeatが1、Endは2:3:1:-1。 |
| 25 | 短いC5が青、長いD5が赤。 |
| 27 | 矩形選択後に2音とも赤。 |
| 28 | 共通のVelocityと一部の時刻を表示し、異なる値はダッシュ。 |
| 29 | 選択済み短音のクリック後も混在表示を維持。 |
| 31 | 長音だけ赤くなり、PropertiesにD5の値。 |
| 33 | ノート選択後のメニューでCut・Copy・Deleteが有効。 |
| 35 | Ctrl+Aで2音とも赤。位置線はそのまま。 |
