# UIF-04-02 現在位置からのPlayと即時停止

## 原版と比較条件

SEG-11の `play-09` では第3小節の途中を選ぶとOffset 5.047秒。右のPlay後の `play-position-01` はElapsed 0.509秒、Offset 5.556秒だった。Stop Immediate後の `play-10` では緑の再生ボタンに戻り、横スクロール位置とOffset 13.887秒を保持した。位置を動かさずPlayを押した `play-resume-03` の試行では停止表示が続いた。ルーラーでOffset 13.880秒を選び直すと、`play-resume-ruler-01` ではElapsed 0.398秒・Offset 14.278秒まで進んだ。[原版の操作と6画像](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md#現在位置からの-play-と停止) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-02/original.sha256)

UIF-04-01の2文書Projectを複製し、同じReleaseで比較した。Segment1は20小節・48384 ticks・Start 0・Repeat 0、4/4→6/8。子窓最大化、Play Cursorオン、本体1280×828 ptと900×828 pt。Macの撮影はRetina 2倍。再生や停止を押した時刻は原版の撮影時刻と異なるため、再開位置をtickと時刻の差で照合した。[入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-02/input.sha256) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-02/release.sha256)

## 操作結果

両幅で第3小節第3拍（7680 ticks）をクリックすると、淡黄色のルーラーと位置線、Elapsed 0.000秒・Offset 5.047秒を確認した。右のPlayを押すと左がStop Immediately、右がStop at Boundaryへ切り替わった。48 kHzのCore Audio callbackで、最初の再生、停止直後の再開、ルーラーで選び直した後の再開それぞれについて、OffsetからElapsedを引いた値が開始tickから計算した時刻と1フレーム以内で一致した。[画面比較](../../local/evidence/ui-fidelity/UIF-04-02/resume-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-02/accessibility.json) · [callback検査](../../local/evidence/ui-fidelity/UIF-04-02/verification.json)

| 操作 | 1280 pt | 900 pt |
| --- | --- | --- |
| 第3小節からPlay後の画面 | Elapsed 0.608秒、Offset 5.656秒 | Elapsed 0.597秒、Offset 5.645秒 |
| 最初のStop Immediately | 14266 ticks、Offset 9.335秒、表示左端0 ticks | 25293 ticks、Offset 16.514秒、表示左端16437 ticks |
| 位置を動かさず再開 | 14266 ticksから再開 | 25293 ticksから再開 |
| 再度停止してルーラーを選び直す | Offset 13.876秒、表示左端13295 ticks | Offset 17.434秒、表示左端24679 ticks |
| 選び直した位置から再開 | 21241 ticksから再開 | 26707 ticksから再開 |

各停止で、直前に見えていた横表示範囲を保ち、停止tickを編集位置に反映した。原版で一度反応しなかった停止直後のPlayは、Macでは停止位置から再開できる挙動を維持する。原版での不応答条件は未特定。Macでは位置線の色やツールバー配置にも差がある。[通常幅のcallback](../../local/evidence/ui-fidelity/UIF-04-02/main-series.jsonl) · [狭幅のcallback](../../local/evidence/ui-fidelity/UIF-04-02/narrow-series.jsonl)

## 受入

現在位置からのPlay、即時停止、2通りの再開を現行実装で受入。今回の再生区間は比較用の4音より後で、callbackの非無音フレームは0。音響録音・聴取は未実施。無変更保存後もProjectと両SGPは全バイト一致し、Release CTest 144件が成功した。S2の範囲WAVと文書SMFはUIF-04-01と全バイト一致した。[保存物の照合](../../local/evidence/ui-fidelity/UIF-04-02/resave-check.log) · [CTest](../../local/evidence/ui-fidelity/UIF-04-02/ctest-release.log) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-04-02/s2.sha256)
