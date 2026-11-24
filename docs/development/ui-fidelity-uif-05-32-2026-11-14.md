# UIF-05-32 Waveの範囲選択とループ設定

## 原版の観測

O。原版の4枚を目視した。ドラッグした範囲は赤地に黒い波形で、SelectionはStart 22,008、End 33,010、Length 11,003。ステータスバーにも両端と時刻が出る。右クリックでSnap To Zeroにチェック、Set Loop From Selectionが有効、Find Best Loop End From Selectionは灰色。Set Loop From Selectionを選ぶと同じ範囲が上段に入り、LoopとForwardが選ばれる。波形の先頭をクリックすると赤地が消え、Selectionは0／0／1、緑と青の実線が残る。[範囲選択](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-14-wave-selection.jpg) · [右クリック](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-15-selection-menu.jpg) · [ループ設定](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-16-set-loop-from-selection.jpg) · [選択解除](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-17-wave-loop-lines.jpg)

## 修正と照合

L。Wave PropertiesにSelectionの3欄を設け、波形のドラッグと数値入力を連動させた。表示上のEndを含めてLengthを計算し、内部のPCM操作には終端を含まない範囲を渡す。通常の波形表示ではクリックで選択を解除し、ドラッグ終了時にSnap To Zeroで両端を確定する。右クリックのSet Loop From Selectionは確定した範囲をそのままForwardループに使う。赤い選択中はステータスバーにサンプル番号と時刻を表示し、解除するとPCM形式の表示に戻る。[波形とループ設定](../../apps/desktop/src/editors/WaveEditor.cpp#L360) · [Selection欄](../../apps/desktop/src/editors/ProducerProperties.cpp#L2313)

L。UIF-05-31の合成WVPで1280／900 ptを照合した。両幅で赤い選択、Snap To Zeroのチェック、Set Loop From Selection、Forward、緑と青の線を確認した。SelectionとLoopは21,838〜33,055、11,218サンプルで一致した。PCMを独立に読み、両端で隣接値がそれぞれ `6 → −46`、`−261 → 2` と符号を変えることを確認した。先頭クリック後のSelectionは0／0／1で、ループ範囲は保持された。1280 ptではさらにSelection Endを64と入力してLength 65を確認した。両幅でループ設定をUndoし、PRO・SGP・WVPはすべて入力と全バイト一致した。[赤い選択](../../local/evidence/ui-fidelity/UIF-05-32/main-selected-wave.jpg) · [メニュー](../../local/evidence/ui-fidelity/UIF-05-32/main-menu.jpg) · [ループ設定後](../../local/evidence/ui-fidelity/UIF-05-32/main-loop.jpg) · [900 ptの選択解除後](../../local/evidence/ui-fidelity/UIF-05-32/narrow-cleared-overview.jpg) · [数値とハッシュの照合](../../local/evidence/ui-fidelity/UIF-05-32/verification.json)

右クリックは原版に合わせた幅とチェック列を使う。Fade、Resample、Insert Silence、Decompressed Start、Lockは今回の実装範囲に残る差。MacはWave ToolsとClear Sample Loopを表示する。合成PCMのため原版の選択端点と波形のピークは異なる。範囲選択からループ設定と選択解除までを修正して受入。Release CTest 145件成功。保存物のループと単独試聴は次のケースで確認する。[操作の記録](../../local/evidence/ui-fidelity/UIF-05-32/ax.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-32/ctest-release.log)
