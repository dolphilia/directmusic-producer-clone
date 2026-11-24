# UIF-03-01 Sequenceの開閉ボタン

## 原版の根拠と受入条件

- O。5.3.0.900、96 DPI、1280×752 pxの撮影。TimeSigの下のSequenceは、時間領域右端の小さなボタンで開閉する。折りたたみ時は四角枠、展開時は下寄りの短い横線。ボタンはおよそ17×16 pxで縦レールの左に隙間がある。折りたたむと1行になり、再展開で鍵盤・縦ズーム・ロール・No CC Tracksが戻る。第1小節の位置と第2小節付近の編集位置は維持された。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-04-track-headers.md#開閉)
- O。第1と第2 Partを開き、第1を閉じると第2は展開したまま上へ詰まる。畳んだ行にもノートが細線で残る。[原版の複数Part](../../legacy/windows/docs/analysis/original-gui/seg-06-sequence-parts.md#開閉試聴の表示入力先)
- L。変更前のMac版ではラベル欄の右に17×18 ptの＋／−がある。開閉後も第2小節のカーソルを保持した。[変更前の展開](../../local/evidence/ui-fidelity/UIF-03-01/before-max-open.jpg) · [変更前の折りたたみ](../../local/evidence/ui-fidelity/UIF-03-01/before-max-closed.jpg)

1. 時間領域の右端にボタンを置き、両状態の形、縦レールとの間隔、押せる範囲を照合する。通常子窓と最大化、1280 ptと900 ptで見つけられることを確認する。
2. 同じ場所で折りたたみと展開を行い、鍵盤・ロール・CC行の表示、横位置・編集カーソル・別Partの状態を確認する。キーとアクセシビリティでの開閉も確認する。
3. 表示状態を別プロセスで復元し、入力Projectと文書のSHA-256が操作前後で一致することを確認する。

## 実装とReleaseでの照合

Sequence Partごとのボタンを17×16 ptとし、時間領域の右端から5 pt内側に置いた。折りたたみ時に黒い四角、展開時に短い横線を描く。左のラベルは空いた幅も含めて従来のPart選択に使う。ボタンは横スクロール中も右端に固定し、開閉対象とPChannelをアクセシビリティに公開する。Tabで入った場合は操作後もボタンにフォーカスが残り、ポインターで操作した場合は従来どおり編集面に戻る。[実装](../../apps/desktop/src/editors/Timeline.cpp) · [原版・変更前・変更後の比較](../../local/evidence/ui-fidelity/UIF-03-01/sequence-button-comparison.png)

macOS 15.6.1、Retina 2倍。本体1280×828 ptと900×828 pt。4/4、20小節で、UIF-02-12のTimeSigと空のSequenceの文書を単一Part用に、UIF-02-03のPChannel 1／2／10を複数Part用に複製した。全9段のツールバーで、1小節を単一Partでは96 pt、複数Partでは150 ptとした。[入力生成](../../local/evidence/ui-fidelity/UIF-03-01/prepare.py) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-03-01/inputs.sha256)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| 通常子窓と最大化 | 通常子窓の右端を同じ位置で2回押し、1行への折りたたみと、鍵盤・ロール・No CC Tracksの再展開を確認。子窓を最大化するとボタンは新しい右端へ移り、そこで折りたためた。第1小節と編集カーソル3264 ticks（2:1:192）を保持した。[通常子窓](../../local/evidence/ui-fidelity/UIF-03-01/after-normal-pointer-open.jpg) · [最大化して展開](../../local/evidence/ui-fidelity/UIF-03-01/after-max-open.jpg) · [折りたたみ](../../local/evidence/ui-fidelity/UIF-03-01/after-max-closed.jpg) |
| キーとアクセシビリティ | Tabで右端ボタンへ移動し、Spaceで展開、Returnで折りたたんだ。フォーカスは同じボタンに残り、表示名がExpand／Collapseへ切り替わった。アクセシビリティのクリックでも開けた。[Space後](../../local/evidence/ui-fidelity/UIF-03-01/after-space-open.jpg) · [Return後](../../local/evidence/ui-fidelity/UIF-03-01/after-return-closed.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-01/accessibility.json) |
| 複数Partと横スクロール | 第1と第2 Partを開いた状態から第1だけを折りたたむと、第2 Partは展開したまま上へ詰まった。PChannel 10は折りたたまれたまま。開閉前後は横位置6144 ticks、カーソル11520 ticks（4:4:0）で一致し、1280 ptではルーラーの1400×24 Retina pxの比較も差0。900 ptで同じ開閉と、第2 Part単独の折りたたみ・再展開を確認した。[2 Partの展開](../../local/evidence/ui-fidelity/UIF-03-01/multi-open.jpg) · [第1 Partだけを折りたたむ](../../local/evidence/ui-fidelity/UIF-03-01/multi-first-closed.jpg) · [900 ptでの再展開](../../local/evidence/ui-fidelity/UIF-03-01/multi-900-reexpanded.jpg) |
| 別起動 | 単一Partは折りたたみとカーソルを復元し、再展開できた。複数PartはPChannel 1を閉じ、2を開き、10を閉じた状態と横位置・カーソルを復元した。[単一Part](../../local/evidence/ui-fidelity/UIF-03-01/one-reopen-closed.jpg) · [複数Part](../../local/evidence/ui-fidelity/UIF-03-01/multi-reopen-restored.jpg) |

2組のProjectと計4文書のSHA-256は操作前後で一致した。単一Partの試験でSegmentを上書き保存した際はProjectの再保存確認が出たため、検証用Projectの再保存を見送った。複数Partは表示設定を通常終了で書き出した。ReleaseビルドとCTest 144件が成功し、候補ZIP内の実行ファイルは検証候補と一致した。[状態とハッシュの検査](../../local/evidence/ui-fidelity/UIF-03-01/verification.json) · [検査コード](../../local/evidence/ui-fidelity/UIF-03-01/verify.py) · [CTest](../../local/evidence/ui-fidelity/UIF-03-01/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-01/release-archive.sha256)

### 受入と残差

時間領域右端のボタンの位置と2状態、開閉時の表示、横位置・編集カーソル・他Partの保持を受入。Space／Return、フォーカス枠と押下中の色はMac側で採用した。原版の押下途中とキーでの開閉は未観測。表示だけの変更として照合し、発音試験は未実施。ヘッダー幅と選択面は後続で照合する。

## SEG-04の図版確認（6/6）

[原版の本文](../../legacy/windows/docs/analysis/original-gui/seg-04-track-headers.md)を通読し、掲載画像6点を目視した。[一覧](../../local/evidence/ui-fidelity/UIF-03-01/original-contact.jpg) · [資料と画像のSHA-256](../../local/evidence/ui-fidelity/UIF-03-01/original.sha256)

| 図 | 目視した状態 |
| --- | --- |
| 07 | TimeSigのラベル選択後、時間領域に薄黄色の帯。 |
| 16 | 折りたたんだSequenceの1行と右端の四角。 |
| 18 | 再展開したSequenceの鍵盤・ピアノロール・CC行。 |
| 14 | ラベル右端のドラッグ後、TimeSigが選択され列幅は同じ。 |
| 15 | Sequence下端付近をドラッグ。薄黄色の選択が出て、CC行の位置は同じ。 |
| 17 | 畳んだラベルを上にドラッグ後もTimeSigが上、Sequenceが下。 |

SEG-06の28点は[先行ケース](ui-fidelity-uif-02-03-2026-11-13.md#seg-06の画像確認)で確認済み。今回は第2 Partを展開した図24と、第2 Partを畳んだ図35の右端も照合した。
