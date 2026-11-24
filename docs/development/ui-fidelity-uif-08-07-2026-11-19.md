# UIF-08-07　Length 0の試聴と24小節への復帰

macOS Releaseの1280／900 ptで、Length 0を入力してTabで離れた後の停止、Play Previewによる既存アレンジの試聴、0のまま再生成を要求した場合の試聴継続を確認した。24に戻すと別の試聴が先頭から始まり、明示的な再生成・保存・別起動で24小節を確認した。原版のStylePlayer実機図は今回の6点を含め累計23/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-07/verification.json)

## 原版の観測と比較Project

O。図55ではLength欄に0、図57ではTab後のIntroにフォーカス枠があり、Stopは灰色で進捗は空。図59・60では0の表示のままPlayから進捗が出て、図62ではRe-Compose後も再生途中の進捗が前進している。図69は24に戻してIntroへ移った後で、進捗が先頭付近にある。本文の計測は最初のPlay後3,581、再生中のRe-Compose前後21,757→24,395を記録している。原版が0小節の文書を生成したかは調査で未観測。6図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の収録物とSHA-256が一致した。[原版の図と本文](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#length-の入力と境界) · [原版の6図](../../local/evidence/ui-fidelity/UIF-08-07/reference/overview.png)

L・D。UIF-08-02のS4を幅ごとに複製した。保存済みRelative Style Arrangementの12小節、Rising、Intro／Endオフ、Chordmap1、Seed 321、Variation 2から始めた。原版のRumbling Pointと試奏素材は調査本文と図を参照した。基準版では0のままTabすると停止を保持した。Recompose & Playを押すと生成画面が閉じ、長さと他の設定をまとめたエラーが出た。[比較素材](ui-fidelity-uif-08-02-2026-11-19.md) · [基準版のエラー](../../local/evidence/ui-fidelity/UIF-08-07/wide-baseline-error.txt)

## 0での試聴、再生成要求、24への復帰

L・I。StylePlayerにPlay Previewを追加した。Lengthが0の場合は直前の有効な試聴用アレンジ、または編集中の既存アレンジを再生する。新規の生成画面では初期の12小節から試聴素材を作る。生成ボタンは有効な長さを確認してからダイアログを閉じる。0でRecompose／Recompose & Playを押した場合は同じ画面に長さの案内を表示し、試聴とその位置を保持する。0は入力欄に保持でき、正式な生成には既存の1〜1,024小節の範囲を使う。[Play Previewと長さの確認](../../apps/desktop/src/editors/StylePlayerDialog.cpp#L122) · [試聴開始と生成条件](../../apps/desktop/src/Main.cpp#L7976)

L。両幅で0の入力中とTab後は停止、進捗0、警告表示なし。Tab後のフォーカスはIntroだった。Play Previewで表示値0を保持したまま試聴が始まり、RecomposeとRecompose & Playのどちらを押しても試聴番号は1のまま経過時刻が進んだ。1280 ptではRecomposeの前後が12.779→13.387秒、900 ptでは0.421→0.821秒。試聴番号1で両幅のDLS出力を確認した。24を入力すると案内が消え、Tabで試聴番号2の0.245／0.309秒に戻った。Stop Previewで進捗が0になり、Cancel後は同じ停止中のSegmentに戻った。Primaryは全操作で停止を保持し、48 kHz／256 framesのCore Audio callbackで試聴を照合した。Cancelまでの各7ファイルの内容と更新時刻が一致した。[900 ptの0とTab](../../local/evidence/ui-fidelity/UIF-08-07/narrow-zero-tab.txt) · [試聴中のRecompose](../../local/evidence/ui-fidelity/UIF-08-07/narrow-zero-recompose.jpg) · [24をTabで確定](../../local/evidence/ui-fidelity/UIF-08-07/narrow-recovery-tab.txt) · [試聴の計測値](../../local/evidence/ui-fidelity/UIF-08-07/verification.json)

## 保存と別起動

L。既存Segmentを24でRecomposeして保存した。両幅の生成ファイルはバイト一致し、Recipeは24小節、Segmentは4/4・120 BPM・73,728 clocksで譜面上48秒。Segmentと参照先のGUID、長さを除くRecipeのヘッダー、既存のProject参照を保持した。変更されたのは既存SegmentとProject索引の2ファイル。別プロセスでLength 24、Rising、Intro／Endオフなどを復元し、Play PreviewのDLS発音を確認した。900 ptでは新規画面の0から初期12小節を試聴し、Cancelで停止とExternalへの復帰を確認した。再読込後も保存物は一致し、Debug／ReleaseのCTestは各147件成功した。[900 ptの再読込](../../local/evidence/ui-fidelity/UIF-08-07/narrow-reopen-recipe.txt) · [新規画面からの試聴](../../local/evidence/ui-fidelity/UIF-08-07/narrow-new-zero-progress.json) · [保存と再読込の照合](../../local/evidence/ui-fidelity/UIF-08-07/verify.py)

Macの0での生成要求は長さの案内を表示する近似とした。原版での0小節文書の有無、試聴に使った内部アレンジの内容、進捗の尺度、音響録音と聴取は保留。次は図31〜33・76・78・84・86で、有効なLengthのRe-ComposeとPlayの押し直しを照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
