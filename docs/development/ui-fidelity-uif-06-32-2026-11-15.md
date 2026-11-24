# UIF-06-32 リンク中のPartにVar Switch Pointを挿入する

## 原版の図と形式

O。図07〜09を個別に目視した。図07はL13の第4小節で開いた `Insert Switch Point` を示す。候補はEnter and Exit、Enter、Exit、Enter and Exit (Chord Trigger)、Enter (Chord Trigger)、Exit (Chord Trigger)の順。図08ではL11とL13の同じ位置に緑と赤が出て、Marker(s)のEnter・ExitとVariation 1がオン、両方のChord Changeがオフ。図09ではExit側だけを条件付きにし、Variation 2も選ぶと斜線と暗い縁が加わる。3図と本文のSHA-256はコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#リンク中の-var-switch-point-と表示する-variation) · [図07](../../legacy/windows/docs/analysis/original-gui/figures/patcc-07-switch-types.jpg) · [図08](../../legacy/windows/docs/analysis/original-gui/figures/patcc-08-shared-marker.jpg) · [図09](../../legacy/windows/docs/analysis/original-gui/figures/patcc-09-marker-mask-trigger.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-32/reference.sha256)

D。Windows SDKの `DMUS_IO_STYLEMARKER` と取得済み原版DLLから、`mrkr` は4バイトのレコード幅に続く10バイトの配列で、Grid・Variation mask・Flagsを記録すると確認した。DLLの書出しはEnterを1、Exitを2、Chord Triggerを含む場合は5／6として別レコードにする。Partにマーカーがある場合、`prth` のオフセット156にあるフラグのビット0を立てる。同梱Helpの緑／赤、複数Variationの斜線、Chord Changeの三辺の縁を描画に使った。原版撮影時の凍結入力実物は取得できず、UIF-06-31で保存したSSBirdの両幅のコピーを使った。[DLLとSDKの該当箇所](../../local/evidence/ui-fidelity/UIF-06-32/native-marker-fields.txt) · [同梱Helpの描画](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/variationswitchpoints.htm) · [同梱Helpの設定](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/variationswitchpointproperties.htm) · [試験入力の来歴](ui-fidelity-uif-06-31-2026-11-15.md)

## macOS Release版の照合

L。変更前のVar Switch Point行には挿入入口がなかった。1280／900 ptでL13の第4小節を右クリックし、サブメニューの6種類と順序を確認した。Escで閉じた後、1280 ptでは再度のメニューからEnter and Exitを確定し、900 ptでは行を選んでOption+Returnで挿入した。両幅でL11とL13の同じ列に緑と赤の点が出て、ステータス欄は `Switch Pt 00:01.800`。Marker(s)はEnter・ExitとVariation 1がオン、両方のChord ChangeとVariation 2がオフになった。[変更前](../../local/evidence/ui-fidelity/UIF-06-32/baseline-menu.jpg) · [1280 ptの6種類](../../local/evidence/ui-fidelity/UIF-06-32/wide-six-types.jpg) · [900 ptの6種類](../../local/evidence/ui-fidelity/UIF-06-32/narrow-six-types.jpg) · [両参照の挿入直後](../../local/evidence/ui-fidelity/UIF-06-32/wide-initial-mirrored.jpg) · [挿入直後の設定](../../local/evidence/ui-fidelity/UIF-06-32/narrow-initial-properties.jpg)

L。F11からExit側だけの `Trigger only with Chord Change` とVariation 2をオンにした。両幅でL11とL13に斜線とExitの暗い縁が出ることを目視し、撮影画像の同一列でも確認した。1280 ptで設定のUndoを2回行うと挿入直後のSGPと一致し、挿入自体をUndoすると入力SGPと全バイト一致した。Redoを3回行い、保存した両幅のSGPは全バイト一致。別プロセスで両参照の表示を確認し、Variation 1・2を表示するL11からF11で両マスクとExit側の条件を読み直した。[1280 ptの設定後](../../local/evidence/ui-fidelity/UIF-06-32/wide-final-mirrored.jpg) · [900 ptの設定後](../../local/evidence/ui-fidelity/UIF-06-32/narrow-final-properties.jpg) · [挿入のUndo](../../local/evidence/ui-fidelity/UIF-06-32/wide-undo-insertion.jpg) · [1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-32/wide-reopened-l11-properties.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-32/narrow-reopened-l11-properties.jpg)

D・L。挿入はGrid index 12（2,304 tick）に表示上1点。共有Partのネイティブデータは、挿入直後がEnter／ExitのFlags `1/2` とマスク `1/1`、確定後がFlags `1/6` とマスク `3/3`。入力との差は32バイトの `mrkr` チャンク、該当Partのフラグ1ビットと親チャンクの長さ欄。231曲線、27ノート、参照11・12・13、L11とL13の共有GUID、空の12、他20ファイルを保持した。PROの差はSSBirdの更新情報。Release CTestは145件成功。[保存処理](../../modules/formats/src/style.cpp#L972) · [バイトと画面の照合](../../local/evidence/ui-fidelity/UIF-06-32/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-32/ctest-final.log)

## 受入と残項目

図07〜09の挿入、取消し、共有表示、Marker(s)、保存と別起動を受入。48 kHzのCore Audio callbackの待機を確認し、範囲WAVは入力と全バイト一致した。マーカーによるVariationの切替と既存Pattern CCの送出は再生処理への接続が残る。Mark／Unmarkとクリップボード等のメニュー項目は無効。原版での保存版の読込みと実音は未照合。次は図10〜12で共有曲線と表示するVariationの切替を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
