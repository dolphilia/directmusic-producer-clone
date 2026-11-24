# UIF-03-45 6/8・1拍3分割でのStart atの入力上限

## 原版と比較条件

図1・2は6/8・4小節、空のMarker、Start at `1:1:1:0`。図3のBeat欄には編集中の9が写っており、本文は99を入力したと記録している。図4〜6でBeat・Grid・Tickが順に6・3・127へ補正され、図7ではBar 99を確定した後の `4:6:3:127` が表示される。最終Tickで上向きスピンを押しても127。本文の保存Startは9215 ticks、音楽長9216 ticks。原版SGP `26-fixed-max-start-Segment1.sgp` の実体は手元のcheckoutにない。[観測本文と図1〜7](../../legacy/windows/docs/analysis/original-gui/seg-10-meter-clock.md#start-at-の上限と拍子変更) · [図7](../../legacy/windows/docs/analysis/original-gui/figures/seg-meter-clock-07-fixed-start-max.jpg)

UIF-03-30のTimeSigと空のMarkerだけを持つ合成Segmentを複製し、6/8・1拍3分割・9216 ticksにした。120 BPM相当の既定テンポ、Repeat 0、Track Group 1、Start 0。今回のProjectには比較対象のSegment1を入れた。macOS 15.6.1のRelease、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、96 pt／4/4小節相当の倍率で比較した。[素材生成](../../local/evidence/ui-fidelity/UIF-03-45/prepare.py) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-45/original.sha256) · [Timelineの比較（上が原版）](../../local/evidence/ui-fidelity/UIF-03-45/timeline-comparison.png)

## 修正とGUI照合

修正前はBeat 99の確定で `Invalid musical position` が出て、Beat 1に戻った。Start atの確定時にBar、Beat、Grid、Tickの順で、Segment終端と選んだ位置の拍子から求めた範囲に収めるようにした。グリッド境界は既存のMeterMapで求める。入力欄を16 pt高、各スピンを16×8 ptにし、細い枠と角形のスピンで原版の配置に寄せた。[修正前](../../local/evidence/ui-fidelity/UIF-03-45/baseline-beat-tab.jpg) · [実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [Start Timeの比較（左が原版）](../../local/evidence/ui-fidelity/UIF-03-45/start-comparison.png)

Treeの論理行を選んでF11でSegment Propertiesを開いた。両幅でBeat 99、Grid 99、Tick 999、Bar 99を入力し、各欄からTabで離れた。表示は `1:6:1:0` → `1:6:3:0` → `1:6:3:127` → `4:6:3:127`。最後のTickで上向きスピンを押し、狭幅ではUpキーも押して127を確認した。未確定のTick 999はEscで127に戻った。[Beat入力](../../local/evidence/ui-fidelity/UIF-03-45/main-beat-draft.jpg) · [Beat確定](../../local/evidence/ui-fidelity/UIF-03-45/main-beat.jpg) · [Grid確定](../../local/evidence/ui-fidelity/UIF-03-45/main-grid.jpg) · [Tick確定](../../local/evidence/ui-fidelity/UIF-03-45/main-tick.jpg) · [狭幅の最終値](../../local/evidence/ui-fidelity/UIF-03-45/narrow-spin.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-45/accessibility.json)

## 保存・別起動と受入

RIFF解析で、SGPの差分は `segh` のStart 0→9215 ticksだけと確認した。最後のBar変更をUndoすると `1:6:3:127` とStart 2303 ticks、Redoで9215 ticksに戻った。最初の保存、Redo、狭幅、別プロセスで再保存したSGPは全バイト一致。別起動ではLength 4 Barsと `4:6:3:127` を再表示した。[Undo](../../local/evidence/ui-fidelity/UIF-03-45/main-undo.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-03-45/reopen-start.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-45/verification.json)

別プロセスでPlay From Startを実行。48 kHzのCore Audio callbackで9216 ticksでの自然終了と、残り1 tickに相当する31フレームの経過を確認した。音符のない素材なので非ゼロフレームは0。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。[自然終了](../../local/evidence/ui-fidelity/UIF-03-45/reopen-ended.jpg) · [Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-45/max-start-callback.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-45/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-45/release-archive.sha256)

図1〜7の範囲外入力、上限スピン、保存・別起動を受入。Start Timeの寸法は画像を基に近似した。ウィンドウ枠、TimeSigのTrack Group表示、フォーカス色、Mac独自のInitial Tempo欄に外観差が残る。Windowsでの再試験と音響録音・聴取は未実施。次は図8〜13の混在拍子でBarを移したときの補正を照合する。
