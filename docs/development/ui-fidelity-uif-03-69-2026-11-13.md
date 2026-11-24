# UIF-03-69 Clock Time End編集後のProject閉鎖と待機画面

## 原版と比較条件

原版の対照Cは音楽長6144 ticks・音楽Start 6143 ticks・Clock Time Loop 1000／5000 msで開いた。Endの桁あふれ試験後、Projectを閉じる途中でSegment子窓が消え、TreeにProjectとSegmentを表示したまま本体が応答停止した（図43）。復旧後の図44は空のTreeで、ViewのProject Tree・Standard Toolbar・Status Bar・Transport Controlsにチェックが付いている。応答停止の原因は資料から特定できず、原版の保存物と応答停止時のログはcheckoutにない。[原版の手順と図43・44](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#再読込の比較と異常終了) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-69/original.sha256)

MacではUIF-03-65の保存済みProjectを複製した。4/4・1拍4分割・TimeSigのみ・120 BPM、Repeat 1で、長さと開始位置は対照Cの観測値に合わせた。本体は1280×828 ptと900×828 pt、Retina 2倍。UIF-03-66のReleaseをハッシュで確認して使用した。[初期素材のSHA-256](../../local/evidence/ui-fidelity/UIF-03-69/input.sha256) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-03-69/release.sha256)

## 閉鎖、View、再読込

通常幅ではClock Time Startを0 msとし、Endに429496、429497、2147483647、2147483648 msを順に入力してTabで確定し、その都度Save Projectを実行した。Segment→Loopに切り替えても429497と2147483648を再表示した。狭幅では429497と2147483648をReturnで確定して保存した。MacではUIF-03-66で確認した64ビット保存により入力値を保持する。[境界値の照合記録](ui-fidelity-uif-03-66-2026-11-13.md) · [閉鎖前のLoop](../../local/evidence/ui-fidelity/UIF-03-69/main-before-close.jpg)

両幅でFileのClose Projectを実行すると子窓が閉じ、Treeが空になり、Play From Startが無効になった。Viewの4項目は図44と同じチェック状態だった。通常幅ではViewからStandard Toolbarを非表示にして戻し、狭幅ではShift+F11でTreeを非表示にして戻した。Macの待機画面には `No primary` とゼロの時刻が表示される。Viewの末尾にはZoomとTransportの項目があり、タイトルバーと合わせて図44との差を記録した。[画面比較](../../local/evidence/ui-fidelity/UIF-03-69/close-project-comparison.png) · [狭幅のView](../../local/evidence/ui-fidelity/UIF-03-69/narrow-view.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-69/accessibility.json)

同じプロセスのOpenと別プロセスの起動でProjectを開き、Start 0／End 2147483648 msを再表示した。両幅で保存したSGPは全バイト一致し、Endの参照時間値は21474836480000（100 ns単位）だった。別起動後の無変更再保存でPROとSGPのSHA-256が一致し、再度Close ProjectとQuitを実行して終了コード0を確認した。[別起動のLoop](../../local/evidence/ui-fidelity/UIF-03-69/reopen-value.jpg) · [RIFFの照合](../../local/evidence/ui-fidelity/UIF-03-69/verification.json) · [無変更再保存](../../local/evidence/ui-fidelity/UIF-03-69/resave-check.log)

## 再生中の閉鎖と受入

通常幅で再読込後にPlay From Startを実行し、再生中にもClose Projectで待機画面へ戻れた。48 kHzのCore Audio callbackで閉鎖後のPrimary停止、Secondary 0、発音中のボイス0を確認した。TimeSigのみの対照で非無音フレームは0。Release CTest 144件成功、S2の範囲WAVと文書SMFはUIF-03-68と全バイト一致した。音響録音・聴取は未実施。[再生中の画面](../../local/evidence/ui-fidelity/UIF-03-69/main-reopened-playing.jpg) · [閉鎖後のcallback](../../local/evidence/ui-fidelity/UIF-03-69/main-closed-callback.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-69/ctest-release.log) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-03-69/s2.sha256)

Project閉鎖、待機画面での応答、保存値の復元を現行実装で受入。原版の応答停止は原因未特定の観測として残す。
