# UIF-08-31　Farm Demoで背景なしのEndを照合する

原版の図05を目視し、Farm Demo実機資料は累計29/39点。停止中に配布版FarmMusicのEndを呼ぶと、修正前はBGNightのEnding全体が7.200秒再生された。DirectX SDKの条件に合わせてこの起動を修正し、両幅で停止状態と選択の保持を確認した。原版で記録された小さな音の再現は保留。[照合結果](../../local/evidence/ui-fidelity/UIF-08-31/verification.json)

## 原版とSDK

O。図05は464×285 pxの専用窓で、背景を始める前のEnd操作後にポインターがEndにある。本文ではクリック前が無音で、クリック後の約2.15秒の区間に小さな音があった。左右を平均したRMSは0.00150、ピークは0.0140。この区間以降の停止サンプルと音の内訳は記録から特定できず、元のWindows WAVは今回の作業環境にない。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とバイト一致した。[図05](../../legacy/windows/docs/analysis/original-gui/figures/farm-05-end-idle.jpg) · [原版の観測](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#end-と停止後の音) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-08-31/reference/windows-reference.sha256)

D・I・L。配布版の呼び出しは `BGNight.Play(PlayEnd+AtMarker+NoCutOff)`、続けて `BGNight.stop(AtImmediate)`。DirectX SDKの `AutoTransition` では、演奏中のSegmentが存在しないか、演奏中のSegmentにStyle Trackがない場合はEndを使えない。修正前のMacは演奏元がないときに移行先BGNightのStyleを使い、12小節のEndingを合成していた。修正後は、演奏元からEndingを作れない場合に通常の移行先を使い、その移行先が同じルーチン内でStopの対象になった場合はオーディオ側へ発行する前に取り消す。発行前の取消しはMac側の処理であり、原版で記録された小さな音の由来を示す証拠はない。[DirectX SDKのAutoTransition](https://documentation.help/DirectMusic/idirectmusiccomposer8autotransition.htm) · [配布SDK HelpのSegment.Play](../../local/evidence/ui-fidelity/UIF-08-31/reference/segment.play.htm) · [Scriptの再生準備](../../apps/desktop/src/playback/ScriptTrackPlayback.cpp)

## 両幅の表示とPCM

L・D。修正前の1280 ptでは無音から `BGNight Ending` が始まり、Primaryは7.200秒で自然終了、左右のどちらかが非ゼロの最初と最後の標本の間隔は8.431秒だった。起動点から2.15秒のステレオPCMを正規化して左右平均すると、RMSは0.06089、ピークは0.37769。原版と同じ長さの区間を測った値であり、開始時刻・録音経路・素材の発音は直接比較できていない。このPCMはDawnから作った前ケースのEndingとも異なる。[修正前のWAV](../../local/evidence/ui-fidelity/UIF-08-31/baseline/wide-idle-end.wav) · [修正前の演奏中](../../local/evidence/ui-fidelity/UIF-08-31/baseline/wide-playing.jpg) · [独立PCM照合](../../local/evidence/ui-fidelity/UIF-08-31/verify.py)

L。修正後は1280／900 ptの別プロセスで配布Projectを開き、Primary停止中にEndを各1回呼んだ。履歴は `Play BGNight (cancelled by Stop)` と `Stop BGNight` を各1件記録した。直後から9秒以上、`No primary` と `dmEnding` の選択が続いた。診断の起動回数と起動トークンは0のままで、48 kHz／16-bitステレオWAVは11.947／11.851秒の全標本が左右ともゼロだった。両プロセスは通常終了し、各21入力ファイルのSHA-256と更新時刻を保持した。[1280 ptの実行直後](../../local/evidence/ui-fidelity/UIF-08-31/wide-after-end.jpg) · [900 ptの停止表示](../../local/evidence/ui-fidelity/UIF-08-31/narrow-stopped.jpg) · [900 ptの実行履歴](../../local/evidence/ui-fidelity/UIF-08-31/narrow-messages.txt) · [1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-31/wide-idle-end.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-31/narrow-idle-end.wav)

Debug／ReleaseのCTestは各147件成功。回帰では、停止中に移行先のEndingを使わず、同一ルーチン内のStopで移行先を取り消すこと、演奏中のSegmentにStyleがなければ移行元が演奏を続けることを確認した。演奏中のStyleから作るEndingは、移行先を取り消す場合と続けて移行先を再生する場合の両方を照合した。全長Endingの誤起動の修正を受け入れ、原版の小音・専用窓の表示・Windows PCMとの直接比較・スピーカー出力の録音と聴取は保留。次はNight中のEndと自然停止を照合する。[回帰試験](../../tests/segment_ref_tests.cpp) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-31/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-31/ctest-release.log)
