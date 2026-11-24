# UIF-04-20 停止中にTransition Optionsを開く

## 原版と比較条件

O。SEG-10の図1〜3を確認した。停止中でもTransportのTransitionを右クリックすると `Transition Options` が開く。左列にPerformance Boundary、Align Options、Cut Off、Timing、右列にTransition SegmentとTransition Patternがある。初期値は `Use Segment's Default` オン、`Transition at next marker` オフ、両Transition欄が `None`。Barlineのコンボ、Align Options、Cut Off、Timing、Patternの詳細操作は灰色。Customは100。下段にOKとCancelがある。原版のSGP実体はチェックアウトに含まれていない。[原版の素材と共通操作](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md#素材と共通操作) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-20/original.sha256)

L。4/4・120 BPM相当・Repeat 0で2文書を作成した。A-Primaryは8小節、Organ 1のPChannel 1にMIDI 50を0から13824 ticks（9秒）。C-Pickupは4小節、Piano 1のPChannel 3にMIDI 67／73／60を−960／−192／768 ticks、長さ96／96／191 ticksで置いた。図2の左右の格子に合わせ、Cのピックアップと追加小節を各1にした。1280×828 ptと900×828 ptで両文書を開き、楽器、ピックアップ2音と本体1音、Aの持続音を照合した。[素材の生成コード](../../local/evidence/ui-fidelity/UIF-04-20/prepare.cpp) · [保存値の独立検査](../../local/evidence/ui-fidelity/UIF-04-20/verification.json) · [原版とMacのピアノロール](../../local/evidence/ui-fidelity/UIF-04-20/segment-comparison.png)

## 実装と検証

L。修正前はSecondary Segment Toolbarに `Transition...` があり、停止中は無効。再生中はDestination・Start・Bridge・Invalidationを持つQueueダイアログが開いた。Transport Controlsの録音ボタンの後ろにTransitionのアイコンを配置し、右クリックで設定、左クリックで選択Segmentへの直接切替を呼ぶ。Queueは従来のメニューとSecondary Segment Toolbarの入口から利用できる。新しい設定ダイアログは既存のクラシック描画のチェックボックス、コンボ、グループ枠、ボタンを利用し、ラジオは役割・名称・選択・無効状態を公開する。[修正前の停止中](../../local/evidence/ui-fidelity/UIF-04-20/baseline-secondary.jpg) · [修正前のQueue](../../local/evidence/ui-fidelity/UIF-04-20/baseline-queue.jpg) · [原版とMacの設定画面](../../local/evidence/ui-fidelity/UIF-04-20/dialog-comparison.png)

通常幅と900 ptで停止中の右クリックから初期値と無効状態を確認した。通常幅では既定設定を外してBoundary・Cut Off・Timingが有効になることを確認し、Cancelで閉じた。900 ptではImmediateとAfter Prepare Timeを選んでEscで閉じ、開き直すとBarline・既定オンに戻った。C-Pickupに切り替えて開いた場合も同じ初期値で、停止中のOKで再生は始まらなかった。別起動で右クリックと、ボタンにフォーカスを置いたShift+F10で開けることを確認した。I。確定した選択は同一プロセス内のTransport設定として扱う。各試行でPRO・SGPは入力とバイト一致した。[900 ptの編集中](../../local/evidence/ui-fidelity/UIF-04-20/narrow-draft.jpg) · [Esc後に開き直した画面](../../local/evidence/ui-fidelity/UIF-04-20/narrow-restored.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-20/accessibility.json)

## 受入と残差

図1〜3の素材と停止中のダイアログを修正して受入。Release CTest 145件成功。別プロセスで既定の左クリックがC-Pickupの再生に切り替わることを確認した。切替境界、ピックアップの発音時刻、After Prepare Timeでの切替再生は後続の照合範囲。Transition PatternはNoneのみ。タイトルバー、グループ枠、無効な数値欄の濃さ、Transport列にあるMacの追加操作には外観差がある。音響録音・聴取と物理MIDIは未実施。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-20/ctest-release.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-04-20/release.sha256)
