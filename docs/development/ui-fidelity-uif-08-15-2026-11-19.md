# UIF-08-15　進捗バーのクリックとStop

macOS Releaseの1280／900 ptで、進捗バーの右端近くを押しても同じ試聴が進み、Stopで進捗が0に戻ってPlayが使えることを既存実装で受入。Core AudioのWAVとProjectの各8ファイルを照合した。StylePlayerの原版実機図は累計50/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-15/verification.json)

## 原版資料と比較条件

O。図40と図41はRock I／Classical／Electric Buzz、Risingの32小節、Intro／Endオフ。Endにフォーカスがあり、進捗バーの右端寄りをクリックしても選択は同じだった。進捗のAX値は4,126→4,955で、調査本文はクリック位置への移動が見えなかったと記録している。図42はStop後で、バーが空、Stopが灰色、Playは有効。3図は247×437 px、96 DPI。緑の進捗バーは図40の枠で約196×15 px。JPEGの色にじみから1 px程度の読取り幅がある。図と本文のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作表](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#設定変更と再生位置) · [3図の一覧](../../local/evidence/ui-fidelity/UIF-08-15/reference/overview.png)

D・L。UIF-08-14のProjectを複製し、Rising、32小節、Intro／Endオフ、120 BPMの4/4、ChordMap C Signal、Seed 654、Variation 2とした。前半16小節はPChannel 1の左DLS（patch 0・pan 0）、後半16小節はPChannel 2の右DLS（patch 1・pan 127）とし、クリック位置へ移動した場合に音を判別できる。各小節の頭にMIDIノート60、2,304 tickの音を1つ置いた。比較用StyleのMotifは空。macOS 15.6.1、Retina 2×。1280 ptはTreeから、900 ptはファイル選択から同名のSegmentを開いた。本体画像は2560×1656／1800×1656 px、ダイアログは1140×1142 px。Macの進捗バーは456×12 ptで、淡紫の進捗をPlay／Stopの上に表示する。[比較素材の生成](../../local/evidence/ui-fidelity/UIF-08-15/fixtures.cpp) · [900 ptの画面比較](../../local/evidence/ui-fidelity/UIF-08-15/narrow-comparison.jpg)

## クリック、停止、再始動

I・L。既存の進捗バーは試聴位置を表示するJUCEのProgressBar。両幅でPlay Previewで始め、TabでEndにフォーカスを置いた。ダイアログ画像の座標（950, 845）、バー左端から91.7%の位置を120 ms押した。Endのフォーカスを保ち、試聴番号1が続いた。1280 ptでは2.912→4.123秒（4,473→6,332 tick）、900 ptでは2.816→4.027秒（4,325→6,185 tick）。両幅ともこの区間はCore Audioの58,112フレームと一致した。本体Primaryと編集カーソル、横スクロールは保持した。[1280 ptのクリック座標と時刻](../../local/evidence/ui-fidelity/UIF-08-15/wide-pointer.json) · [900 ptのクリック直後](../../local/evidence/ui-fidelity/UIF-08-15/narrow-after-click.jpg) · [進捗の実装](../../apps/desktop/src/editors/StylePlayerDialog.cpp#L147)

L。Stop Previewで出力を止めると進捗は0、Stop Previewは無効になった。Style、ChordMap、Band、Shape、Length、Intro／Endの値は一致し、Play Previewは有効だった。Playを押すと試聴番号2が先頭から始まった。再度停止してCancelすると同じRelative Style Arrangementの編集画面に戻り、通常終了後も各8ファイルのSHA-256と更新時刻が一致した。製品コードの変更はなく、Debug／ReleaseのCTest各147件が成功した。[停止後のAX](../../local/evidence/ui-fidelity/UIF-08-15/narrow-stopped.txt) · [Play押下後のAX](../../local/evidence/ui-fidelity/UIF-08-15/narrow-play-again.txt) · [終了後のファイル一覧](../../local/evidence/ui-fidelity/UIF-08-15/narrow-after-files.json) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-15/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-15/ctest-release.log)

L。48 kHz／256フレームのCore Audio callbackから、16-bitステレオWAVを収録した。左の音が0・2・4・6秒に続き、後半を示す右の音は出なかった。クリックした試聴とクリックを省いた再試聴は、開始を揃えると最初のStopまでの全フレームで左右PCMが一致した。1280 ptは302,592フレーム、900 ptは307,456フレーム。Stopで4音目が途中で止まり、次のPlayまでそれぞれ69,888／70,144フレーム（約1.46秒）の無音だった。収録ドロップは0件。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-15/wide/progress-stop.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-15/narrow/progress-stop.wav) · [PCMとファイルの照合コード](../../local/evidence/ui-fidelity/UIF-08-15/verify.py)

## 保留と次のケース

進捗バーの色、枠、配置と進捗値の尺度、原版の音声との直接比較、音響録音・聴取は保留。次は図49・50で、StylePlayerのシステムメニューとAboutの入口、閉じた後の編集への復帰を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
