# UIF-05-71 Wave Partの追加とPChannelの使用状況

## 原版の観測

O。SEG-14の3枚を個別に目視した。Add Wave Part(s)は番号欄と上下矢印、読み取り用のチャンネル名、使用状況、Create New PartとCloseを表示する。初期値は未使用のPChannel 2／Strings。作成するとダイアログを開いたまま3／Pizzに進み、2へ戻すと `PChannel is used` が出る。Close後は1番目のPartのレイヤーcが見え、その下にStringsの空のPartが2行で開く。[初期値](../../legacy/windows/docs/analysis/original-gui/figures/wave-62-add-part-dialog.jpg) · [使用済みの表示](../../legacy/windows/docs/analysis/original-gui/figures/wave-64-used-pchannel.jpg) · [Close後の2つのPart](../../legacy/windows/docs/analysis/original-gui/figures/wave-65-close-add-part.jpg) · [操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#無名レイヤー波形のドラッグと-part-の追加)

D。配布版WaveStripMgr.dllのダイアログ資源210と処理を照合した。初期候補は同じTrackの最大番号の次。`0x40a176` は名前と使用状況を更新し、使用済みの画面でもCreate New Partは有効。`0x40a204` に始まる作成処理は使用済み番号でもPart作成を呼び、成功後は番号を1つ進める。数値入力の有効範囲は `0x40a5be` からの比較で1〜999。原版での重複作成の根拠はDLLの静的確認。[資源・逆アセンブルとSHA-256](../../local/evidence/ui-fidelity/UIF-05-71/reference-add-part.txt)

## macOS Release版の変更と照合

L。変更前は初期値の2を表示していたが、名前と使用状況の欄がなく、作成時に閉じた。フォームを詰め、番号の選択、上下矢印、Projectのチャンネル名、そのWave Trackでの使用状況、Returnでの作成、CloseとEscを実装した。使用済みの番号でも別Partを作成できる。Music Timeでは新しいPartを選択して展開し、既存Partのレイヤースクロール位置を保持する。Macの既存文書が扱うPChannel 1〜4,294,967,292と、Macのウィンドウ枠を採用した。[変更前](../../local/evidence/ui-fidelity/UIF-05-71/before-dialog.jpg) · [ダイアログの実装](../../apps/desktop/src/Main.cpp#L641) · [Partの選択と展開](../../apps/desktop/src/editors/Timeline.cpp#L1466)

L。1280／900 ptで、Waveの右クリックメニューとShift＋Option＋Returnから開いた。物理Insertの組み合わせはコマンドに割り当て、Macでの操作照合にはShift＋Option＋Returnを使用した。PChannel 2／Stringsの初期値、Create New PartまたはReturnによる追加、3／Pizzへの更新、下矢印による2／Stringsと `PChannel is used` の表示、閉じた後の2つのPartを確認した。1280 ptではUndoで第2 Partを除き、Redoで折りたたまれた状態の第2 Partを復元した。別のコピーで使用済みの2のままReturnを押し、3番目のPartが追加され、同じPChannelのPart indexが0と1に分かれて保存されることを確認した。[キーボードで開いた初期値](../../local/evidence/ui-fidelity/UIF-05-71/wide-key-detail.jpg) · [作成後の3](../../local/evidence/ui-fidelity/UIF-05-71/wide-next.jpg) · [2に戻したときの状態](../../local/evidence/ui-fidelity/UIF-05-71/wide-used.jpg) · [900 ptで閉じた後](../../local/evidence/ui-fidelity/UIF-05-71/narrow-closed.jpg) · [同じ番号のPartを2つ追加](../../local/evidence/ui-fidelity/UIF-05-71/duplicate-closed.jpg)

L。900 ptで保存して別プロセスで開いた。第2 PartのPChannel 2／Stringsと空の2行、既存Partの下矢印で表示したcのSfxSheep、追加ダイアログの3／Pizzを確認した。上矢印で4／Fantasiaが表示され、0を入力すると作成ボタンが無効になった。両幅の出力SGPは全バイト一致し、入力との差分は空の `LIST wavp` 56バイトとRIFFサイズの更新だった。第1 Partと20の依存文書のバイトは一致した。Release CTestは145件成功。今回の操作照合は画面、履歴、保存値を対象とした。[再起動後の第2 Part](../../local/evidence/ui-fidelity/UIF-05-71/reopen-part.jpg) · [再起動後の3／Pizz](../../local/evidence/ui-fidelity/UIF-05-71/reopen-next.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-05-71/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-71/ctest-release.log)

Partの追加、名前と使用状況、候補の更新、同一PChannelでの作成、保存と再読込を受入。次はルーラーの時間範囲とWave項目の選択表示を照合する。
