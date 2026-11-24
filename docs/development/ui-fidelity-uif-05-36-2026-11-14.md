# UIF-05-36 Wave文書のループ端ドラッグとUndo

## 原版の観測

O。Wave文書をZoom 1:64で開き、LengthのLockを解除して緑線を左へ、青線を右へドラッグした。解放直後の線上にはそれぞれの色の左右両矢印が出た。波形面でCtrl+Zを1回押すと青線だけが元の位置へ戻り、緑線の位置は保持された。押下を保持した途中のカーソルは撮影されていない。[始点を移動](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-37-wave-loop-start-drag.jpg) · [終点を移動](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-38-wave-loop-end-drag.jpg) · [終点だけUndo](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-39-undo-wave-end.jpg)

## macOS Release版との照合

L。Wave文書の緑線・青線をヒット対象にし、各端の色の左右両矢印を設定した。ドラッグ中は仮の範囲を波形と開いているWave Propertiesへ送り、解放で `Modify Loop` を一回確定する。Escは仮の範囲を破棄する。Wave PropertiesのLoop行にLengthのLockを追加し、オンでは両端を同じ量だけ移動させる。波形の選択とループ操作は独立しており、この試験ではSelectionの0／0／1を保持した。[Wave端点の処理](../../apps/desktop/src/editors/WaveEditor.cpp#L86) · [WaveのLockと入力](../../apps/desktop/src/editors/ProducerProperties.cpp#L2313)

L。UIF-05-35と同じ配布PCM由来のSfxCowを読み、1280／900 ptの最大化した子窓で試験した。画面は2,560×1,656／1,800×1,656 px。両幅ともZoom 1:64、Length Lockオフ。Snap To Zeroオンの1280 pt試行では始点が17,593になり、隣接PCMの−197から117への符号変化を確認した。数値比較にはSnapオフを使い、両幅で次の値と線の位置を確認した。

| 操作 | Start | End | Length |
| --- | ---: | ---: | ---: |
| 初期値 | 22,008 | 33,010 | 11,003 |
| 緑線を左へドラッグ | 17,600 | 33,010 | 15,411 |
| 青線を右へドラッグ | 17,600 | 36,543 | 18,944 |
| 波形面でUndo一回 | 17,600 | 33,010 | 15,411 |

1280 ptはCommand+Z、900 ptはCtrl+Zを使った。両幅とも緑線のx座標は始点移動後に920 px、青線は移動前1,400 px、移動後1,512 px、Undo後1,400 pxだった。解放直後のアクセシビリティ状態で各端のリサイズを確認した。Computer Useの画像には操作ツールのポインターが写るため、左右矢印そのものとマウス保持中の表示は画像で未検証。浮動シートは各操作の後に開き直して確定値を確認した。[1280 ptの線の推移](../../local/evidence/ui-fidelity/UIF-05-36/main-loop-comparison.png) · [900 ptの線の推移](../../local/evidence/ui-fidelity/UIF-05-36/narrow-loop-comparison.png) · [操作と確定値](../../local/evidence/ui-fidelity/UIF-05-36/ax.json)

L。900 ptではLockオンで緑線を右へ移し、範囲が19,648〜35,058に移ってLength 15,411を維持し、Undoで17,600〜33,010へ戻ることも確認した。未保存のまま閉じ、WVP・SGP・PROが両幅で開始時と全バイト一致した。試験用の別バンドルには入力先の区別用に別のBundle IDを設定し、実行ファイルのSHA-256はReleaseと一致した。Release CTest 145件成功。[900 ptのLock](../../local/evidence/ui-fidelity/UIF-05-36/narrow-locked.jpg) · [独立照合](../../local/evidence/ui-fidelity/UIF-05-36/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-36/ctest-release.log)

端点のドラッグ、範囲表示、終点だけのUndo、未保存時のファイル保持を修正して受入。Selection側のLock、保存時の履歴と参照先への反映、再生音の差は後続で照合する。
