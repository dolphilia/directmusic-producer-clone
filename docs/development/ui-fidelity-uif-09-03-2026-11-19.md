# UIF-09-03　S2のSequence・CC・Transport

UIF-09-03を受け入れた。UIF-09-01で固定した展開済みarm64 Releaseで、Stageの音符とExpressionを編集し、Undo／Redo、保存と別起動、PrimaryとSecondaryの個別停止を確認した。Loop Cueは有限ループを1回折り返して次の小節で停止。演奏WAVの3秒区間はR7と一致し、演奏SMFには後続のUIFで追加した折返し時のテンポが1件入った。Release CTestは147件成功した。[独立照合結果](../../local/evidence/ui-fidelity/UIF-09-03/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-09-03/ctest-release.log)

## 原版と比較用Project

O。SEG-05の図44はUndo後に元の2音が残る状態。SEG-08の図46は赤いExpressionの選択と青へ戻った音符。SEG-12の `loop-repeat-one-08` は折返し直後に進むElapsedと戻ったOffset、`loop-stop-barline-07` は小節境界で緑の再生ボタンに戻った状態。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。今回のMacでは同じ操作結果をR7の合成素材で照合した。[Undoの図](../../legacy/windows/docs/analysis/original-gui/figures/sel-44-undo-stable.jpg) · [CC選択の図](../../legacy/windows/docs/analysis/original-gui/figures/cc-46-curve-selection.jpg) · [折返し直後の図](../../legacy/windows/docs/analysis/original-gui/figures/loop-repeat-one-08.jpg) · [小節停止の図](../../legacy/windows/docs/analysis/original-gui/figures/loop-stop-barline-07.jpg) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-09-03/original.sha256)

L。R7の配布候補で用いた `Transport Study.pro` と参照を含む14ファイルを複製した。編集前のStageにはR7のUndo保存版を用いた。再生と範囲出力はStandard Stereoを指定してR7の比較出力と条件をそろえた。編集とStageの再開は1280 pt、Loop Cueの収録は900 pt。候補・元の14ファイル・編集完了後の作業コピー14ファイルのSHA-256を照合した。[R7の素材ハッシュ検査](../../local/evidence/ui-fidelity/UIF-09-03/r7-input-check.txt) · [編集前の一覧](../../local/evidence/ui-fidelity/UIF-09-03/input-before.sha256) · [保存後の一覧](../../local/evidence/ui-fidelity/UIF-09-03/input-saved.sha256)

## 音符とExpressionの保存

Stageを60 BPM・8/4のGridで開き、第2音のC♯4（MIDI 49）を選択した。F11で第2小節第7拍、Grid 1、Tick 48を確認。EditのQuantize to Snapで10,800から10,752 tickへ揃え、Undo後の保存ファイルは編集前と一致した。Redoで音符を戻し、Expressionの曲線を選んでF11の終点を48から64へ変更した。CCだけをUndoした保存ファイルはR7のQuantize後と全バイト一致し、Redo後は今回の編集確定版と全バイト一致した。[音符の修正前](../../local/evidence/ui-fidelity/UIF-09-03/note-before.jpg) · [Quantize後](../../local/evidence/ui-fidelity/UIF-09-03/note-quantized.jpg) · [Expressionの終点64](../../local/evidence/ui-fidelity/UIF-09-03/cc-edited.jpg)

RIFFを独立に読み、Sequenceの時刻1件と `curl` の終点1件を確認した。StageはR7の保存済み編集版と全バイト一致。PROはStageの参照にあるFILETIMEだけが変わり、残り12ファイルは編集前から一致した。通常終了後の別プロセスでは設定からProjectが戻り、TreeからStageを開くとGrid、Sequenceの音域、Expressionレーンの展開を復元した。音符と曲線を選び直してTick 0と終点64を照合した。[別起動のStage](../../local/evidence/ui-fidelity/UIF-09-03/replay-stage.jpg) · [別起動の音符](../../local/evidence/ui-fidelity/UIF-09-03/replay-note.jpg) · [別起動のExpression](../../local/evidence/ui-fidelity/UIF-09-03/replay-cc.jpg)

## 再演奏・境界・収録

PrimaryのStageを先頭から演奏し、Secondary第1枠でClock Bar HoldをBeat指定で予約した。385 tickでは枠が待機し、開始位置は768 tick。Ctrl＋クリックで枠だけを停止した後もStageは1,143から1,298 tickへ進んだ。SpaceでPrimaryを停止し、48 kHz／256 framesのCore AudioでDLS 103,040 frames、Wave 83,663 frames、停止後のpeak 0を観測した。[待機](../../local/evidence/ui-fidelity/UIF-09-03/secondary-requested.json) · [Beat開始](../../local/evidence/ui-fidelity/UIF-09-03/secondary-started.json) · [枠停止とPrimaryの継続](../../local/evidence/ui-fidelity/UIF-09-03/primary-continued.json) · [Primary停止](../../local/evidence/ui-fidelity/UIF-09-03/stage-primary-stopped.json)

900 ptでLoop Cueを開き、WAV収録を開始し、MIDIを演奏待機にして先頭から再生した。折返し前の観測はElapsed／Offset 1.173／1.173秒、直後は1.579／0.579秒。折返し後にBarで予約して経過3.000秒、Offset 2.000秒、3,072 tickで停止した。演奏WAVは先頭の無音を除いた144,000 framesがR7と一致した。左chの発音は24,000 frames間隔で6回、各6,000 frames。右chと停止後は無音だった。[画面](../../local/evidence/ui-fidelity/UIF-09-03/loop-finalized-screen.jpg) · [時系列](../../local/evidence/ui-fidelity/UIF-09-03/loop-series.jsonl) · [演奏WAV](../../local/evidence/ui-fidelity/UIF-09-03/output/S2%20Loop.wav)

Loop Cueの演奏SMFはキー60・61・62・61・62・63と各Note Off、終端4,608 tickを保持し、R7から増えたイベントは折返しに当たる2,304 tickの120 BPM（500,000 µs／四分音符）1件だった。これはUIF-06-54で導入した一定テンポの再送と一致する。別の収録では900 ptでStageを先頭から演奏し、16秒・12,288 tickでBar停止した。演奏SMFは8/4・60 BPM、MIDI 49のNote On 10,752 tick、Note Off 11,520 tick、CC11の値64を9,204 tickで記録した。終点近くの補間で同値が連続する場合に最初の値が出力される。保存した曲線の終端は9,216 tick。診断の収録・監視・Trigger・経路ドロップは0件だった。[LoopのSMF](../../local/evidence/ui-fidelity/UIF-09-03/output/S2%20Loop.mid) · [折返しのテンポを追加した記録](ui-fidelity-uif-06-54-2026-11-15.md) · [StageのSMF](../../local/evidence/ui-fidelity/UIF-09-03/output/S2%20Stage.mid) · [StageのBar停止](../../local/evidence/ui-fidelity/UIF-09-03/stage-capture-bar-stop.json)

保存済みProjectを開いた別プロセスでStageの0〜6,144 tickを出力し、R7のステレオ範囲WAVと全384,000 framesがバイト一致した。編集した音符とCCを含む0〜12,288 tickも2プロセスで書き出し、各768,000 framesが全バイト一致。先頭720,000 framesはR7の15秒範囲とPCMが一致した。音響録音・聴取、物理MIDI、原版の収録物とのバイト比較は未検証。[8秒の範囲WAV](../../local/evidence/ui-fidelity/UIF-09-03/output/stage-r7-range.wav) · [16秒の範囲WAV](../../local/evidence/ui-fidelity/UIF-09-03/output/stage-edited-range.wav) · [照合コード](../../local/evidence/ui-fidelity/UIF-09-03/verify.py)

次は同じ候補でUIF-09-04のS3 Band・DLS・Waveを照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-09-統合と引継ぎのケース)
