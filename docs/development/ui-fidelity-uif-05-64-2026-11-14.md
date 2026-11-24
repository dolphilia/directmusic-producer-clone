# UIF-05-64 SfxCowの割当とStartのBar移動

## 原版の観測

O。未割当の項目でWave欄から「FarmGameProject: SfxCow」を選ぶと、項目名と赤い波形が即時に現れる。Startは `2:1:1:0`、Endとその下のSourceは `2:4:1:-79`、Lengthとその下のSourceは `0:3:0:-79`。Samples列は配置が63,882、元の音声が63,868。StartのBarの上矢印を1回押すと、波形とStartが第3小節に移り、EndとSourceも `3:4:1:-79` に進む。Lengthは63,882サンプルを保つ。原版の2枚を個別に目視し、前後の操作を本文で確認した。[SfxCow割当](../../legacy/windows/docs/analysis/original-gui/figures/wave-31-assign-cow.jpg) · [第3小節に移動](../../legacy/windows/docs/analysis/original-gui/figures/wave-32-cow-start-move.jpg) · [操作順](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#新規-track-への挿入と時刻ループ編集)

D。配布版のSfxCow.wvpは44,100 Hz、16 bit、mono、63,868フレーム。4/4・120 BPM・768 PPQで音楽時刻へ量子化すると長さは2,225 tickとなり、配置のSamples列は63,882になる。原版で編集後に保存したSegmentのRIFFは今回の資料に含まれていない。[Wave文書の既存調査](../../legacy/windows/docs/analysis/wave-document-contract.md) · [独立検査](../../local/evidence/ui-fidelity/UIF-05-64/verification.json)

## macOS Release版の変更と照合

L。変更前は候補を選ぶと終端の数値が先に更新され、波形はApply Placementで確定するまでEmptyのままだった。浮動Propertiesの未割当Music Time項目は、候補を確定した時点で文書履歴に記録し、Timelineへ即時反映する。候補の一覧をEscで閉じるとEmptyを保つ。既存の参照を差し替える操作では、選択後にApply PlacementかRevert Placementで確定・取消しを行う。音楽時刻のWaveページは既存の上下ボタンをBar／Beat／Grid／Tickに使い、操作のたびに保存値とTimelineを更新する。Samples列と2行のSourceを表示し、配置長をTempo MapとPCMのサンプルレートから求める。[変更前のProperties](../../local/evidence/ui-fidelity/UIF-05-64/before-selected.jpg) · [Wave Editorの実装](../../apps/desktop/src/editors/WaveEditor.cpp)

L。前回の20小節のSegment1を試験用Projectへ複製した。1280／900 ptで、SfxCowの割当直後と上矢印1回後に、Start・End・Source・Samplesを照合した。1280 ptではUndoで波形が第2小節、Redoで第3小節へ戻ることを画像で確認した。900 ptでは候補をEscで閉じたときのEmpty、保存後の別プロセスでSfxCowと第3小節が復元されることを確認した。両幅の出力SGPは全バイト一致し、PChannel 1、3小節目の6,144 tick、長さ2,225 tick、Offset 0、参照GUIDがSfxCow.wvpと一致することを独立に確認した。両幅とも既存の20依存文書は全バイト一致。[1280 ptの割当](../../local/evidence/ui-fidelity/UIF-05-64/wide-assigned.jpg) · [1280 ptの移動](../../local/evidence/ui-fidelity/UIF-05-64/wide-comparison.jpg) · [Undo](../../local/evidence/ui-fidelity/UIF-05-64/wide-undo-timeline.jpg) · [900 ptの保存と復元](../../local/evidence/ui-fidelity/UIF-05-64/narrow-comparison.jpg)

L。別起動で保存版を再生し、48 kHzのCore AudioコールバックでWaveのPCM読み出し69,517フレームを確認。第2小節から第5小節の先頭までのWAVを書き出し、48 kHz・16 bit・ステレオ、288,000フレームを照合した。初めて非ゼロになるサンプルは出力の97,683番。第3小節までの96,000フレームと、元のPCMの先頭無音1,547フレームを48 kHzへ換算した位置に一致した。Release CTestは145件成功。音響録音・聴取は未実施。[Core Audioの診断](../../local/evidence/ui-fidelity/UIF-05-64/reopen-monitor.json) · [範囲WAV](../../local/evidence/ui-fidelity/UIF-05-64/narrow/UIF-05-64-moved.wav) · [独立検査](../../local/evidence/ui-fidelity/UIF-05-64/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-64/ctest-release.log)

原版の割当とBar移動を修正して受入。浮動ウィンドウの高さ・下寄せの位置、Apply Placement等のMacの操作は従来の形を使う。Windows原版で編集したSegmentの保存値とMacで作ったSegmentのWindowsでの再読込は未確認。Loopの有効化と終端の1サンプル変更はUIF-05-65で照合する。
