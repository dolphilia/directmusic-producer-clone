# UIF-05-65 SfxCowのLoopと1サンプル単位の終端編集

## 原版の観測

O。第3小節のSfxCowでLoopをオンにすると、Start・End・Lengthの各欄とLengthの鍵が有効になり、Samplesは0／63,867／63,868。Endの下矢印を1回押すと、Samplesは0／63,866／63,867になり、音楽時刻のStart `3:1:1:0`、End `3:4:1:-79`、Length `0:3:0:-79` は維持された。原版を再起動した後にも同じ範囲を確認できる。3枚を個別に目視した。[Loopオン](../../legacy/windows/docs/analysis/original-gui/figures/wave-34-loop-enabled.jpg) · [Endを1サンプル短縮](../../legacy/windows/docs/analysis/original-gui/figures/wave-35-loop-end-step.jpg) · [原版の再起動後](../../legacy/windows/docs/analysis/original-gui/figures/wave-82-reopen-cow-loop.jpg) · [原版の保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#保存と-producer-の再起動)

## macOS Release版の変更と照合

L。変更前はSamplesの直接入力ができた。上下ボタンはなく、Music TimeのEndは `3:4:1:-80` だった。浮動LoopタブにSamplesの上下ボタン、区切り線、Lengthの鍵を配置した。Music Timeでは各時刻欄にも上下ボタンを表示する。Loopがオフのときは時刻欄、Samples欄、鍵を無効にする。Lengthの鍵をオンにすると、Lengthの時刻欄とSamples欄が無効になる。Samplesの上下ボタンは1クリックにつき1サンプルを文書履歴へ記録する。[変更前](../../local/evidence/ui-fidelity/UIF-05-65/before-on.jpg) · [1280 ptの変更前後の値](../../local/evidence/ui-fidelity/UIF-05-65/wide-comparison.jpg) · [900 ptの鍵と再読込](../../local/evidence/ui-fidelity/UIF-05-65/narrow-comparison.jpg)

I。Music TimeのEndとLengthは、範囲が収まる最初のtickを表示する。Endのサンプル値は末尾を含むため、次のサンプル境界を時刻へ換算する。複数のサンプル値が同じtickを表示する場合も、Samplesと保存値には編集したフレーム番号を保持する。原版の別拍子・別テンポでの丸めは今後の照合に引き継ぐ。[時刻とSamplesの変換](../../apps/desktop/src/editors/WaveEditor.cpp)

L。1280／900 ptでLoopオフからオン、Endの下矢印1回、時刻とSamplesの変化を照合した。1280 ptではUndoでEnd 63,867に戻り、Redo後に保存した。900 ptでは新しいプロセスでLoopオンとEnd 63,866を復元。Wave項目全体の長さは63,882サンプル。両幅のSGPは全バイト一致し、`waih` と `wvcu` の範囲は0〜63,866。項目の開始時刻6,144 tick、長さ2,225 tick、参照、既存の依存20文書のバイト列を保持した。[保存値と画面の独立検査](../../local/evidence/ui-fidelity/UIF-05-65/verification.json) · [再読込後のWaveタブ](../../local/evidence/ui-fidelity/UIF-05-65/reopen-wave.jpg)

L。別起動したSegment1は48 kHzのCore AudioコールバックでWave PCMを69,531フレーム読み出した。既存の音楽時刻テストに8サンプルの音源を加え、保存・再読込後に終端を1サンプル短くした版が、配置の開始と終了を維持したまま1サンプル早く折り返すことをオフラインで確認した。Release CTestは145件成功。音響録音・聴取は未実施。[Core Audio診断](../../local/evidence/ui-fidelity/UIF-05-65/reopen-monitor.json) · [折り返しのテスト](../../tests/wave_playback_tests.cpp) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-65/ctest-release.log)

Loopの有効化、1サンプル単位の操作、音楽時刻、保存と再読込を修正して受入。Macの浮動ウィンドウは既存の高さを使う。原版の操作直後に見える入力欄の反転選択は保留。Macで作成したSegmentのWindows原版での再読込は未確認。
