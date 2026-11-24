# UIF-03-60 2小節へ短縮したときのStart atの表示と保存値

## 原版と比較条件

原版の図17では、4小節の最終TickにStartを置いて2小節へ短縮すると、表示は `2:4:4:191` になる。本文の保存解析では音楽長6144 ticks・Start 12287 ticks。図18の別Projectでも表示は同じで、図19でTickの下向きスピンを押すと `2:4:4:190`、保存Startは12286 ticks。図36の対照は保存Startを6143 ticksに修正してあり、開いたときの表示は同じ `2:4:4:191`。Mac側はUIF-03-59の4/4・1拍4分割、TimeSigのみ、120 BPM、Repeat 0の保存済みProjectを複製した。[原版のStart Time](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#start-time) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-60/original.sha256)

## 修正とGUI照合

変更前は終端を越えるStartがあるとLengthのOKが無効になった。小節指定のSegmentを小節指定で短縮する際は、保存済みのStartを保持したままLengthを更新する。Propertiesでは現在の小節範囲で表示し、終端外に残ったStartに対するTickの下向きスピンは保存値を1減らす。終端外の値をさらに増やす操作は受け付けない。Loop端点の検証とClocktime短縮時の検証は従来どおり適用する。[変更前](../../local/evidence/ui-fidelity/UIF-03-60/before-shortening.jpg) · [LengthとStartの保存処理](../../modules/formats/src/segment_edit.cpp) · [Propertiesの表示と編集](../../apps/desktop/src/editors/ProducerProperties.cpp)

1280 ptと900 ptのReleaseで2小節・`0:04:000` を選んだ。通常幅はOKで確定し、Undoで `4 Bars` と `4:4:4:191`、Redoで `2 Bars` と `2:4:4:191` に戻った。狭幅ではEscで4小節に戻した後、入力し直してReturnで確定した。別起動で `2:4:4:191` が表示され、無変更再保存したPROとSGPのハッシュは一致した。別コピーで上向きスピン後も191を保持し、下向きスピン後は190になった。範囲内Start 6143 ticksの対照も `2:4:4:191` を表示した。[図17〜19・36との比較](../../local/evidence/ui-fidelity/UIF-03-60/start-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-60/accessibility.json)

## 保存、再生、受入

独立したRIFF照合で、短縮後の両幅のSGPは全バイト一致し、短縮前から変わったのは音楽長12288→6144 ticksだけだった。Tickを下げたコピーは保存Start 12287→12286 ticksだけが変わった。対照は音楽長6144 ticks、Start 6143 ticks。TimeSigを含む残りの保存データは同じだった。[独立検査](../../local/evidence/ui-fidelity/UIF-03-60/verification.json)

原版のこの2対照の演奏結果は未観測。Mac側では保存Startが終端外なら再生用の位置を終端に収める。別起動のPlay From Startでは、終端外の対照はElapsed 0・Offset 4.000秒で停止し、範囲内の対照は48 kHzで残り31フレームを経過して自然終了した。短縮文書のSMF終端は6144 ticks。S2のStageの範囲WAVはR7の基準と全バイト一致し、文書SMFはUIF-03-57の基準と全バイト一致した。[終端外のcallback](../../local/evidence/ui-fidelity/UIF-03-60/reopen-callback.json) · [範囲内のcallback](../../local/evidence/ui-fidelity/UIF-03-60/control-callback.json) · [S2の範囲WAV](../../local/evidence/ui-fidelity/UIF-03-60/s2.wav) · [SMF検査](../../local/evidence/ui-fidelity/UIF-03-60/smf-check.log)

図17〜19・36のStart at表示と保存操作を修正して受入。図18・36の原版ではTimelineの目盛りとTimeSig値が空で、Macでは小節番号と `4/4` を表示する。浮動Propertiesのタイトルバー、下段、フォーカス色にも差がある。Release CTest 144件、core ASan／UBSan 143件、候補ZIPの整合性と実行ファイルの一致を確認した。Windowsでの再試験と音響録音・聴取は未実施。[Release CTest](../../local/evidence/ui-fidelity/UIF-03-60/ctest-release.log) · [ASan／UBSan](../../local/evidence/ui-fidelity/UIF-03-60/ctest-core-asan.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-03-60/release.sha256)
