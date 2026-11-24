# UIF-02-06 BoundaryのTimingラジオ

## 原版の根拠と比較条件

- O。Tree上のSegment1文書から391×200 pxの浮動Propertiesを開き、ImmediateのBoundaryを表示した。右下にTiming枠、Quick Response、After Prepare Timeの順。最初の丸の中心は約x=237、y=188 px。選択中は黒点、フォーカス中は文字の周囲に点線が出る。下矢印はAfter Prepare Time、上矢印はQuick Responseへ移る。原版の200 px高では2つ目のラベルが画面外にあり、下矢印とTabの到達はアクセシビリティで確認されている。Cut Off側からTabでTimingの選択中の項目へ入る。[初期状態](../../legacy/windows/docs/analysis/original-gui/figures/seg-prepare-07-boundary-default.jpg) · [クリック後](../../legacy/windows/docs/analysis/original-gui/figures/seg-prepare-08-quick-focus.jpg) · [下矢印後](../../legacy/windows/docs/analysis/original-gui/figures/seg-prepare-09-prepare-focus.jpg) · [原版本文](../../legacy/windows/docs/analysis/original-gui/seg-10-boundary-prepare-time.md)
- O。4/4、4小節、120 BPM相当、Start 0、Repeat 0。PChannel 1にMIDI 67／73／60を−960／−192／+768 clocksに置き、長さ96／96／191、Velocity 100。先頭再生でQuick Responseは本体1音、After Prepare Timeは3音。3音の発音間隔は0.500秒と0.625秒。Timingだけを変えたファイルは `segh` の20バイト目からのDWORDが `0x00000000 → 0x00000400`。[原版の録音と保存値](../../legacy/windows/docs/analysis/original-gui/seg-10-boundary-prepare-time.md#先頭再生の録音比較)
- L。修正前のMac版はTimingが1行のコンボ。Segment PropertiesをTreeの文書行から開く。macOS 15.6.1（24G90）、Retina 2倍。原版と同じ3音、Start、長さ、テンポを持つ合成Segmentを生成し、先頭にPChannel 1のBand0を置いた。Macの内蔵音源で音程を区別する。原版の追加小節と音色はこの素材では再現していない。[合成素材の生成](../../local/evidence/ui-fidelity/UIF-02-06/fixture.cpp)

## 受入条件

1. Timingを右列の縦2択で描き、丸、黒点、点線フォーカスを照合する。クリック、上下矢印、Cut Off側からのTabで選択中の項目に到達し、1回の変更で一方だけが選ばれる。391×200 ptでは選択時に縦スクロールして2択を表示する。
2. 保存と別起動、Undo／Redoを照合し、変更バイトが `triggerAfterPrepare` のみで、他の設定・音符・Project・別Segmentを保持する。
3. 保存した両モードで同じ先頭再生を行う。実出力のWAVから本体の音程とピックアップの有無、該当すれば音間隔を照合する。保存と再生で異なる結果が出た場合は実行結果と次の修正点を記録する。

## 実装とReleaseでの結果

Treeの文書行から開くBoundaryで、TimingをInvalidationの右に置いた。11 ptの丸と4 ptの黒点、ラベルの点線フォーカスを描く。410×410 ptでは丸の中心が約x=245、y=189／205 pt。391×200 ptではフォーカス進入時に27 ptスクロールし、x=235、y=162／178 ptに両方が見える。2択の行間とフォーカス時の自動スクロールはMac側の判断。原版の下側の丸は画面外にある。比較画像の上段は原版、下段はMacの初期・Quick Responseフォーカス・After Prepare Timeフォーカス。[比較画像](../../local/evidence/ui-fidelity/UIF-02-06/timing-comparison.png) · [変更前のコンボ](../../local/evidence/ui-fidelity/UIF-02-06/before-quick.jpg) · [描画と入力](../../apps/desktop/src/editors/ProducerProperties.cpp#L189)

| 操作 | 最終Releaseの観測（L） |
| --- | --- |
| 410×410 ptの浮動窓 | Quick Responseをクリックし、下矢印でAfter Prepare Time、上矢印でQuick Response。Shift+TabでInvalidationに戻り、Tabで選択中のAfter Prepare Timeに入った。切替中は常に1項目だけがオン。[下矢印後](../../local/evidence/ui-fidelity/UIF-02-06/after-down.jpg) · [Tab後](../../local/evidence/ui-fidelity/UIF-02-06/after-tab-prepare.jpg) |
| 391×200 ptと900 ptの本体 | InvalidationからTabでTimingへ移り、2択を表示。上下矢印と両項目のクリックで選択点とフォーカスが移動した。別プロセスでは900 ptの本体から同じ文書を開き、After Prepare Timeの選択とTab進入を確認した。[小窓のQuick](../../local/evidence/ui-fidelity/UIF-02-06/small-quick-revealed.jpg) · [小窓のPrepare](../../local/evidence/ui-fidelity/UIF-02-06/small-prepare.jpg) · [別起動後](../../local/evidence/ui-fidelity/UIF-02-06/prepare-reopened.jpg) |
| Undo／Redoと保存 | 上矢印の変更をUndoするとAfter Prepare Time、RedoでQuick Response。After Prepare Timeの保存前後で `segh` のDWORDは `0x00000020 → 0x00000420`。1,950バイト中、`segh` の21バイト目の `0x04` だけが変わった。3音・他のフラグ・Segment2・Projectのファイルを保持した。終了時のProject保存確認では、先にSegmentを保存した状態でProjectの未保存変更を破棄した。[Undo](../../local/evidence/ui-fidelity/UIF-02-06/after-undo.jpg) · [Redo](../../local/evidence/ui-fidelity/UIF-02-06/after-redo.jpg) · [保存したSegment](../../local/evidence/ui-fidelity/UIF-02-06/output/After%20Prepare%20Time.sgp) |

本体のInvalidationコンボは右列にTimingを置いた分だけ狭まり、391 ptでは長い選択名を省略表示する。全名はツールチップと選択メニューで読める。原版のCut Offの3つのラジオとその表示は次のケースへ引き継ぐ。[小窓の画面](../../local/evidence/ui-fidelity/UIF-02-06/small-quick-revealed.jpg)

## 先頭再生の差と引継ぎ

Play From Startを使い、ProducerのCore Audio callbackがデバイスへ渡すミックスを48 kHz／16 bit／ステレオWAVに収録した。両方とも8.000秒で自然終了した。独立したPCM読取で、Quick Responseの956,160フレームとAfter Prepare Timeの612,608フレームのそれぞれに、本体のMIDI 60に対応する区間が1件だけあった。前後の無音を除く6,687フレームは全サンプル一致。MacでのAfter Prepare Timeでは原版のMIDI 67と73に対応するピックアップ2音が出なかった。録音開始から演奏操作までの時間が異なるため、無音の長さは比較から除いた。[Quick ResponseのWAV](../../local/evidence/ui-fidelity/UIF-02-06/output/Quick%20Response.wav) · [After Prepare TimeのWAV](../../local/evidence/ui-fidelity/UIF-02-06/output/After%20Prepare%20Time.wav) · [Quickの終了診断](../../local/evidence/ui-fidelity/UIF-02-06/quick-end-monitor.json) · [Prepareの終了診断](../../local/evidence/ui-fidelity/UIF-02-06/prepare-end-monitor.json)

ラジオの外観・操作・保存を受け入れ、再生の一致は保留。先頭再生はSegment Startから開始し、レンダー計画で0以前に終わる音が除外される。UIF-04で、Start 0の先頭再生にAfter Prepare Timeのピックアップを接続し、同じ保存済み素材でQuickは60だけ、Prepareは67／73／60と0.500秒／0.625秒の間隔を再照合する。Bandの初期状態、Stop、位置表示、通常の開始と有限ループも回帰対象とする。原版のクリックから発音までの絶対時間と、物理スピーカーの聴取は未照合。[先頭再生の入口](../../apps/desktop/src/Main.cpp#L743) · [ノートの時刻処理](../../modules/engine/src/renderer.cpp#L815)

ReleaseのビルドとCTest 144件が成功した。同じバイナリをZIPに保存し、実行ファイルのSHA-256を照合した。[ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-02-06/after-release.sha256) · [ソースのSHA-256](../../local/evidence/ui-fidelity/UIF-02-06/after-sources.sha256) · [操作のアクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-02-06/accessibility.json) · [照合結果](../../local/evidence/ui-fidelity/UIF-02-06/verification.json) · [再計算手順](../../local/evidence/ui-fidelity/UIF-02-06/verify.py) · [CTest](../../local/evidence/ui-fidelity/UIF-02-06/ctest-release.log)

## SEG-10の画像確認

本文と21枚を掲載順に確認した。図7〜9と図18はTimingの丸と文字の周囲を個別に確認した。保存した6点の原版SGPと録音は原版本文の数値を参照した。[一覧1〜7](../../local/evidence/ui-fidelity/UIF-02-06/original-contact-1.jpg) · [8〜14](../../local/evidence/ui-fidelity/UIF-02-06/original-contact-8.jpg) · [15〜21](../../local/evidence/ui-fidelity/UIF-02-06/original-contact-15.jpg) · [原版資料と画像のSHA-256](../../local/evidence/ui-fidelity/UIF-02-06/original.sha256)

| 原版画像（O） | 読み取った状態 | 照合先 |
| --- | --- | --- |
| `seg-prepare-01-instrument-menu.jpg` | Sequenceの楽器メニューでInsert New Instrumentが有効 | UIF-05 |
| `seg-prepare-02-band-inserted.jpg` | 楽器欄がPianoへ変わり、先頭にBand0 | UIF-05 |
| `seg-prepare-03-band-piano.jpg` | Band0の子窓にPChannel 1とPiano 1 | UIF-05 |
| `seg-prepare-04-three-notes.jpg` | 小節1より前に2音、後に1音が見える | UIF-03、UIF-04 |
| `seg-prepare-05-segment-menu.jpg` | Segment1の内側の文書行からPropertiesを開く | UIF-02-06 |
| `seg-prepare-06-boundary-context.jpg` | エディターの右下にBoundaryの浮動窓 | UIF-02-06 |
| `seg-prepare-07-boundary-default.jpg` | Immediate、無効のAlign Options、Quick Responseの黒点 | UIF-02-06 |
| `seg-prepare-08-quick-focus.jpg` | Quick Responseの文字周囲に点線 | UIF-02-06 |
| `seg-prepare-09-prepare-focus.jpg` | 下矢印後にQuickの点が消え、移動先ラベルは画面外 | UIF-02-06 |
| `seg-prepare-10-quick-playing.jpg` | Quick Response再生中。赤い位置線と停止ボタン | UIF-04 |
| `seg-prepare-11-quick-ended.jpg` | Quickの自然終了後、位置線が先頭へ戻る | UIF-04 |
| `seg-prepare-12-prepare-playing.jpg` | After Prepare Time再生中 | UIF-04 |
| `seg-prepare-13-prepare-ended.jpg` | After Prepare Timeの自然終了 | UIF-04 |
| `seg-prepare-14-cutoff-first.jpg` | 左列のDon't Cut Offにポインター | UIF-02-07 |
| `seg-prepare-15-cutoff-secondary.jpg` | 下矢印1回で2択目に点線 | UIF-02-07 |
| `seg-prepare-16-cutoff-regenerate.jpg` | 下矢印2回で画面外の3択目へ | UIF-02-07 |
| `seg-prepare-17-cutoff-tab.jpg` | Cut OffからTabで右列Timingへ | UIF-02-06、UIF-02-07 |
| `seg-prepare-18-quick-return.jpg` | 上矢印でQuickに点線と黒点が戻る | UIF-02-06 |
| `seg-prepare-19-saved-reopen.jpg` | 保存後にDon't Cut OffとQuickに選択点 | UIF-02-06、UIF-02-07 |
| `seg-prepare-20-view-four.jpg` | Viewの基準4項目 | UIF-01 |
| `seg-prepare-21-idle.jpg` | Projectを閉じた状態 | UIF-01 |
