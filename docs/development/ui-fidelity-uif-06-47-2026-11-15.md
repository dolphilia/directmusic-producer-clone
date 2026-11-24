# UIF-06-47 SSBirdの第4小節のEnterとExitをVariationごとに分離

## 原版と入力

O。SEG-14の再生順資料の図11〜15を個別に目視した。図11はEnterとExitが両方のVariationを持ち、右のChord Changeだけがオン。図12は1だけを表示してInsert Switch PointのEnterを選ぶ。図13は両方を表示し、第4・12小節で上に緑、下に赤が並ぶ。図14・15は2だけのPropertiesで、ExitのChord Changeをオンからオフにする。本文と5図のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。原版の保存SGPと監査JSONは手元と調査2コミットで未取得。原版の保存値は本文の観測表に基づく。[図11](../../legacy/windows/docs/analysis/original-gui/figures/varplay-11-original-shared-marker.jpg) · [図12](../../legacy/windows/docs/analysis/original-gui/figures/varplay-12-insert-enter.jpg) · [図13](../../legacy/windows/docs/analysis/original-gui/figures/varplay-13-split-marker.jpg) · [図14](../../legacy/windows/docs/analysis/original-gui/figures/varplay-14-exit-chord-trigger.jpg) · [図15](../../legacy/windows/docs/analysis/original-gui/figures/varplay-15-exit-unconditional.jpg) · [原版の観測表](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-playback.md#同じ位置に-variation-1-の-enter-と-variation-2-の-exit-を置く) · [資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-47/reference.sha256)

D。UIF-06-46で受け入れた17小節版のProject 22ファイルを幅ごとに複製した。SSBirdは1/4、100 BPM。PatternとPartは8小節で、Resetはオン。13の保存済み表示マスクは3。本ケースの操作は検証コピーのRelease GUIで行った。[17小節版の来歴](ui-fidelity-uif-06-46-2026-11-15.md)

## macOS Releaseの編集と復元

L。1280／900 ptでPChannel 13の第4小節のマーカーを開き、F11のMarker(s)でEnterとVariation 1を外した。Propertiesを閉じ、Variation 2を非表示にして同じ位置のInsert Switch Point > Enterを選択した。再び両方を表示すると、第4小節と8小節後の第12小節に緑と赤が上下に並んだ。900 ptでは横スクロールして第12小節を確認した。選択したマーカーのステータスは1.800秒。MacではウィンドウのタイトルバーにmacOSのボタンがあり、Marker(s)のVariation 32までを一画面に表示する。[共有状態](../../local/evidence/ui-fidelity/UIF-06-47/wide-shared-properties.jpg) · [Enterの挿入メニュー](../../local/evidence/ui-fidelity/UIF-06-47/wide-insert-enter.jpg) · [1280 ptの分離後](../../local/evidence/ui-fidelity/UIF-06-47/wide-split.jpg) · [900 ptで第12小節を表示](../../local/evidence/ui-fidelity/UIF-06-47/narrow-split-scrolled.jpg)

L。両表示の条件付き版をSave Projectで保存した。2だけを表示して同じマーカーを開き、Exit側のChord Changeを外した。Undoでオン、Redoでオフになることを両幅でF11から確認し、両表示に戻して無条件版を保存した。各幅・各条件を別プロセスで再読込し、両表示の復元と、1を表示したときのEnter・2を表示したときのExitを確認した。別起動時に確認用に変えた表示マスクは終了時に破棄した。900 ptの条件付き版は、2つのプロセスを並行起動した最初の試行で入力が反映されず、単独起動で確認を取り直した。[条件付きExit](../../local/evidence/ui-fidelity/UIF-06-47/wide-conditional-properties.jpg) · [無条件Exit](../../local/evidence/ui-fidelity/UIF-06-47/wide-unconditional-properties.jpg) · [900 ptのUndo](../../local/evidence/ui-fidelity/UIF-06-47/narrow-undo-properties.txt) · [900 ptのRedo](../../local/evidence/ui-fidelity/UIF-06-47/narrow-redo-properties.txt) · [再読込したEnter](../../local/evidence/ui-fidelity/UIF-06-47/wide-reopen-conditional-enter.jpg) · [再読込した無条件Exit](../../local/evidence/ui-fidelity/UIF-06-47/narrow-reopen-unconditional-exit.jpg)

D。以下はPChannel 13の `mrkr` から独立して読み取った第4小節（Grid index 12、2,304 tick）の値。同じ条件の両幅のSGPは全バイト一致した。

| 保存状態 | Enter（Variation mask, flags） | Exit（Variation mask, flags） |
| --- | --- | --- |
| 共有 | `(0x3, 1)` | `(0x3, 6)` |
| 分離・コード変更時 | `(0x1, 1)` | `(0x2, 6)` |
| 分離・無条件 | `(0x1, 1)` | `(0x2, 2)` |

D。元のSGPの対象2レコードだけを上の値に置き換えると、両保存版と全バイト一致した。第5小節の `(16, 0x1, 5)` と `(16, 0x1, 6)`、13を含むPart GUID、11・12、全Partのノート・曲線、表示マスク3を確認した。原版本文は編集後の各版で13のPart GUIDが変わったと記録している。今回のMacの入力はUIF-06-41で独立化したPartを継承しており、同じGUIDを使って保存した。PROの差はSSBirdのファイル時刻だけで、他の20文書は全バイト一致。Release CTestは145件成功。[独立照合スクリプト](../../local/evidence/ui-fidelity/UIF-06-47/verify.py) · [照合結果](../../local/evidence/ui-fidelity/UIF-06-47/verification.json) · [条件付き版のProject](../../local/evidence/ui-fidelity/UIF-06-47/wide-conditional/FarmGameProject.pro) · [無条件版のProject](../../local/evidence/ui-fidelity/UIF-06-47/wide/FarmGameProject.pro) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-47/ctest-release.log)

## 判定

第4小節のマーカーの分離、反復表示、Exit条件のUndo／Redo、保存と再読込を既存実装で受け入れた。再生順資料は累計15／29図。第4小節を通過するときのVariationとMIDI出力は、図16〜20のケースで照合する。入力はこの記録の `wide-conditional`・`narrow-conditional` と `wide`・`narrow` の各Project。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
