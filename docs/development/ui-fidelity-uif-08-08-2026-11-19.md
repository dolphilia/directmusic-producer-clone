# UIF-08-08　有効なLengthでのRe-ComposeとPlay

macOS Releaseの1280／900 ptで、停止中のRecompose Previewによる開始、試聴中の再生成とPlayの押し直しによる先頭への復帰、Stopを修正受入した。試聴をCancelして各7ファイルを保持し、文書の再生成では同じSegmentに32小節を保存した。原版のStylePlayer実機図は今回の7点を含め累計30/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-08/verification.json)

## 原版資料と比較条件

O。図31・32ではRock I、Boogie、Electric Buzz、Rising、32小節、Intro／Endオンで、停止中からRe-Composeを押した後の進捗が増える。図33のStop後はバーが空。図76・78ではRumbling Point、24小節の再生中にRe-Composeすると先頭付近に戻る。図84・86では20th C. Chorale、24小節の再生中にPlayを押し直すと先頭付近に戻る。本文の進捗の生値はRe-Composeで26,565→1,464、Playの押し直しで20,002→801。7図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の収録物とSHA-256が一致した。[原版のRe-ComposeとPlay](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#re-compose-と-play) · [7図の一覧](../../local/evidence/ui-fidelity/UIF-08-08/reference/overview.png)

L・D。UIF-08-07のS4を幅別に複製し、保存済みRelative Style Arrangementの24小節、Rising、Intro／Endオフ、Seed 321から始めた。基準版ではRecomposeで本体の停止中のSegmentへ戻った。比較にはRelative Style、Chordmap1、Harmony Signalを使い、原版の配布素材は事例の観測を参照した。[比較素材の来歴](ui-fidelity-uif-08-07-2026-11-19.md) · [基準版のRecompose直後](../../local/evidence/ui-fidelity/UIF-08-08/wide-baseline-after.txt)

## 試聴の開始・再始動・停止

L・I。Recompose Previewを試聴欄に追加し、入力中の有効な設定から試聴用アレンジを毎回作って先頭から再生するようにした。Play Previewは、設定と参照が前回の試聴素材と同じ場合に同じアレンジを先頭から再演奏する。変更した設定がある場合はその設定で生成する。文書のRecomposeとRecompose & Playは既存の文書更新を担う。[試聴欄](../../apps/desktop/src/editors/StylePlayerDialog.cpp#L126) · [再生成と試聴の実装](../../apps/desktop/src/Main.cpp#L7976)

L。両幅で32小節とIntro／Endオンを入力し、停止中のRecompose Previewで試聴が始まった。試聴中にSeed 654を入力してRecompose Previewを押し、続けてPlay Previewを押し直した。48 kHz／256 framesのCore Audio callbackで試聴番号1→2→3、DLS出力と画面の進捗を照合した。本体のPrimaryは停止を保持した。[停止中からの開始](../../local/evidence/ui-fidelity/UIF-08-08/narrow-stopped-recompose.txt) · [進捗の採取画面](../../local/evidence/ui-fidelity/UIF-08-08/narrow-before-play-again.jpg) · [Play押し直しの計測](../../local/evidence/ui-fidelity/UIF-08-08/narrow-play-again.json)

| 操作前後の試聴経過 | 1280 pt | 900 pt |
| --- | ---: | ---: |
| 試聴中のRecompose Preview | 3.947 → 0.549秒 | 3.845 → 0.491秒 |
| 試聴中のPlay Preview | 3.168 → 0.608秒 | 3.109 → 0.416秒 |

L。Stop Previewで進捗と試聴を停止し、Cancelで同じSegmentに戻った。本体のAXと各7ファイルの内容・更新時刻が操作前と一致した。900 ptの別起動では新しいRecompose PreviewにLength 0を渡し、案内を出したまま同じ試聴番号で時刻が進むことを確認した。[Stop後](../../local/evidence/ui-fidelity/UIF-08-08/narrow-stopped.txt) · [Cancel後](../../local/evidence/ui-fidelity/UIF-08-08/narrow-cancelled.txt) · [0でのRecompose Preview](../../local/evidence/ui-fidelity/UIF-08-08/narrow-reopened-zero-recompose.txt)

## 文書の再生成・保存・別起動

L。保存前に開き直すとLength 24、Seed 321、Intro／Endオフに戻った。改めて32、654、Intro／Endオンを入力し、1280 ptではRecompose & Playで本体Primaryを再生して停止、900 ptではRecomposeで停止を保持した。両幅で文書を同じGUIDに保存し、生成ファイルはバイト一致した。Recipeは32小節とSeed 654、Segmentは4/4・120 BPM・98,304 clocks、譜面上64秒。参照を保持し、変更はSegmentとProject索引の2ファイルだった。別プロセスで設定を復元し、両幅でPlay PreviewのDLS発音と保存物の保持を確認した。Debug／ReleaseのビルドとCTestは各147件成功した。[本体での再生](../../local/evidence/ui-fidelity/UIF-08-08/wide-document-playing.txt) · [900 ptの再読込](../../local/evidence/ui-fidelity/UIF-08-08/narrow-reopened-recipe.txt) · [保存と再読込の照合コード](../../local/evidence/ui-fidelity/UIF-08-08/verify.py)

原版でRe-ComposeとPlayが使う内部素材、各原版素材との直接比較、進捗の尺度・外観、音響録音と聴取は保留。次は図22〜24で、再生中のBand変更と再生位置の継続を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
