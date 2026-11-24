# UIF-03-58 Clocktimeゼロから3.250秒への復帰

## 原版と比較条件

図10のLengthは `0:03:250` で、小節目盛りとTimeSig値はゼロのときと同じく空。図12では別Projectで0分3秒250ミリ秒、参考2 Measuresと小節指定側の2小節・`0:04:000` を表示する。図41は横ズーム縮小1回の後も目盛りが空だった記録。本文では音楽長4992 ticks、参照時間長32500000（100 ns単位）を保存し、ゼロの確定時に `sgdl/segd` に入った正の無限大が後続の保存にも残ったとしている。[原版のLengthと保存解析](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#length) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-58/original.sha256)

UIF-03-57の保存済みProjectを複製した。4/4・1拍4分割、TimeSigのみ、120 BPM、Start `1:1:1:0`、Repeat 0、Clocktimeゼロ。ReleaseをRetina 2倍で起動し、本体1280×828 ptと900×828 ptの通常サイズの子窓で試した。[ゼロのTimeline](../../local/evidence/ui-fidelity/UIF-03-58/main-zero-timeline.jpg)

## 入力・表示・別起動

両幅でSecond 3、Millisecond 250を入力してTabで進むと、参考表示は2 Measures。1280 ptではOKをクリックし、900 ptではEscで `0:00:000` に戻した後、同じ入力をReturnで確定した。Propertiesは `0:03:250`。両幅で小節番号1・2、拍線、TimeSigの `4/4` が戻った。別プロセスでも同じTimelineとClocktimeが復元され、横ズーム縮小1回で先頭から終端までが約156 ptから125 ptへ縮まり、小節番号と `4/4` は読めた。[入力中のLength](../../local/evidence/ui-fidelity/UIF-03-58/main-positive-preview.jpg) · [狭幅のTimeline](../../local/evidence/ui-fidelity/UIF-03-58/narrow-positive-timeline.jpg) · [図12との比較](../../local/evidence/ui-fidelity/UIF-03-58/length-comparison.png) · [図10・41との比較](../../local/evidence/ui-fidelity/UIF-03-58/timeline-comparison.png)

3.250秒の保存済みProjectの別コピーでNumber Measuresに切り替えると、2小節・`0:04:000` と表示した。Escで `0:03:250` に戻り、切り替え直してReturnで確定すると `2 Bars`。Timelineに2小節と `4/4` を表示し、音楽長6144 ticks、参照時間長0、参照時間長フラグなしで保存した。3.250秒側は両幅でSGPが全バイト一致し、`segh` の音楽長4992 ticks、参照時間長32500000、参照時間長フラグ1を確認した。すべてのSGPでTimeSigトラックを保持した。3.250秒の別起動で無変更OKと再保存を行った後も、PROとSGPのSHA-256が一致した。[小節指定への切替](../../local/evidence/ui-fidelity/UIF-03-58/measures-preview.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-58/accessibility.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-58/verification.json)

## 受入と表示差

Play From Startは確定直後と別プロセスの両方で自然終了し、48 kHzのCore Audio callbackでElapsedとOffset 3.250秒、終端4992 ticksを確認した。TimeSigのみの素材で非無音フレームは0。Release CTest 144件が成功し、候補ZIPと収録実行ファイルの一致を確認した。[確定直後のcallback](../../local/evidence/ui-fidelity/UIF-03-58/main-positive-callback.json) · [別起動のcallback](../../local/evidence/ui-fidelity/UIF-03-58/reopen-positive-callback.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-58/ctest-release.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-03-58/release.sha256)

入力、換算、保存、別起動を既存実装で受入。原版は正の長さに戻しても目盛りとTimeSig値が空のままだった。Mac版は有限の表示倍率でTimelineを再描画し、編集位置と拍子を読める状態に戻す。この表示差を採用する。原版の表示用チャンクを持つ実ファイルの読み戻し、Windowsでの再試験、音響録音・聴取は未実施。
