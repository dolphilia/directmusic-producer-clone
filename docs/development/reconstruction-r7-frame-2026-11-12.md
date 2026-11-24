# GUI-07Bの本体、ツールバー、子窓

2026-11-12（日本時間）。原版5.3.0.900のUI01に合わせ、同じ合成ProjectでSegment1の子窓を最大化し、PChannel 1・2を畳んでPChannel 10を展開した。原版は1280×752 pxの掲載画像、Macは1280×800 ptの内容領域をRetina 2×で確認した。原版のProjectは保存値の記録を参考にした合成入力で置き換えた。Mac側では修正前後とも同じズーム・左端・鍵盤位置を使った。[原版の通常表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-19-compact-segment.jpg) · [Synth追加](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-21-show-synth.jpg) · [全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [入力のSHA-256](../../local/evidence/r7-frame/input.sha256)

## 最大化した状態の比較

| 項目 | 原版 | 修正前のMac | 修正後のMac |
| --- | --- | --- | --- |
| メニュー下端から作業領域まで | 通常60 px、Synth追加90 px、全表示270 px | 60／90／268 pt | 60／90／270 pt。900 pt幅の全表示はSecondaryの横スクロールで281 pt |
| Standardの操作領域 | 右端は約221 px | 最後のボタンの右端366 pt。区切り線は全幅 | 操作枠の右端238 pt。Properties、ズーム、Treeをアイコン化した |
| Transport Controls | 操作枠の右端は約404 px | 最後のボタンの右端556 pt | 操作枠の右端488 pt。Beat／Bar停止とPanicに届く |
| PChannel 10のピアノロール | 通常・全表示とも約165 px、約15鍵。その下にCCとBands | 通常約460 pt、全表示約243 pt | どちらも165 pt、標準の縦ズームで15鍵。その下にCC・Bands、残りは白地 |
| 第1小節の左端と小節間隔 | 約274 px、150 px間隔 | 271 pt、150 pt間隔 | 271 pt、150 pt間隔。1280 ptの各表示で第1〜7小節の始点が見える |

メニューと本体を明るい灰色にし、各ツールバーの区切りを操作のある範囲に収めた。Bookmarksはドロップダウンと4つの操作を同じ段にまとめた。Secondaryの幅を抑え、Transitionを枠の隣に置いた。Macの操作名とツールチップを残し、Part・Snap・PChannelはTimeline上端の選択欄から変更できる。先頭の音符があるPartでは新規表示時にその音高の周辺を表示し、保存済みの鍵盤位置は読み戻す。[ツールバーの配置](../../apps/desktop/src/Main.cpp) · [ピアノロールの配置](../../apps/desktop/src/editors/Timeline.cpp)

## 操作、保存と再演奏

- 900 pt幅でSecondaryを149 pt横へ送り、第4枠のPerformance Boundaryを開いて取り消した。BookmarksのAddも開いて取り消した。ロール上の音符を選んでF11を押すとMIDI 60、Velocity 80、Start `2:2:2:0` が表示された。
- メニュー行の復元を重なる窓の絵にした。最大化したSegment2を閉じると、修正前は編集窓がSegment1に戻っても次回PrimaryがSegment2に残った。JUCEが非表示の子窓を選んだ後、表示とフォーカスを更新したところで通知するよう修正した。再試験で親タイトル、次回Primary、PropertiesがSegment1に揃い、PChannel 10は展開したままだった。[原版の子窓操作](../../legacy/windows/docs/analysis/original-gui/seg-02-mdi.md) · [子窓の切替](../../apps/desktop/src/appearance/Workspace.cpp)
- Segment1の先頭から再生し、48 kHz／256 framesのMac内蔵出力で非ゼロ6,687 framesとStop後のpeak 0を確認した。左端を第2小節の3072 ticks、鍵盤スクロールを60にし、全表示からSynth追加の3段に戻してSave Projectと通常終了。別プロセスでは設定だけでProjectと3段表示が戻り、Segment1を開くと左端・PChannel 10の展開・鍵盤位置が一致した。Projectと子文書2件のSHA-256も一致した。[Core Audio診断](../../local/evidence/r7-frame/final-live.json) · [復元に使った設定](../../local/evidence/r7-frame/Final.settings)

画面の採取には[配置修正のRelease](../../local/evidence/r7-frame/candidate.sha256)、子窓の切替・保存・再演奏には[切替修正後のRelease](../../local/evidence/r7-frame/candidate-close.sha256)を使用した。最終候補のDebug／ReleaseのCTestは各143件成功。S1・S2・S3の範囲WAVを再生成し、対応する修正前のWAVと全バイト一致した。同じ候補でTimelineの比較素材も開き、4/4・1小節150 ptでPBendを選択し、Expressionを同時に表示した。次はこの状態を起点に、小節・拍・グリッドの強弱と選択・ハンドルを原版画像と照合する。[WAV照合のSHA-256](../../local/evidence/r7-frame/regression/verified.sha256) · [Timeline比較の設定](../../local/evidence/r7-timeline/Before.settings) · [原版のPBendとExpression](../../legacy/windows/docs/analysis/original-gui/figures/cc-36-expression-lane.jpg) · [GUI-07Bの受入](../plans/original-gui-fidelity-plan.md#優先して詰める差)
