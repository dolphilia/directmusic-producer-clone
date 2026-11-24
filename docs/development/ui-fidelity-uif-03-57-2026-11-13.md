# UIF-03-57 Clocktimeゼロの確定と再読込

## 原版と比較条件

図8では1小節の4/4 SegmentでClocktimeの3欄がゼロでも、参考表示は1 Measure。図9ではOK後にLengthが `0:00:000` になり、小節目盛りと `4/4` の値が消える。TimeSigの行見出しと先頭の赤い線は見える。本文の保存解析では `segh` の音楽長と参照時間長がともに0。図11は別Projectでの再読込でも同じLengthと空の目盛りを示す。Mac側はUIF-03-56の図の対照を複製した。4/4・1拍4分割、TimeSigのみ、Start `1:1:1:0`、Repeat 0。[原版の記録](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#length) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-57/original.sha256)

## 修正とGUI照合

変更前は3欄をゼロにすると参考小節数が空になり、OKが無効だった。Segment Lengthの計算でゼロを受け付け、音楽長0 ticks・参考1 Measureとした。原版で照合できたStartが先頭・Repeat 0の条件を基準とし、ゼロにすると有効なStartやLoopを失う編集は拒否する。既存のゼロ長Clocktimeは無変更OKで保持する。Timelineは既存の長さに基づく描画で、目盛りとTimeSig値が空になった。[変更前](../../local/evidence/ui-fidelity/UIF-03-57/before-zero.jpg) · [長さの計算と保存](../../modules/formats/src/segment_edit.cpp) · [回帰試験](../../tests/segment_edit_tests.cpp)

1280 ptと900 ptのReleaseでSecondを0にし、図8と同じ1 Measureと有効なOKを確認した。通常幅はOKをクリックし、狭幅ではEscで `1 Bar` に戻した後、入力し直してReturnで確定した。確定後は `0:00:000` とStart `1:1:1:0`。Timelineの小節目盛りと `4/4` が消え、TimeSig見出しと先頭の赤い線は残った。Undoで1小節と `4/4` が戻り、Redoで再び消えた。別プロセスで保存済みProjectを開いても、同じTimelineとClocktimeの3欄、1 Measureを確認した。[図8との比較](../../local/evidence/ui-fidelity/UIF-03-57/zero-preview-comparison.png) · [図9・11とUndo／Redoの比較](../../local/evidence/ui-fidelity/UIF-03-57/zero-timeline-comparison.png) · [狭幅のTimeline](../../local/evidence/ui-fidelity/UIF-03-57/narrow-zero-timeline.jpg) · [別起動のProperties](../../local/evidence/ui-fidelity/UIF-03-57/reopen-zero-properties.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-57/accessibility.json)

## 保存・演奏・受入

独立したRIFF解析で両幅のSGPが全バイト一致し、`segh` の音楽長と参照時間長はともに0、参照時間長フラグは1と確認した。TimeSigを含む他のチャンクは元のSGPと一致した。別起動で無変更OKと再保存を行った後も、PROとSGPのSHA-256は一致した。原版ではこの操作で `sgdl/segd` の表示倍率が正の無限大になったという記録がある。Macの試験素材では保存時も有限の描画尺度を使い、この表示用チャンクは生成しなかった。[独立検査](../../local/evidence/ui-fidelity/UIF-03-57/verification.json) · [再保存の比較基準](../../local/evidence/ui-fidelity/UIF-03-57/pre-reopen.sha256)

MacのPlay From Start後はCore Audio callbackでElapsedとOffsetが0のまま停止し、非無音フレームは0。ゼロ長素材のSMFはテンポ・拍子・終端をtick 0に持ち、音符は0件。S2のStageでは、0〜6144 ticksの48 kHz範囲WAV 384,000フレームが直前のReleaseとR7の基準に全バイト一致し、文書SMFを読み直して終端18432 ticks、2音と1コントローラーを確認した。[ゼロ長のcallback](../../local/evidence/ui-fidelity/UIF-03-57/zero-playback.json) · [ゼロ長のSMF](../../local/evidence/ui-fidelity/UIF-03-57/zero.mid) · [S2の範囲WAV](../../local/evidence/ui-fidelity/UIF-03-57/s2-after.wav) · [SMF検査](../../local/evidence/ui-fidelity/UIF-03-57/smf-check.log)

図8・9・11のゼロ確定と再読込を修正して受入。Macのタイトルバー、ルーラー左側の `Measure` 表示と罫線は外観差として残る。Release CTest 144件、core ASan／UBSan 143件、候補ZIPの整合性と収録実行ファイルの一致を確認した。Windowsでの再試験と音響録音・聴取は未実施。正の長さへ戻した後の表示と保存は次のケースで扱う。[Release CTest](../../local/evidence/ui-fidelity/UIF-03-57/ctest-release.log) · [ASan／UBSan](../../local/evidence/ui-fidelity/UIF-03-57/ctest-core-asan.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-03-57/release.sha256)
