# UIF-04-32 Transition Optionsを既定に戻しProjectを閉じる

## 原版の観測

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`seg-transition-pickup-31-restore-default.jpg` | Use Segment’s Defaultがオン。Barlineの表示は残り、Boundary、Align Options、Cut Off、Timingは灰色。Transition SegmentとTransition PatternはともにNone。 |
| O・`seg-transition-pickup-32-view-final.jpg` | 子窓もProjectも閉じ、左のTreeが空。灰色の作業領域が残り、ViewでProject Tree、Standard Toolbar、Status Bar、Transport Controlsにチェックがある。 |

本文には終了前にTransition Optionsを既定へ戻し、子窓とProjectを閉じて、原版のプロセスが1件だったとある。図31はオンへ戻した時点の画像で、無効中のTimingの内部値は画像からは判別できない。[原版の記録](../../legacy/windows/docs/analysis/original-gui/seg-10-transition-pickup.md#初回の異常終了と復旧) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-32/original.sha256)

## Mac Releaseの照合

L。UIF-04-31と同じReleaseを使い、隔離した設定とProjectのコピーで通常幅1280 ptと900 ptを試した。停止中のTransitionを右クリックし、Use Segment’s Defaultをオフ、BarlineのままAfter Prepare Timeを選んでOKで確定した。再表示で両項目が有効な明示指定を確認し、Use Segment’s DefaultをオンにしてOKで確定した。次の再表示ではオン、無効なBarline、無効なAlign Options・Cut Off・Timing、Transition Segment／PatternのNoneを確認した。After Prepare Timeは無効中も内部の選択値として残る。画面では無効の両Timingラジオに選択点が出ず、図31と同じ状態だった。[通常幅の明示指定](../../local/evidence/ui-fidelity/UIF-04-32/main-explicit.jpg) · [900 ptの既定復帰](../../local/evidence/ui-fidelity/UIF-04-32/narrow-restored.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-04-32/ax.json)

比較用設定でオンだったWave/MIDI Export ToolbarはViewから非表示にし、図32と同じ表示条件にした。A-PrimaryとC-Pickupの子窓を開き、Window > Close Allで両方を閉じた。Project名はTreeに残った。その後File > Close Project TransitionPickupでTreeが空になり、灰色の作業領域と標準のツールバーが残った。Play From StartとPlayは無効、Status BarはNo primaryで、Viewのチェックは図32と同じ4項目だった。通常幅の設定ファイルでProjectを指定せず別プロセスを起動しても、空のTreeと4項目を確認した。3回ともCommand+Qで終了コード0。通常幅と900 ptのPRO・両SGPは前回の入力とバイト一致し、Core Audio callbackは3回とも稼働、発音数と最終ブロックのピークは0だった。[原版とMacの比較](../../local/evidence/ui-fidelity/UIF-04-32/restoration-comparison.png) · [900 ptのView](../../local/evidence/ui-fidelity/UIF-04-32/narrow-final-view.jpg) · [再起動後のView](../../local/evidence/ui-fidelity/UIF-04-32/restart-final-view.jpg) · [通常幅のcallback診断](../../local/evidence/ui-fidelity/UIF-04-32/main-monitor.json)

UIF-04-32を受入。ウィンドウのタイトルバー、View末尾のZoom In／Zoom Out／Transport、閉鎖後のNo primaryと経過時刻表示には差が残る。図31の無効項目は原版の表示と照合し、原版内部値は未確認。今回は設定と閉鎖の照合で、実音の録音・聴取および物理MIDIは実施していない。製品コードの変更なし。Release CTest 145件成功。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-32/ctest-release.log) · [検証したReleaseとZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-32/release.sha256)
