# 横・縦Timelineのクラシックスクロールバー

2026-11-30。横Timelineの時刻、文書の縦移動、Sequenceの鍵盤脇と、縦Timelineの列・時刻のスクロールバーを共用Reskiaビューへ接続した。矢印、レール、つまみ、フォーカスを専用NSViewで提示する。ドラッグ、矢印の押下とリピート、横の4分の3ページ送り、キー操作、AX値は既存の入力ホストを使う。ズームなど通知を省略する範囲変更も表示へ反映する。縦Timelineを表示するときは、背後の横Timelineのバーに対応するNSViewを隠す。全窓PNGでは文書内の可視バーもAppKit経路へ含める。接続したバーでは `ProducerLook` のつまみと矢印の旧描画を早期終了する。[入力と範囲の接続](../../apps/desktop/src/appearance/ProducerLook.cpp) · [Reskia面](../../apps/desktop/src/appearance/NativeScrollbar.cpp) · [縦Timelineの接続](../../apps/desktop/src/editors/VerticalSegment.inc)

## 候補と素材

比較基準は展開arm64 `ab8747ef2cfacd1a6f750d6ef13cf78de8027f8181de96d0d98cfe91aa90466c`。今回の展開arm64は `880484d328354a342d461bd9826f45ae0648b76dfd51de3a721bdd74f7f05cef`、アドホック署名ZIPは `13b4aeadcfcbd04297ec9b7604d83d691d0ab280ff13a147158d5c31148706de`。固定Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。標準Releaseの全160 CTest、従来構成の全159 CTest、空の場所へ展開した候補の `codesign --verify --deep --strict` とarm64を確認した。未stripの `ScrollbarPaint` オブジェクトとコンパイル依存にJUCE参照はなかった。

| 素材 | SHA-256 |
| --- | --- |
| `Windows Focus Baseline.pro` | `5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e` |
| `EditPosition.sgp` | `5e89930a86d29878499001fc5aa84841f235cd88464d9134824db26079d07495` |
| 横Timelineの設定原本 | `94c952310753667f596edc48d8afbfeee1b1c455a47379416088184c04351611` |
| `Vertical Integration.pro` | `44fbbd02c3e0c9da78a108816b5e84401a44c4c09a8278740fea28904383e07b` |
| `00 Integrated Segment.sgp` | `53026e01d96981ea223283761fb2f72033f8b8a7c2fe2b176eee131f768ec015` |
| 縦Timelineの設定原本 | `81e0b989f5d89242119ed6edd834add6d1c5179e2e20381b60d2f7cbdb010ebe` |

候補ごとに作業コピーを作成した。両候補で `PRODUCER_APPKIT_WINDOWS=1`、`PRODUCER_APPKIT_RESKIA_FRAME=1`、`PRODUCER_RESKIA_CONTROLS=1`、`PRODUCER_RESKIA_EDITORS=1`、`PRODUCER_RESKIA_TRACE=1`。機器列挙が応答しないため、作業コピーの起動だけに `external-audio-diagnostic/no-hardware.dylib` を適用した。音声コールバックと実機音は配布判定側の試験に残る。

## 通常操作と画素

- **英語1280 ptの横Timeline、2×。** Treeから `EditPosition.sgp` を開き、右ページ、左ページ、横つまみのドラッグ、鍵盤脇のつまみのドラッグ、Tabで時刻バーへ移動してRightを入力した。可視左端は両候補で `0 → 23784 → 0 → 2098 → 2098 → 2802` tick。編集位置は0を保った。つまみは横 `(513,742) → (548,742)`、鍵盤脇 `(304,306) → (304,327)`。横72,080画素、鍵盤脇10,560画素、ビューの縦38,624画素の比較域で初期・ページ送り・押下・ドラッグ後の画素が一致した。保存された表示左端2802 tick、ピッチ46、Project一式のハッシュも一致した。
- **横Timelineの日本語900 pt・1×と2×、英語1280 pt・1×。** 同じTree入口と別作業コピーでページ送り、横と鍵盤脇のつまみ、Tabを照合した。通常・ページ前後・つまみ押下と移動の共通比較域で画素が一致した。日本語ではページ送りで `0 → 14664 → 0` tick、横つまみで3332 tick、鍵盤脇の操作で3332 tickを維持した。左右の長押しはそれぞれの方向へ移動し、編集位置0を保った。押下中に撮影する試行ではリピートを継続した時間が異なり、長押し解除時の左端tickに差があった。同一の物理画面を比較試行の間に2×から1×へ切り替え、試行後は2×へ戻した。
- **英語1280 ptの縦Timeline、2×。** `00 Integrated Segment.sgp` のVerticalを押し、時刻の上下矢印、列の左右、列つまみのドラッグとTabを実行した。上矢印で可視下端が0から384 tickへ移り、下矢印で0へ戻った。Tabで `Vertical Segment time`、次に `Track columns` へ移り、UpとRightの反映を確認した。列85,748画素、時刻41,072画素の領域は、通常・矢印操作・つまみ押下と移動・フォーカス・キー反映の10状態で一致した。横／縦を切り替えて同じ文書へ戻り、両候補でUI設定の列位置13とProject一式のハッシュを照合した。

2×の最初の横試行ではイベントをまとめて注入したあと、鍵盤脇の保存ピッチと押下画像に差が出た。押下後の位置を採取し、ドラッグを同じ座標で3回に分け、解放後に1 pt動かす操作列で再試験した。撮影とキー操作の一覧は同じ手順の `*.ax.txt`、`*.json`、`*.png`、`{time,pitch}-gesture.txt` にある。

## 診断・強制失敗と復旧

英語1280 ptの `--snapshot` に記録された時刻・鍵盤脇・文書上下のバーは、通常試行の先行候補と各比較域で全画素一致した。先行候補が出力した `Scrollbar track` と `Scrollbar buttons` の旧経路ログは、同じ通常操作の新候補では出なかった。

`PRODUCER_SCROLLBAR_SURFACE_FAILURE=initial` で起動し、Treeから `EditPosition.sgp` を開いた。初回失敗のAppKit状態表示と再作成後のページ・つまみ操作を確認した。初回の画面採取は `c2878e5ffd1d4122f534c1dd4d116a44162f12b28a9c2c41626d94d3b6ecccd8`、再作成後に採取した全窓PNGは `129971d07cbe6847d16f9f2e98a73ebaecc804e0e13a93609cf3c58b9750806b`。`PRODUCER_SCROLLBAR_SURFACE_FAILURE=resize` では窓を900×623 ptから980×665 ptに変え、2面で直前のReskiaフレームを保持したログと復旧後の画面を採取した。右矢印で可視左端が11780から12484 tickへ移り、編集位置0とProjectの入力ハッシュを保った。[サーフェスの失敗時表示](../../apps/desktop/src/sequence/SequenceView_mac.mm)

証拠のルートは外部ディスクの `scratch/juce-retirement.ve8TlH/`。候補、ハッシュ、署名、コンパイル依存、シンボルとCTestは `timeline-scrollbars-presentation/`。通常操作は `sequence-scrollbar-control.zsh` と `vertical-scrollbar-accept.zsh`、計測は `compare-scrollbars.zsh`。英語の通常表示は `timeline-scrollbar-ref-en-control/`、`timeline-scrollbars-en-control/`、`vertical-scrollbar-ref-en-v3/`、`vertical-scrollbars-en/`。

失敗のログ・画像は `timeline-scrollbars-initial-control/` と `timeline-scrollbars-resize-control/` にある。リサイズは `scrollbar-resize.swift` のAX操作で行った。

別プロセスの `timeline-scrollbars-reopened-en/` では以前のUI設定を読み込み、Treeから同じ `EditPosition.sgp` を開いた。時刻バーのAX値と可視左端はいずれも2802 tick、ピッチバーのAX値は78、編集位置は0だった。別の作業コピーではリサイズ失敗後にノートを編集して保存し、Undoで入力と全バイト一致、Redoで保存したSGPを別プロセスで読み戻した。保存SGPは先行の編集結果と全バイト一致した `2f0937e9e4d6f6d4264bf36f45c96de3b845e35a0fe873d6973d91ac390a3351`。証拠は `timeline-scrollbars-resize-edit/` と `timeline-scrollbars-resize-reopen/`。

1×の再現は `scrollbar-matrix.py`、倍率は `timeline-scrollbars-presentation/display-1x.log`。日英の試行は `timeline-scrollbar-ref-{ja,en}-1x/` と `timeline-scrollbars-{ja,en}-1x/`。同じ窓を開いたままの倍率往復と異なる物理ディスプレイ間の移動、音声を同時に流した性能の再比較は引き継ぐ。

## 専用Timeline面の描画ログ

英語2×の通常操作では `PRODUCER_NATIVE_SEQUENCE_PROFILE=1` で専用Timeline面の更新範囲と処理時間も採取した。起動・スクロール・切替を含むログの集計で、バーの描画時間と入力から可視更新までの時間は別途採取する。

| 面と候補 | 更新が記録された回数 | 描画p95 | 提示p95 | 最大の更新矩形面積 |
| --- | ---: | ---: | ---: | ---: |
| 横、先行 | 23 | 1.655 ms | 1.172 ms | 678,424 pt² |
| 横、今回 | 25 | 2.184 ms | 1.091 ms | 678,424 pt² |
| 縦、先行 | 8 | 2.130 ms | 4.523 ms | 881,920 pt² |
| 縦、今回 | 8 | 2.043 ms | 4.677 ms | 881,920 pt² |
