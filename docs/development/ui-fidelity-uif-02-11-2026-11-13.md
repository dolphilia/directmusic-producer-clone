# UIF-02-11 Performance Boundaryコンボ

## 原版の根拠と受入条件

- O。391×200 pxのBoundaryでは、左のPerformance Boundary内のx25、y146付近に幅166 pxのコンボがある。白い一覧に9項目が並び、選択行は青。末尾2項目はEnd of SegmentとEnd of Segment Queue。初期Immediateではマーカー欄が有効、Align Optionsは無効。[初期画面](../../legacy/windows/docs/analysis/original-gui/figures/props-18-boundary.jpg) · [一覧](../../legacy/windows/docs/analysis/original-gui/figures/props-19-boundary-options.jpg)
- O。Align to Beatにするとマーカー欄が無効、右の4択が有効でat any Timeが選ばれた。別のSegment Trigger試験でat any Timeは`0x00080000`を含む。ImmediateのTabはStart at next marker、コンボ、Cut Off、Timing、見出しへ進む。[切替後](../../legacy/windows/docs/analysis/original-gui/figures/props-20-boundary-align.jpg) · [原版のTab順](../../legacy/windows/docs/analysis/original-gui/seg-10-info-keyboard.md) · [Alignの保存フラグ](../../legacy/windows/docs/analysis/original-gui/seg-14-trigger-alignment.md)
- L。変更前のReleaseでは全幅のコンボ、別行にマーカー用コンボ。Align to Beatを確定すると旧Mac版のBy Boundaryが現れた。[変更前](../../local/evidence/ui-fidelity/UIF-02-11/before-closed.jpg) · [旧Align](../../local/evidence/ui-fidelity/UIF-02-11/before-aligned.jpg)

1. 閉じた欄の寸法、単一の下矢印、9項目の順序と選択色を比べる。クリックとキーで展開、選択、確定し、Escで候補を取り消す。391×200 ptでも下端の項目へ到達する。
2. Immediateでマーカー欄とコンボを通るTabを確認する。Align to Beatへの切替でマーカー欄が無効、at any Timeが選択され、Undoで前の状態に戻ることを確認する。
3. 変更したフラグ、別文書の保持と別起動を照合する。旧MacのBy Boundaryと既存の未知フラグを無変更で保持する。保存したAlignをDefaultで使う演奏経路をReleaseで確認する。

## 実装とReleaseでの結果

macOS 15.6.1、Retina 2倍。20小節の合成Segment1と確認用のSegment2を持つProjectで、Treeの論理行からBoundaryを開いた。閉じた欄はx25、y146 pt、166×16 pt。単一の下矢印、閉じた欄の青と点線のフォーカス、白地と青選択の一覧を実装した。410×410 ptの浮動窓で一覧は166×101 pt、各行11 pt。391×200 ptでは下に続く一覧を別のポップアップとして表示する。[閉じた欄の比較](../../local/evidence/ui-fidelity/UIF-02-11/boundary-comparison.png) · [一覧の比較](../../local/evidence/ui-fidelity/UIF-02-11/dropdown-comparison.png) · [実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| 初期とTab | ImmediateでStart at next markerが有効、Align Optionsの4択とUse Segment's Defaultが無効。Tabはマーカー、コンボ、Cut Off、Timing、Boundary見出しの順。[初期画面](../../local/evidence/ui-fidelity/UIF-02-11/closed-immediate.jpg) · [コンボのフォーカス](../../local/evidence/ui-fidelity/UIF-02-11/tab-combo.jpg) |
| 展開と取消し | クリック、Space、Returnで一覧を開いた。Immediate、Grid、Beat、Barline、Align to Beat、Align to Barline、Align to Segment、End of Segment、End of Segment Queueの順。下矢印4回でAlign to Beatを強調し、Escで閉じるとImmediateとコンボのフォーカスが残った。保存は初期と全バイト一致した。[全9項目](../../local/evidence/ui-fidelity/UIF-02-11/replay-popup.jpg) · [確定前の候補](../../local/evidence/ui-fidelity/UIF-02-11/popup-align-preview.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-02-11/accessibility.json) |
| クリックとキーで確定 | マーカーをオンにして保存し、Align to Beatをクリックで確定。マーカーがオフになって無効、Align Optionsのat any Timeが選択された。UndoでImmediateとマーカーオン、RedoでAlign to Beatに戻った。別の演奏用文書ではキーだけで同じAlignを確定した。[切替](../../local/evidence/ui-fidelity/UIF-02-11/align-mouse.jpg) · [Undo](../../local/evidence/ui-fidelity/UIF-02-11/undo-marker.jpg) |
| 復元と小窓 | 別起動でAlign to Beatとat any Timeを復元し、コンボからTabで選択中のラジオへ到達した。アクセシビリティ操作でon any Barlineを選ぶと選択点が1つ移り保存された。391×200 ptではAlign to Beatから下矢印4回とReturnでEnd of Segment Queueを確定し、UndoでAlignに戻った。[別起動](../../local/evidence/ui-fidelity/UIF-02-11/reopened-aligned.jpg) · [Align Options](../../local/evidence/ui-fidelity/UIF-02-11/align-barline.jpg) · [小窓の末尾項目](../../local/evidence/ui-fidelity/UIF-02-11/narrow-queue.jpg) |
| 既存の境界値 | 旧MacのBy Boundaryは右の説明欄に保存状態を表示する。未知ビットを含むBy Boundaryの文書と、既定境界ビットを持ちコンボが無効になる文書を用意し、無変更保存後も両方が全バイト一致した。[By Boundary](../../local/evidence/ui-fidelity/UIF-02-11/legacy-by-boundary.jpg) · [無効表示](../../local/evidence/ui-fidelity/UIF-02-11/legacy-unsupported.jpg) |

### 保存値と再演奏

`segh.dwResolution`はImmediate・マーカーオンが`0x01000020`、Align to Beat・at any Timeが`0x00091020`、Align to Beat・on any Barlineが`0x08011020`、End of Segment Queueが`0x00000120`。Segment1のほかのバイトとProject・Segment2は一致した。[保存値の独立検査](../../local/evidence/ui-fidelity/UIF-02-11/verification.json)

別の合成Projectで子のAligned PhraseにAlign to Beat・at any Timeを設定して保存。別プロセスで親のAlignment Scoreを再生し、Segment TriggerのDefaultから子を起動した。親の要求5000 ticksから子の進入位置584 ticksを計算し、48 kHzのCore Audio callbackで親の156,250フレーム目から125,750 Waveフレームを照合した。親は8.000秒で自然終了した。素材は既存のAlign検証から複製し、初期の子の境界をImmediateに設定した。[素材の来歴](reconstruction-segment-align-2026-11-11.md) · [再演奏ログ](../../local/evidence/ui-fidelity/UIF-02-11/replay-reopen-replay.jsonl) · [計算と検査](../../local/evidence/ui-fidelity/UIF-02-11/verify.py)

### 受入と残差

Performance Boundaryの閉じた欄と9項目、確定と取消し、Align Optionsの切替、保存・復元を受入。ReleaseビルドとCTest 144件が成功し、ZIP内の実行ファイルは検証候補と一致した。Escや展開キーは原版での直接観測がなく、Mac側で検証した。391×200 ptのポップアップはキーで末尾まで確認し、一覧の撮影は410×410 ptで行った。音響録音・聴取は未実施。[CTest](../../local/evidence/ui-fidelity/UIF-02-11/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-02-11/release-archive.sha256)
