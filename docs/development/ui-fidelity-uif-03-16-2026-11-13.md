# UIF-03-16 PBendの右上ハンドル

## 原版の根拠と受入条件

- O。1280×752 px、96 DPI、4/4、約150 px／小節、停止中。選択したPBendの右上を (402, 376) から (445, 390) へ動かすと、赤いSineの枠が右へ43 px伸び、上端が中心線に近づいた。F11で直前のResetに戻り、Curve(s)の開始は1／2／3／0から1／2／3／−5、終了は1／4／3／−41から2／1／3／67、長さは0／3／0／72になった。始点は0、終点は5938→3071。[原版の前後](../../local/evidence/ui-fidelity/UIF-03-16/original-resize.png) · [原版のCurve(s)](../../legacy/windows/docs/analysis/original-gui/figures/cc-28-pbend-resized-values.jpg)
- O。後の2曲線保存で同じPBendは開始1147、長さ2376 ticks、PChannelフィールド0、8192→11263。保存時には既にTypeをLinearへ切り替えていた。[原版の保存記録](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md#取消保存別プロセスでの確認)
- L。変更前のMac版では43 pt右・14 pt下で、開始1152、終了3528、長さ2376 ticks、終点3071。Resetタブには復帰した。原版の開始1147と終了3523は、150 px／小節で既存枠の左右を整数の画面座標に置き直してから換算すると得られる（I）。[変更前の画面](../../local/evidence/ui-fidelity/UIF-03-16/before-resized-properties.jpg) · [変更前のSGP](../../local/evidence/ui-fidelity/UIF-03-16/before-resized.sgp)

1. 1280 ptと900 ptで同じSineの右上を43 pt右・14 pt下へ動かし、枠の位置、開始1147・終了3523・長さ2376 ticks、始点0・終点3071を照合する。
2. クリックだけの操作と縦だけのドラッグも確認し、F11のReset復帰と元のReset値を照合する。
3. 保存、Undo／Redo、別起動で曲線と他のデータを照合し、書き出したSMFでPitch Bendと元の4音を確かめる。

## 実装とReleaseでの照合

PBendの右端を横に動かすと、ドラッグ開始時の表示を基準に枠の左右を整数の横座標へ丸める。右にドラッグ量を加えてから、左右をticksに戻す。150 pt／小節の試験では、表示原点から56 ptの左端が1147 ticks、129＋43 ptの右端が3523 ticksになった。縦方向は従来の値換算を使い、クリックのみと横移動のない操作では時刻を保持する。[Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp)

macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、ツールバー2段、停止中、4/4・120 BPM・150 pt／小節。UIF-03-15の初回Sineを含む3 PartのSGPを使用した。右上付近から43 pt右・14 pt下へ動かすと、両幅で赤い曲線が右へ86 Retina px伸び、上端が28 Retina px下がった。ステータスは原版と同じ `Curve 00:00.746`。F11では両幅で直前に見たResetタブへ戻り、Enable Reset、値0、期間19／2／2／0を確認した。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-16/prepare.py) · [1280 ptのドラッグ後](../../local/evidence/ui-fidelity/UIF-03-16/main-resized.jpg) · [900 ptのドラッグ後](../../local/evidence/ui-fidelity/UIF-03-16/narrow-resized.jpg) · [Resetタブに復帰](../../local/evidence/ui-fidelity/UIF-03-16/main-returned-reset.jpg)

| 操作 | 開始 → 終了（ticks） | 長さ（ticks） | 始点 → 終点の値 |
| --- | ---: | ---: | ---: |
| 入力と右上のクリックのみ | 1152 → 2647 | 1495 | 0 → 5938 |
| 縦だけ14 pt | 1152 → 2647 | 1495 | 0 → 3071 |
| 右へ43 pt・下へ14 pt | 1147 → 3523 | 2376 | 0 → 3071 |

Curve(s)では開始1／2／3／−5、終了2／1／3／67、長さ0／3／0／72。両幅の保存物は全バイト一致し、Undoは入力と、Redoは変更後と全バイト一致した。変更したRIFFリーフは第1 Sequenceの `curl` のみ。Sine、Reset、PChannelフィールド0、元の4音、ProjectとSegment2を確認した。変更した文書は別プロセスで開いて、Curve(s)とResetを再照合した。[原版とMacのCurve(s)](../../local/evidence/ui-fidelity/UIF-03-16/properties-comparison.png) · [別起動のCurve(s)](../../local/evidence/ui-fidelity/UIF-03-16/reopen-properties.jpg) · [縦だけのドラッグ](../../local/evidence/ui-fidelity/UIF-03-16/narrow-vertical.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-16/verification.json)

別起動のSMFは元の4音と572件のPitch Bendを含む。1147 ticksで8192、3507 ticksで丸め後の最大値11263、63811 ticksで8192へのResetを確認した。保存前後のSGPから別プロセスで0〜5000 ticksを48 kHz・16-bit stereo WAVに書き出した。Pitch Bend前の35,000 framesは全バイト一致し、D5の区間では左チャンネルの上向きゼロ交差間隔の中央値が150から157 framesになった。ReleaseビルドとCTest 144件が成功し、ZIP内の実行ファイルは検証候補と一致した。[SMF](../../local/evidence/ui-fidelity/UIF-03-16/main/PBend-resized.mid) · [変更前WAV](../../local/evidence/ui-fidelity/UIF-03-16/initial.wav) · [変更後WAV](../../local/evidence/ui-fidelity/UIF-03-16/resized.wav) · [CTest](../../local/evidence/ui-fidelity/UIF-03-16/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-16/release-archive.sha256)

### 受入と残差

右上のドラッグ、曲線の時刻と値、Resetタブへの復帰、保存・Undo／Redo・別起動を受入。左右の整数座標から時刻に戻す方法は原版の結果からの推定。原版の確定直後のOffsetは00:00:01.693、Macでは00:00:01.625で差が残った。原版の押下中の形状・ポインターと、実音の録音・聴取は未照合。[原版のステータス](../../local/evidence/ui-fidelity/UIF-03-16/original-resized-status.png) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-16/accessibility.json)
