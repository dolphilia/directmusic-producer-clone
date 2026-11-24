# UIF-05-05 Band0のパン・音量マーカーを選択して移動する

## 原版の観測

O。DirectMusic Producer 5.3.0.900の2枚を目視した。格子中央付近のマーカー `1` を (753, 269) でクリックすると赤になり、一覧の第1行は淡い青地に白字。選択直後の右下には値が見えない。マーカーを (813, 221) へドラッグすると右上に移り、アプリケーションのステータスバー右端に `Pan R29 Vol 92` が出る。操作記録には初期値がR1／64だったことも記されている。[操作記録](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#パン音量と-organ-1) · [選択直後](../../legacy/windows/docs/analysis/original-gui/figures/timed-65-band-marker-selected.jpg) · [ドラッグ後](../../legacy/windows/docs/analysis/original-gui/figures/timed-66-band-pan-vol.jpg)

## macOS Release版の修正と照合

L。Band StudyとSegment1の同一バイトのコピーを3組用意し、macOS 15.6.1、Retina 2×、停止中、最大化したBand0で照合した。修正前はマーカーを選択すると行が淡い青地の黒字になり、値が格子直下に出た。原版と同じ差分のドラッグでR29／92に達し、UndoでR1／64に戻った。[修正前の選択](../../local/evidence/ui-fidelity/UIF-05-05/baseline-selected.jpg) · [修正前のドラッグ後](../../local/evidence/ui-fidelity/UIF-05-05/baseline-drag.jpg)

選択行を白字にし、Band0を表示している間は読み取り値をステータスバー右端に出すようにした。格子は300×236 pt。ドラッグ中はマーカーと表示値を更新し、マウスを離した座標でパン・音量を一度に確定する。クリックだけの場合と開始点に戻して離した場合は編集履歴を作らない。Band子窓を閉じると親のElapsedとOffsetの表示に戻る。[Bandエディター](../../apps/desktop/src/editors/BandEditor.cpp) · [ステータスバー](../../apps/desktop/src/Main.cpp)

1280／900 ptとも、クリック後の赤いマーカー、青地の白字、`Pan R1 Vol 64` を確認した。60 pt右、48 pt上のドラッグでマーカーが右上へ移り、右端が `Pan R29 Vol 92` になった。Editメニューの `Undo Band Pan / Volume` と、両幅でUndoによる初期位置とR1／64への復帰、Redoによる右上の位置とR29／92への復帰を確認した。1280 ptでは子窓を閉じると親の `Elapsed 00:00:00.000 Offset 00:00:01.710` が再表示された。[選択直後](../../local/evidence/ui-fidelity/UIF-05-05/main-selected.jpg) · [1280 ptのドラッグ後](../../local/evidence/ui-fidelity/UIF-05-05/main-drag.jpg) · [900 ptのドラッグ後](../../local/evidence/ui-fidelity/UIF-05-05/narrow-drag.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-05/ax.json)

1280 ptでUndo後に保存したSGPは入力と全バイト一致。Redo後に保存したSGPは1280／900 ptで全バイト一致し、入力からの差分は `bins` のパンと音量の2バイトだけだった。双方64から92に変化した。GMパッチ0、保存PChannel 0、`bd2h` の論理2304・実2303 ticksを保持した。3組のPROは入力時のSHA-256と一致した。Release CTestは145件成功。[独立検証](../../local/evidence/ui-fidelity/UIF-05-05/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-05/ctest-release.log)

選択色、確定位置、右端の値、Undo・Redo、保存を修正して受入。Macでは選択直後から初期値を表示し、ステータスバー左側には停止位置が残る。マウスを押したままの中間フレームは採取していない。別起動での再読込とPropertiesの表示はUIF-05-06で照合する。再生、録音、聴取は今回の操作に含めていない。
