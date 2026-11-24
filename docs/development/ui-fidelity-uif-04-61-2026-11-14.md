# UIF-04-61 Output Statusの浮動と再ドッキング

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `meter-77-output-drag.jpg` | 右端の余白をドラッグした後。116×60 pxの浮動枠にOutput Statusのタイトル、赤い閉じるボタン、All Notes Off、11 Ocarinaがある。 |
| `meter-78-output-float-moved.jpg` | タイトルをドラッグして枠全体を移動。Timelineの上端はy=105付近で、ドッキング時より約30 px上。 |
| `meter-79-output-resize-probe.jpg` | 右下の内側を斜めにドラッグすると位置が変わり、116×60 pxの寸法を保持。 |
| `meter-80-output-redocked.jpg` | タイトルをダブルクリックして元の段へ戻る。11の1枠を保持し、Timelineはy=135付近へ。Elapsed 3.608秒、Offset 0。 |

[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#ドッキングと浮動時の操作) · [原版の浮動枠](../../legacy/windows/docs/analysis/original-gui/figures/meter-77-output-drag.jpg)

L。macOS 15.6.1、Retina 2×のRelease。通常幅1280×828 pt（2560×1656 px）と、別プロセスの900×828 pt（1800×1656 px）を使用。前ケースの合成Projectを複製し、Birdの内蔵Patternを再生して11 Ocarinaだけを登録してから操作した。変更前は右端をドラッグしてもドッキング表示のままだった。[入力の生成元](../../local/evidence/ui-fidelity/UIF-04-60/fixture.cpp) · [変更前のドラッグ後](../../local/evidence/ui-fidelity/UIF-04-61/before-drag.jpg)

右端に4 ptの余白を設け、左ボタンでドラッグして放すと、同じOutput Statusを別ウィンドウに移す。原版に合わせた116×60 ptの浮動枠に、既存のAll Notes OffとPChannelを横並びにする。タイトルと周囲の余白を移動に使い、枠は手動リサイズしない。ダブルクリックまたはEscapeで元の段へ戻す。赤い閉じるボタンはViewの表示をオフにし、同じ起動中は再表示で位置と枠を保持する。浮動状態の別起動への持ち越しは今回の対象外。[Macのドッキング・浮動・復帰](../../local/evidence/ui-fidelity/UIF-04-61/macos-toolbar.png)

両幅で、浮動直後・タイトル移動後・右下移動後の画像は232×120 px。診断上は116×60 ptのまま3つの位置へ移動した。浮動中は本体の30 pt段が外れ、タイトルのダブルクリックで元の段に戻った。両幅で11の枠、Birdの自然終了後のElapsed 3.600秒とOffset 0を保持した。通常幅では、閉じるボタンで隠した後にViewから同じ位置へ戻した。最終Releaseでは浮動中に11のMuteと解除を操作し、再ドッキング後の再演奏を含む2回で、48 kHzのCore Audio診断にDLS 106,560 framesを記録した。[最終Releaseの浮動枠](../../local/evidence/ui-fidelity/UIF-04-61/replay-floated.jpg) · [900 ptの再ドッキング](../../local/evidence/ui-fidelity/UIF-04-61/narrow-final-redocked.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-61/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-61/verification.txt)

PRO、SGP 2本、DLPは全バイト一致。Release CTest 145件成功。Macのドロップ位置は画面内へ収めるようにし、原版の複数モニターでの挙動は資料から未確定。音響録音・聴取と物理MIDIは今回未検証。浮動と再ドッキングを修正して受入。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-61/ctest-release.log)
