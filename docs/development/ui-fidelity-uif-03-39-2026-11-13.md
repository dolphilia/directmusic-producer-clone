# UIF-03-39 3音を本体に収めた後で前後の格子を解除

## 原版と比較条件

原版はB4・C5・B4の実開始が0・2112・9984 ticksの状態で、Segment LengthのExtension barsを0、Display pick-up barをオフにして確定した。図35から図36にかけて、幅96 pxのピックアップが消えて第1小節が鍵盤の右端に揃い、第4小節の後ろは白くなる。B4の赤い選択、白い領域の赤いカーソル、Note `00:06.500`、Offset `00:00:08.562`、PropertiesのLength `0:08:000` は残る。Windowsの観測本文と図を使用した。本文が参照する `171-extras-removed-Segment1.sgp` の実体は手元のcheckoutにない。[原版の観測本文](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#ピックアップと追加小節での編集) · [図35](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-35-move-extension.jpg) · [図36](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-36-extras-removed.jpg)

UIF-03-38の保存を複製した。macOS 15.6.1のRelease、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、96 pt／小節、Snap Grid、停止中で比較した。格子解除を単独で試すため、旧追加範囲のグリッドをクリックし、Shiftを押しながら本体のB4を選んだ。この操作でカーソルは8.500秒、選択音は6.500秒になった。[比較条件](../../local/evidence/ui-fidelity/UIF-03-39/prepare.py) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-39/original.sha256)

## GUIと保存の照合

TreeでSegment1を選び、F11からLengthを開いた。Clocktime 8秒・4小節、追加1・ピックアップオンを確認し、Extension barsの下矢印を1回押してチェックを外した。1280 ptではOK、900 ptでは一度Escで取り消して元の1・オンを確認し、再入力してReturnで確定した。どちらも警告を挟まずSegment Propertiesに戻り、Lengthは `0:08:000`。Lengthの再表示は0・オフだった。[確定前の入力](../../local/evidence/ui-fidelity/UIF-03-39/main-length-draft.jpg) · [Esc後の再表示](../../local/evidence/ui-fidelity/UIF-03-39/narrow-restored.jpg) · [確定後の再表示](../../local/evidence/ui-fidelity/UIF-03-39/main-length-reopened.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-39/accessibility.json)

通常幅と狭幅で、ピックアップが消えると第1小節が192実ピクセル左の鍵盤端に揃い、右の格子は第4小節の末尾で終わった。本体は4小節とも96 pt。3音は小節と鍵盤上の位置を保ち、確定直後の末尾B4は赤、他の2音は青。赤いカーソルは本体の外に残り、NoteとOffsetも操作前後で一致した。[確定前](../../local/evidence/ui-fidelity/UIF-03-39/main-before.jpg) · [確定後](../../local/evidence/ui-fidelity/UIF-03-39/main-after.jpg) · [狭幅](../../local/evidence/ui-fidelity/UIF-03-39/narrow-after.jpg) · [原版とMacの格子比較（上が原版）](../../local/evidence/ui-fidelity/UIF-03-39/grid-comparison.png)

Undoで前後の格子が戻り、保存したSGPは入力と全バイト一致した。Redo、狭幅の確定、別プロセスで開いて無変更のOK後に再保存したSGPも互いに全バイト一致した。MacのSGPから追加範囲の `qExB` が消え、残る11個のRIFF末端チャンクはすべて一致。音楽長12288 ticks、参照時間長80000000（100 ns単位）、4/4・4分割、Repeat 0、Start 0、Loop End 12288と、全3音のレコードを確認した。Projectの参照名・IDは一致し、参照のサイズと更新時刻が保存に伴って更新された。[Undo](../../local/evidence/ui-fidelity/UIF-03-39/main-undo.jpg) · [Redo](../../local/evidence/ui-fidelity/UIF-03-39/main-redo.jpg) · [別起動の画面](../../local/evidence/ui-fidelity/UIF-03-39/reopen-grid.jpg) · [別起動のLength](../../local/evidence/ui-fidelity/UIF-03-39/reopen-length.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-39/verification.json)

## 再演奏と受入

別プロセスでPlay From Startを実行。48 kHzのCore Audio callbackで20061非ゼロフレーム、12288 ticks・8.000秒での自然終了と終了後のピーク0を確認した。SMFと本体範囲の48 kHz・384000フレームのWAVは、解除前の対照とそれぞれ全バイト一致した。Releaseビルド、CTest 144件、候補ZIPの整合性検査と収録実行ファイルの一致を確認した。[自然終了](../../local/evidence/ui-fidelity/UIF-03-39/reopen-ended.jpg) · [Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-39/callback.json) · [SMF](../../local/evidence/ui-fidelity/UIF-03-39/removed.mid) · [範囲WAV](../../local/evidence/ui-fidelity/UIF-03-39/removed-body.wav) · [CTest](../../local/evidence/ui-fidelity/UIF-03-39/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-39/release-archive.sha256)

格子の解除、3音と本体長の保持、取消し、Undo／Redo、保存と別起動を既存実装で受入。今回のOffsetは、原版の8.562秒に対し、比較用のグリッドクリックで設定した8.500秒。別起動直後はMacの既存のカーソル復元で本体終端の8.000秒になる。ステータスの配置、ピアノロールの行高、ウィンドウ枠には外観差が残る。Windowsでの再試験、音響録音・聴取は未照合。図27の自然終了時刻の原版比較はTransport側に残し、次は図37〜39の第2 Partだけに追加範囲があるときのLengthを扱う。
