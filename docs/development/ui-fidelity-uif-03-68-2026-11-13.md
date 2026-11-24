# UIF-03-68 Clocktime Lengthの表示用値と再読込

## 原版と比較条件

原版の対照FはClocktime 3.250秒でLengthダイアログまで開いた。横ズームを1回縮小しても小節目盛りとTimeSig値は空で（図41）、Projectを閉じる途中に `ntdll.dll` の例外で終了した。対照HはFと同じ `segh` に対し、`sgdl/segd` のオフセット16の倍精度値を正の無限大から0.03125に戻し、識別用GUIDも変更した。Treeから開いた子窓が白い状態で（図42）、`SegmentDesigner.ocx` の例外で終了した。原版ファイルとエラーログはcheckoutにないため、本文と図を根拠にした。[原版のLengthと対照F・H](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#再読込の比較と異常終了) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-68/original.sha256)

MacではUIF-03-58の3.250秒の保存済みProjectに、リポジトリ内の原版サンプルから取得した `LIST sgdl` を追加した。2つの合成SGPは `segd` の8バイトだけが異なり、音楽長4992 ticks、参照時間長32500000（100 ns単位）、Start 0、Repeat 0、TimeSig 4/4のみは同じ。原版F・Hのファイル全体に相当する検証は未実施。ReleaseはUIF-03-66と同じ実行ファイルを使った。[対照の作成コード](../../local/evidence/ui-fidelity/UIF-03-68/prepare.py) · [原版のチャンクを採取したサンプル](../../legacy/windows/Q1DlsOracle/Song.sgp) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-03-68/release.sha256)

## 再読込、ズーム、保存

1280×828 ptの本体で正の無限大、900×828 ptで0.03125の対照を開いた。どちらもProject TreeとSegment子窓が表示され、LengthダイアログでClocktime 0分3秒250ミリ秒と参考2 Measuresを確認した。横ズーム縮小1回で小節番号1・2と `4/4` を表示したまま範囲が縮まり、Macの表示設定に倍率0.3を記録した。0.03125の対照を別プロセスで開くと縮小後の目盛りを復元した。子窓を閉じ、Treeのファイル行から開き直すとAdd New Tracksが表示され、Cancel後にTimelineを確認できた。[原版の図41・42との比較](../../local/evidence/ui-fidelity/UIF-03-68/reopen-comparison.png) · [Lengthダイアログ](../../local/evidence/ui-fidelity/UIF-03-68/finite-reopen-length.jpg) · [画面操作の記録](../../local/evidence/ui-fidelity/UIF-03-68/accessibility.json) · [Treeの操作記録](../../local/evidence/ui-fidelity/UIF-03-68/tree-accessibility.json)

Lengthの無変更OKとSave Project、別プロセスの再保存を含め、各PROとSGPは入力と全バイト一致した。Macは表示倍率をアプリ設定に保存し、原版の `segd` の値を画面表示に適用せず保持する。両対照ともClose ProjectでTreeが空になり、Quitで終了コード0を確認した。[再保存の照合](../../local/evidence/ui-fidelity/UIF-03-68/resave-check.log) · [Macの倍率の保存と復元](../../apps/desktop/src/Main.cpp:1408)

## 再演奏と受入

48 kHzのCore Audio callbackで両対照とも3.250秒、4992 ticksで自然終了した。TimeSigのみのため非無音フレームは0。Release CTest 144件が成功し、S2の範囲WAVと文書SMFはUIF-03-67と全バイト一致した。音響録音・聴取は未実施。[RIFF・表示設定・callbackの検査](../../local/evidence/ui-fidelity/UIF-03-68/verification.json) · [無限大のcallback](../../local/evidence/ui-fidelity/UIF-03-68/infinity-callback.json) · [有限値のcallback](../../local/evidence/ui-fidelity/UIF-03-68/finite-callback.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-68/ctest-release.log) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-03-68/s2.sha256)

合成対照の読込・ズーム・保存・通常終了を現行実装で受入。有限の倍率で編集可能なTimelineを表示する扱いを維持する。原版F・Hの異常終了の原因は未特定。次は図43・44のProject閉鎖と待機画面を照合する。
