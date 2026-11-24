# UIF-04-19 ピックアップと追加小節の試験後にProjectを閉じる

## 原版と比較条件

O。SEG-10・12の図29は、Window > Close Allで子エディターを閉じた後、Projectの閉鎖時に `Segment1.sgp` の保存確認が出た状態。タイトルは `DirectMusic Producer`。淡灰色の面に黄色い警告アイコンとファイル名を含むメッセージがあり、下段はYes、Yes All、No、No All、Cancelの順で、Yesが既定。原版ではYesを選び、図30の空のProject Treeと子窓のない待機画面に戻った。ViewはProject Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目がオン。原版の終了時SGPは最初の4小節とバイト一致したと本文に記録されている。[原版の終了と保存](../../legacy/windows/docs/analysis/original-gui/seg-10-extra-bar-playback.md#録音と保存値の照合) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-19/original.sha256)

L。UIF-04-18の4/4・120 BPM、Repeat 0、4小節と6音を持つ保存済みProjectを複製した。Macの1280×828 ptと900×828 ptのReleaseで図30に合わせたView設定を使った。子窓を閉じた後にもProjectの保存確認が出る条件を作るため、各幅で長さを5小節にしてSave Fileを実行し、4小節に戻して再度Save Fileを実行した。これで子文書の内容は4小節に戻り、Project側には子文書の参照情報の更新が残る。[入力と設定の基準](ui-fidelity-uif-04-18-2026-11-13.md) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-19/input.sha256)

## 実装と閉鎖

L。修正前は子窓を閉じた状態でもProject名を示す暗色の保存確認で、Cancel／Save／Discardの3択だった。明示的なClose Projectで子窓が閉じており、保存が必要な既存文書がSegment 1件の場合に、ファイル名・警告アイコン・5つのボタンを図29に合わせた。I。この条件ではYes／Yes AllがともにProjectと子文書の保存、No／No Allがともに破棄、EscがCancel。保存は既存のProject保存経路を通る。複数の変更文書や参照の一括更新がある場合の保存確認はProject単位の3択。文書ごとに保存するかを選ぶ複数文書の原版操作は今後の照合範囲。[実装](../../apps/desktop/src/Main.cpp) · [原版・修正前・修正後の比較](../../local/evidence/ui-fidelity/UIF-04-19/prompt-comparison.png)

両幅でWindow > Close Allを選ぶと、子窓だけが閉じ、ProjectとSegmentの行が残った。通常幅ではFile > Close Projectで図29相当の確認を開き、Escで閉じる操作を取り消した。もう一度閉じてYesをクリックすると保存してProjectが閉じた。900 ptでは初期フォーカスのYesからTabでYes Allに移り、Returnで保存・閉鎖した。別の検証用コピーでは子窓を閉じたままPropertiesで5小節へ変更し、Noを選ぶと入力時のSGPとPROのハッシュを保持した。[Close All直後](../../local/evidence/ui-fidelity/UIF-04-19/main-close-all.jpg) · [900 ptの確認](../../local/evidence/ui-fidelity/UIF-04-19/narrow-project-prompt.jpg) · [Noの対照](../../local/evidence/ui-fidelity/UIF-04-19/discard-input.sha256) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-19/accessibility.json)

## 待機画面と別起動

両幅でTreeの行数0、子窓なし、Play From Start無効、Viewの4項目にチェックを確認した。Macの待機中は `No primary` とゼロの時刻を表示し、View末尾にZoomとTransportがある。タイトルバーの外観、待機中のPropertiesの無効状態、図29にある `Saving Project...` の表示にも差がある。[閉鎖後のView比較](../../local/evidence/ui-fidelity/UIF-04-19/view-comparison.png) · [900 ptのView](../../local/evidence/ui-fidelity/UIF-04-19/narrow-view.jpg)

別プロセスを空の待機画面から起動し、File > Open Projectで通常幅の保存を開いた。Length 4 Bars、Extension bars 1、Display pick-up barオン、6音を復元した。SGPはUIF-04-18の4小節版と全バイト一致し、PROの差は子文書の参照日時だけ。48 kHzのCore Audio callbackでは20872非ゼロフレーム、12288 ticks・8.000秒での自然終了、終了後のピーク0を確認した。変更のないProjectは保存確認なしに閉じられ、各試験プロセスは終了コード0。実音の録音・聴取と物理MIDIは未実施。[再読込の画面](../../local/evidence/ui-fidelity/UIF-04-19/verify-editor.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-19/verification.json) · [Core Audioの観測](../../local/evidence/ui-fidelity/UIF-04-19/verify-series.jsonl)

図29・30の単一Segmentでの保存確認、閉鎖、別起動を修正して受入。Release CTest 145件が成功し、候補ZIP内の実行ファイルと検証したReleaseの一致を確認した。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-19/ctest-release.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-04-19/release.sha256)
