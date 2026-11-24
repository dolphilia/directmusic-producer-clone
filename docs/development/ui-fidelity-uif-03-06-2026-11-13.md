# UIF-03-06 SequenceのMerge貼り付け

## 原版の根拠と受入条件

- O。4/4、約96 px／小節のSequenceで短いC5と長いD5を全選択してコピーし、4小節目先頭付近の空セルからPaste → Mergeを選ぶ。元の2音は青、追加の2音は赤。保存値ではC5が開始192・長さ191、D5が開始3648・長さ959のまま残り、開始9216と12672に同じ音を追加する。すべてVelocity 100、PChannelフィールド0。[原版の手順と保存値](../../legacy/windows/docs/analysis/original-gui/seg-05-clipboard-history.md) · [Pasteの子メニュー](../../legacy/windows/docs/analysis/original-gui/figures/sel-39-paste-modes.jpg) · [Merge直後](../../legacy/windows/docs/analysis/original-gui/figures/sel-40-paste-merge.jpg)
- O。図39と図40のOffset欄は00:00:06.020、図40のNote欄は00:06.000。保存値の開始9216は120 BPMで6秒に相当する。掲載資料は全16点を目視し、履歴・文書切替・Overwriteの観測も確認した。[図版と文書のSHA-256](../../local/evidence/ui-fidelity/UIF-03-06/original.sha256)
- L。UIF-03-05のReleaseでコピー後にPasteの2項目が開くことを確認済み。既存実装では個別選択の最初の物理時刻を基準に貼り付け、追加イベントのインデックスを選択に使う。[前回の照合](ui-fidelity-uif-03-05-2026-11-13.md) · [貼り付け処理](../../modules/formats/src/segment_edit.cpp)

1. 1280 ptと900 ptで、貼り付け先としてC5・D5以外の空セルを選ぶ。Paste → Mergeの直前、Escで閉じた直後、Merge確定直後を採取する。
2. 元の2音が青、追加の2音が赤になり、編集カーソルを保つことを確認する。保存した4音の物理時刻、音高、長さ、Velocity、PChannelと、ほかの文書を照合する。
3. 保存後に別プロセスで開き、4音が表示されて再演奏できることを確認する。同じ文書から書き出したSMFでNote On／Offの時刻を照合する。

## Releaseでの照合

UIF-03-05と同じReleaseを使った。macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化。原版の図39・40は1280×752 px。空のクリップボードから始められるよう、UIF-03-05の2音入りProjectを幅ごとに複製して別プロセスで開いた。4/4、4グリッド、Snap Grid、96 pt／小節、120 BPM、PChannel 1、停止中。最初の操作でクリックが連続して検証用ノートを挿入したため、その試行は保存せず閉じた。6ファイルのSHA-256一致を確認し、新しいプロセスで採取し直した。[初期素材のSHA-256](../../local/evidence/ui-fidelity/UIF-03-06/input.sha256) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-03-05/release-archive.sha256)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| 貼り付け位置を指定 | 1280 ptではCtrl+A／Ctrl+Cでコピーし、4小節目先頭のB4をクリック。900 ptではCommand+A／Command+Cでコピーし、同じ時刻のA4をクリックした。元の2音は青になり、編集カーソルは9216 ticks、Offset 00:00:06.000になった。[貼り付け先](../../local/evidence/ui-fidelity/UIF-03-06/main-position.jpg) |
| Paste → Esc | 両幅でMergeとOverwriteを表示した。Escで閉じると2音の青表示と9216 ticksを保持した。1280 ptではこの時点のファイルも入力と全バイト一致した。[1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-03-06/main-modes.jpg) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-03-06/narrow-modes.jpg) · [Esc後](../../local/evidence/ui-fidelity/UIF-03-06/main-cancelled.jpg) |
| Merge確定 | 1280 ptはクリック、900 ptはReturnで確定。元のC5・D5は青で残り、新しいC5・D5だけが赤になった。両幅でカーソルの縦線は4小節目先頭に留まった。[1280 pt](../../local/evidence/ui-fidelity/UIF-03-06/main-merged.jpg) · [900 pt](../../local/evidence/ui-fidelity/UIF-03-06/narrow-merged.jpg) · [原版とのピアノロール比較](../../local/evidence/ui-fidelity/UIF-03-06/merge-comparison.png) |
| 保存と別起動 | 両幅のSegment1.sgpは414 bytesで全バイト一致。入力から増えたのは`evtl`の2レコード、計40 bytes。既存の2レコードと他のRIFFリーフ、両コピーのProjectとSegment2は入力に一致した。別プロセスで開くと4音とも青で表示された。[別起動](../../local/evidence/ui-fidelity/UIF-03-06/reopened.jpg) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-03-06/output.sha256) |

| ノート | 元の開始 → 終了 | Mergeで加わった開始 → 終了 | 長さ |
| --- | ---: | ---: | ---: |
| C5（MIDI 60） | 192 → 383 | 9216 → 9407 | 191 |
| D5（MIDI 62） | 3648 → 4607 | 12672 → 13631 | 959 |

開始と終了は物理時刻（ticks）。音の間隔は3456 ticks、Velocityはすべて100、PChannelフィールドは0。別起動した文書から書き出したSMFを独立に読み、768 PPQ、4/4、120 BPMと4音のNote On／Offを照合した。先頭からの再演奏では48 kHzのCore Audio callbackで4音それぞれの発音区間に非ゼロの振幅を確認し、停止後は0 voices。ReleaseビルドとCTest 144件が成功した。[独立検査の結果](../../local/evidence/ui-fidelity/UIF-03-06/verification.json) · [SMF](../../local/evidence/ui-fidelity/UIF-03-06/main/Segment1.mid) · [callbackの採取ログ](../../local/evidence/ui-fidelity/UIF-03-06/playback.jsonl) · [CTest](../../local/evidence/ui-fidelity/UIF-03-06/ctest-release.log)

### 受入と残差

Mergeの配置、選択色の切り替え、カーソル位置、保存と再演奏を既存実装で受入。原版のOffsetは00:00:06.020、Macではグリッド位置の00:00:06.000を表示する。原版のNote時刻欄、カーソル線の色、ピアノロール背景とノート枠の描画に差が残る。新たな原版実行と実音の録音・聴取は未実施。Merge後のUndo／RedoとフォーカスはUIF-03-07で照合する。[原版の時刻欄](../../local/evidence/ui-fidelity/UIF-03-06/original-offsets.png)
