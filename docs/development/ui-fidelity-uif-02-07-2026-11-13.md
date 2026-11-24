# UIF-02-07 BoundaryのCut Offラジオ

## 原版の根拠と受入条件

- O。Segment文書のBoundaryではImmediateとQuick Responseのとき、左下にDon't Cut Off、Don't Cut Off Secondary Segs、Cut Off (Regenerate 2ndary Segs)の順。丸の中心はx≈19 px、最上段はy≈176 px。391×200 pxの原版では3択目が画面外にある。クリック、上下矢印、Cut OffからTabで選択中のTimingへ移動した。保存値は順に `0x00008000`、`0x10000000`、`0`。[原版の選択と保存値](../../legacy/windows/docs/analysis/original-gui/seg-10-boundary-prepare-time.md#cut-off-の3択と-tab-移動) · [切替元の保持](../../legacy/windows/docs/analysis/original-gui/figures/seg-cutoff-13-source-keep.jpg) · [切替先のSecondary維持](../../legacy/windows/docs/analysis/original-gui/figures/seg-cutoff-15-destination-keep-secondary.jpg)
- O。Aと独立したBを再生し、CにDirect Transitionした。Defaultの4回はCの値を使用。保持／Secondary維持／Cut Offで、切替後のA・Bは両方／Bのみ／両方解除。Cの音とBの9秒地点の後続音は全条件で検出。明示指定時は明示値を使用した。[原版の録音条件と結果](../../legacy/windows/docs/analysis/original-gui/seg-10-boundary-cutoff.md)
- L。修正前のReleaseは左がInvalidationコンボ、右がTimingラジオ。MacはmacOS 15.6.1（24G90）、Retina 2倍。4/4、120 BPM、8小節、Band0、PChannel・音高・長さを原版に揃えた合成素材を使う。Aは保持、Bは独立枠、Cの設定を切り替える。Macの内蔵音源を使用。[合成素材](../../local/evidence/ui-fidelity/UIF-02-07/fixture.cpp)

1. 左列に3択、通常・選択・フォーカス・無効の丸を表示する。上下キーとクリック、Tabで選択中のTimingへ進み逆Tabで選択中のCut Offへ戻る。391×200 ptでも3択へ到達する。
2. 3モードの保存と別起動を照合し、変更をCut Offのビットに限定する。相反する既存のビットは画面で区別し、文書を保つ。Undo／Redoで選択点と保存値が対応する。
3. 保存値を使った切替で旧Primary、独立Secondary、後続音が既存のWAV／SMFと対応することを検証する。

## 実装とReleaseでの結果

TimingとCut Offでラジオの丸・点線枠、クリック、矢印、選択中の項目だけを通るTabを共用した。左列の丸はx=19 pt付近、通常の410×410 ptの浮動窓ではy=178／194／210 ptに並ぶ。391×200 ptではフォーカス時に縦スクロールし、3択とも見えた。320×200 ptでは長いラベルを2行に折り返した。行高16 ptと小窓のスクロール・折り返しはMac側の判断。[ラジオの描画と入力](../../apps/desktop/src/editors/ProducerProperties.cpp#L190) · [配置](../../apps/desktop/src/editors/ProducerProperties.cpp#L1714) · [原版とMacの比較](../../local/evidence/ui-fidelity/UIF-02-07/cutoff-comparison.png)

| 操作 | 最終Releaseの観測（L） |
| --- | --- |
| ポインターとキー | Cで最上段をクリックし、下矢印2回で順にSecondary維持と打ち切りを選択。各時点で黒点は1個。Tabで右のQuick Response、Shift+Tabで左の選択中の3択目に戻った。Undoは2択目、Redoは3択目を復元した。[1択目](../../local/evidence/ui-fidelity/UIF-02-07/keep-click.jpg) · [2択目](../../local/evidence/ui-fidelity/UIF-02-07/secondary-down.jpg) · [3択目](../../local/evidence/ui-fidelity/UIF-02-07/regenerate-down.jpg) · [TimingへTab](../../local/evidence/ui-fidelity/UIF-02-07/tab-to-timing.jpg) |
| 小窓と無効表示 | 391×200 ptで3択目のラベルと点線を表示し、320×200 ptでも3択に到達。相反するCut Offの2ビットを持つ文書では、警告と3択の無効表示を確認した。同文書のAfter Prepare Timeはオンで、無変更保存後の全バイトが一致した。[391 pt](../../local/evidence/ui-fidelity/UIF-02-07/narrow-regenerate.jpg) · [320 pt](../../local/evidence/ui-fidelity/UIF-02-07/minimum-width.jpg) · [相反するビット](../../local/evidence/ui-fidelity/UIF-02-07/conflicting-flags.jpg) |
| 保存と別起動 | Cの `segh` のオフセット20のDWORDは、保持 `0x00008020`、Secondary維持 `0x10000020`、打ち切り `0x00000020`。各保存差はCut Offビットに限られた。3つの保存物をそれぞれ別プロセスで開き、Cの選択点を確認した。保持の復元は900 ptの本体でも採取した。Project、A、B、相反するビットの文書は前後で一致した。[保持の復元](../../local/evidence/ui-fidelity/UIF-02-07/keep-reopened.jpg) · [Secondary維持の復元](../../local/evidence/ui-fidelity/UIF-02-07/secondary-reopened.jpg) · [打ち切りの復元](../../local/evidence/ui-fidelity/UIF-02-07/cut-reopened.jpg) |

## 保存した既定値での切替

各モードの別プロセスでAを先頭再生し、Immediate・Quick Responseの独立枠からBを開始。TreeでCの文書行を選び、TransitionのStartはDefault、BridgeはDirect、InvalidationはUse Destination's Defaultで切り替えた。Aの保存値は全試行で保持。録音はCore Audio callbackの出力ミックスを48 kHz／16 bit／ステレオWAVで収録した。4音の基音を80 msのHann窓、20 ms刻みで追い、C発音0.4〜1.2秒後の振幅中央値を切替前の中央値と比較した。[操作のアクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-02-07/accessibility.json) · [再計算手順](../../local/evidence/ui-fidelity/UIF-02-07/verify.py)

| Cの保存モード | A／Bの切替後の振幅比 | CとBの後続音 |
| --- | --- | --- |
| Don't Cut Off | 99.72%／100% | Cの66とBの55を検出。Bの後続音はBの開始から9.00秒。[WAV](../../local/evidence/ui-fidelity/UIF-02-07/output/Keep%20All.wav) |
| Don't Cut Off Secondary Segs | 0%／100% | Cの66とBの55を検出。Bの開始から9.00秒。[WAV](../../local/evidence/ui-fidelity/UIF-02-07/output/Keep%20Secondary.wav) |
| Cut Off (Regenerate 2ndary Segs) | 0%／0.02% | Cの66とBの55を検出。Bの開始から9.00秒。[WAV](../../local/evidence/ui-fidelity/UIF-02-07/output/Cut%20All.wav) |

3本のWAVは、保存値で決まる保持音とBの後続発音について原版記録と一致した。以前のTriggerと手動TransitionのWAV／SMF検査も再実行し、3条件のNote Off、後続Note On、CC11 Resetと対応させた。今回の録音は保存した既定値で切り替えた3条件。明示指定と入れ子の発音は既存の手動切替記録にある。[今回の測定結果](../../local/evidence/ui-fidelity/UIF-02-07/verification.json) · [以前のTrigger検査結果](../../local/evidence/ui-fidelity/UIF-02-07/prior-trigger-wav-smf.json) · [以前の手動切替の記録](reconstruction-gui-nested-invalidation-2026-11-12.md)

Cut Offの外観、操作、保存、保存値での切替を受け入れた。ReleaseのビルドとCTest 144件が成功し、保存した同じ実行ファイルをZIP内でも照合した。次はUIF-02-08でLoopのClock Time Loopingチェック欄を照合する。[ビルドと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-02-07/after-release.sha256) · [CTest](../../local/evidence/ui-fidelity/UIF-02-07/ctest-release.log) · [次の原版観測](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md)

## SEG-10の画像確認

本文と23枚を掲載順に確認した。図13〜17と前回の図14〜17・19は下端を個別に拡大した。原版の保存SGPとWAVについては本文の照合値を使用した。[一覧1〜8](../../local/evidence/ui-fidelity/UIF-02-07/original-contact-1.jpg) · [9〜16](../../local/evidence/ui-fidelity/UIF-02-07/original-contact-9.jpg) · [17〜23](../../local/evidence/ui-fidelity/UIF-02-07/original-contact-17.jpg) · [資料と画像のSHA-256](../../local/evidence/ui-fidelity/UIF-02-07/original.sha256)

| 原版画像（O） | 読み取った状態 | 照合先 |
| --- | --- | --- |
| `seg-cutoff-01-primary-note.jpg` | Aの低い持続音 | UIF-02-07 |
| `seg-cutoff-02-secondary-notes.jpg` | Bの持続音と5小節目の後続音 | UIF-02-07 |
| `seg-cutoff-03-destination-note.jpg` | CのPChannel 3の持続音 | UIF-02-07 |
| `seg-cutoff-04-secondary-toolbar.jpg` | ViewでSecondaryの行を表示 | UIF-04 |
| `seg-cutoff-05-secondary-list.jpg` | 1枠のコンボに3文書の候補 | UIF-04 |
| `seg-cutoff-06-secondary-settings.jpg` | Immediate、Quick Response、Controlling Segmentオフ | UIF-04 |
| `seg-cutoff-07-use-default.jpg` | Use Segment's Default時の灰色のCut OffとTiming | UIF-04 |
| `seg-cutoff-08-primary-play.jpg` | A再生中。Primaryの停止アイコン | UIF-02-07 |
| `seg-cutoff-09-secondary-play.jpg` | B再生中。枠のコンボは無効 | UIF-02-07 |
| `seg-cutoff-10-select-destination.jpg` | TreeでCを選択し、表示と位置線はA | UIF-02-07 |
| `seg-cutoff-11-transition-playing.jpg` | Cへ切替後もBの停止ボタンを表示 | UIF-02-07 |
| `seg-cutoff-12-playback-stopped.jpg` | Stop Immediateで両方の開始ボタンに戻る | UIF-02-07 |
| `seg-cutoff-13-source-keep.jpg` | AのDon't Cut Offに選択点 | UIF-02-07 |
| `seg-cutoff-14-destination-default.jpg` | Cの上2択は未選択。下段が画面外 | UIF-02-07 |
| `seg-cutoff-15-destination-keep-secondary.jpg` | Cの2択目に選択点と点線 | UIF-02-07 |
| `seg-cutoff-16-source-regenerate.jpg` | Aで画面外の3択目を選択 | UIF-02-07 |
| `seg-cutoff-17-destination-keep-all.jpg` | CだけDon't Cut Offを選択 | UIF-02-07 |
| `seg-cutoff-18-transition-boundary-list.jpg` | 明示設定の境界コンボを開く | UIF-04 |
| `seg-cutoff-19-explicit-cutoff.jpg` | 明示のImmediate、Cut Off、Quick Response | UIF-04 |
| `seg-cutoff-20-close-save-prompt.jpg` | Projectを閉じる際のBの保存確認 | UIF-01、UIF-09 |
| `seg-cutoff-21-unresponsive.jpg` | Treeが空になった後に応答なし | UIF-09 |
| `seg-cutoff-22-recovered-view.jpg` | 復旧後のViewは基準の4項目 | UIF-01、UIF-09 |
| `seg-cutoff-23-recovered-ready.jpg` | 復旧後にProjectを閉じた待機状態 | UIF-09 |
