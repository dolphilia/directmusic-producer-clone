# UIF-04-01 停止中の編集位置からPlay From Start

## 原版と比較条件

SEG-11の `play-05` は2段のツールバーで、縦棒付きの緑の三角がPlay From Start、隣の緑の三角がPlay。Transport Optionsを表示した `play-08` では、ルーラーをクリックすると第1小節の途中に位置線が移り、淡黄色のルーラーとElapsed 0.000秒、Offset 1.250秒を表示した。Play From Start直後の `play-natural-01` では、左が赤い四角、右が境界線付きの赤い四角になり、Elapsed 1.079秒、Offset 1.078秒だった。[原版の再生と位置表示](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md#先頭からの再生テンポ画面の追従) · [比較資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-01/original.sha256)

MacではUIF-03-29の2文書Projectを複製し、Segment1を原版記録と同じ20小節・48384 ticks、Start 0、Repeat 0に設定した。3件のTempo、4/4→6/8、Sequence 3 Part・4音・PBendとExpressionは継承し、第1小節に比較用のBand0を追加した。原版の保存素材はcheckoutにないため、この合成素材を用いた。macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化。UIF-03-66のReleaseをハッシュで確認した。[素材生成](../../local/evidence/ui-fidelity/UIF-04-01/prepare.cpp) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-01/input.sha256) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-01/release.sha256)

## 操作と再生

両幅でTransport OptionsとPlay Cursorをオンにし、第1小節途中をクリックした。ルーラーは淡黄色となり、赤い位置線と1925 ticks、Elapsed 0.000秒、Offset 1.253秒を表示した。クリック位置の刻みで原版の1.250秒と3 msの差がある。Play From Startを押すと、左がStop Immediately、右がStop at Boundaryへ切り替わった。最初に採取できた48 kHzのCore Audio callbackの状態では、編集カーソルは0 ticksに戻り、ElapsedとOffsetは通常幅で約21 ms、狭幅で約53 msだった。画面の採取時点では両時刻が約0.6秒を示し、再生の位置線が元の編集位置より先頭側にあった。[原版との比較](../../local/evidence/ui-fidelity/UIF-04-01/play-from-start-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-01/accessibility.json) · [開始位置の検査](../../local/evidence/ui-fidelity/UIF-04-01/verification.json)

両幅で48384 ticks、31.5475625秒まで再生して自然終了し、再生ボタン・第1小節・Offset 0.000秒へ戻った。終端までの時間はTempoからの独立計算と1フレーム以内で一致し、callbackの非無音フレームは両幅で43,374だった。終了時の画面表示は31.548秒で、原版記録の31.559秒との差は11 ms。操作前後でProjectと両SGPのSHA-256は一致した。Release CTest 144件成功、S2の範囲WAVと文書SMFはUIF-03-69と全バイト一致した。音響録音・聴取は未実施。[通常幅のcallback](../../local/evidence/ui-fidelity/UIF-04-01/main-series.jsonl) · [狭幅のcallback](../../local/evidence/ui-fidelity/UIF-04-01/narrow-series.jsonl) · [保存物の照合](../../local/evidence/ui-fidelity/UIF-04-01/resave-check.log) · [CTest](../../local/evidence/ui-fidelity/UIF-04-01/ctest-release.log) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-04-01/s2.sha256)

停止中の編集位置、保存Startからの再生、2つの停止ボタンへの切替を現行実装で受入。MacのTransportにはBeat・Bar・Panicがあり、録音入力なしでは録音ボタンが灰色になる。Transport Optionsの並びと、原版のボタン下に出る操作説明にも表示差が残る。現在位置からのPlayと即時停止後の再開は次のケースで照合する。

## SEG-11の画像確認

掲載24点を本文順に確認し、最初の4点を個別に拡大した。続く `play-natural-05`〜`17` はテンポ・拍子・横追従と自然終了、`play-09`〜`play-15` と再開画像は現在位置からのPlay・手動停止と横スクロール、`play-17` 以降とカーソル画像はPlay Cursor解除中の編集位置と追従再開の根拠に使う。[画像1〜8](../../local/evidence/ui-fidelity/UIF-04-01/original-contact-01.png) · [画像9〜16](../../local/evidence/ui-fidelity/UIF-04-01/original-contact-09.png) · [画像17〜24](../../local/evidence/ui-fidelity/UIF-04-01/original-contact-17.png)
