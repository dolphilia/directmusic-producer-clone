# Farm Demoの試聴経路を配布候補で照合

2026-11-12（日本時間）。Farm Demoの資料（D）にある背景・Bird・一括停止のルーチンを、MacのScript DesignerとTransportで通した。原版のルーチン呼出しに対応する合成Projectを用意し、Night、Predawn、Dawn、Endingは独立Segmentへの参照、BirdはScript所有のContainerに埋め込んだ。音は左に背景のMIDI 48、55、60、64、右にBirdのMIDI 79を割り当てた。Macの操作はルーチン一覧を使う。原版専用の画面、効果音素材、原版の遷移音はこの照合の対象外。[原版のリソースと操作](../../legacy/windows/docs/analysis/original-gui/ui-14-companion-apps.md#farm-demo) · [合成素材の生成](../../local/evidence/r7-farm/fixture.cpp) · [ProjectのSHA-256](../../local/evidence/r7-farm/input.sha256)

1. ZIPを展開したReleaseでProjectを開き、`Farm Controller` のルーチン一覧とWave/MIDI Export Toolbarを使った。WAV収録を開始し、`dmBGNight`、`dmBGPredawn`、`dmBGDawn` の順で各1回実行した。
2. `dmSSBird` を実行してDawnに重ね、続けて `dmEnding` を実行した。Playingの表示はDawnからEndingに切り替わり、BirdのSecondaryが続いた。
3. `dmAllStop` を実行した。Message WindowにNight、Predawn、Dawn、Ending、BirdそれぞれのStopと1回の完了を確認した。Core Audioは48 kHz／256 frames、停止後のpeakは0。収録を停止して通常終了し、Projectと5文書の全バイトが元の入力と一致した。[展開した候補のSHA-256](../../local/evidence/r7-distribution/candidate.sha256) · [callbackの時系列](../../local/evidence/r7-farm/series.jsonl)

初回はアクセシビリティの行クリックとCallボタンの両方を実行したため、各ルーチンが2回呼ばれた。別プロセスで開き直し、行のアクセシビリティ操作を各1回に揃えた収録を採用した。167,424 framesのステレオWAVを音高と左右から検査し、背景4本の順序、Dawn・EndingとBirdの同時発音、末尾9,600 framesの無音を確認した。音響録音・聴取はR0-04の残作業。[初回の記録](../../local/evidence/r7-farm/first-attempt/series.jsonl) · [再演奏WAV](../../local/evidence/r7-farm/Farm%20audition.wav) · [独立照合](../../local/evidence/r7-farm/verified.json)
