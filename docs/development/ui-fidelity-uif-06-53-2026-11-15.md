# UIF-06-53 Repeat 0でのResetと単独試聴後の選択

## 原版と比較用Project

O。SEG-14の図07〜12を個別に目視し、既読の図06をPart設定の参照にした。図07と09は同じ1小節のPatternでResetのオン／オフ。図08・10の再生中は赤い2、図11は2を非表示にした赤い1、図12は両表示に戻した後も赤い1。図08・11・12は第2小節、図10は第5小節の冒頭付近。原版の本文にある6本の収録表では、Resetオンの初回と再開、続くオフの初回と再開はいずれもキー72が7音、単独1と両表示へ戻した再開はキー84が7音。本文と図06〜12のSHA-256は `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致。原版のSMF、凍結入力、全イベントの監査JSONは作業ツリーと調査2コミットで未取得。[原版の図と収録表](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-order.md#segment-loop-なしでの連続再生) · [資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-53/reference.sha256)

D。UIF-06-52で保存したProjectを1280／900 pt用に複製した。SSBirdは7小節、Repeat 0、100 BPM・1/4・4グリッド。PChannel 13に1小節のPattern／Part、順序 `in order from first`、Lock ID `None`、表示マスク3。先頭小節第2グリッドに長さ192 tickのキー84と72をVariation 1と2に置き、固定音高・velocity 96、空のVar Switch Point・Mono AT・CC1を引き継いだ。両幅でTreeの `SSBird > F11 > Loop`、トラックの `F11 > Part` と `Pattern` を開いてRepeat・Length・選択順・Resetオンを読み取った。[比較入力の来歴](ui-fidelity-uif-06-52-2026-11-15.md#原版と比較用project) · [900 ptのPart](../../local/evidence/ui-fidelity/UIF-06-53/narrow-part.jpg) · [Resetオン](../../local/evidence/ui-fidelity/UIF-06-53/narrow-reset-on.jpg)

## 連続再生とMIDI

L。幅ごとに別プロセスで起動し、6回をそれぞれ同じプロセス内で連続して試した。各回で別の収録先を指定してArm MIDI Captureを押し、Play From Startから自然終了させた。Resetをオフにしても両表示のまま2が続いた。2を非表示にすると第2小節で1が赤く、C 6は青い編集対象から外れた。2を再表示するとC 6が青く戻り、赤い1は引き継がれた。第2小節の赤色を12枚の画像とアクセシビリティ情報で確認した。追加採取したResetオフ再開の画像は1280 ptで2.443秒の第5小節、900 ptで2.379秒の第4小節末で、両方とも赤い2だった。[Resetオフ](../../local/evidence/ui-fidelity/UIF-06-53/narrow-reset-off.jpg) · [赤い番号の前後](../../local/evidence/ui-fidelity/UIF-06-53/midi-indicators.jpg) · [900 ptの単独1](../../local/evidence/ui-fidelity/UIF-06-53/narrow-solo1-bar2.jpg) · [900 ptの両表示へ復帰](../../local/evidence/ui-fidelity/UIF-06-53/narrow-both-after1-bar2.jpg)

| Reset | 表示と再生順 | 第2小節の赤い番号 | チャンネル13のキー |
| --- | --- | ---: | ---: |
| オン | 両表示の初回と再開 | 2・2 | 72 × 7、72 × 7 |
| オフ | 両表示の初回と再開 | 2・2 | 72 × 7、72 × 7 |
| オフ | 1だけの試聴、両表示へ戻して再開 | 1・1 | 84 × 7、84 × 7 |

L・D。12本のSMFを独立に読んだ。SMFヘッダーは四分音符768 tick。各回のNote Onは `192 + 768 × n`（`n = 0〜6`）、Note Offは192 tick後で、Tempoは先頭の100 BPM。Partの空レーンに対応するCC1・Mono ATの送出は0件。同じキーになった収録は両幅で全バイト一致し、全12本はキー72の8本とキー84の4本の2種類に一致した。自然終了は4.200秒・5,376 tick・折返し0回。赤い番号と収録欄のファイル名が消え、画面のOffsetは0.000秒。48 kHzのCore Audio callbackと収録ドロップ0を確認した。比較用入力でDLS発音フレームは0で、実音の録音・聴取と物理MIDIは未実施。[独立照合](../../local/evidence/ui-fidelity/UIF-06-53/verification.json) · [SMFの照合スクリプト](../../local/evidence/ui-fidelity/UIF-06-53/verify.py) · [終了時モニター](../../local/evidence/ui-fidelity/UIF-06-53/narrow-both-after1-monitor.json)

## 保存と判定

L・D。`Save Project` 後の別プロセスでRepeat 0、Resetオフ、1・2の両表示を確認した。両幅のSGPは全バイト一致。前回の保存版からの差は `ptnh` のResetフラグの1バイトで、PROではSSBird参照の最終更新時刻が変わった。他の20ファイルは前回の入力と一致した。既存実装で所定の再生・選択・保存を満たし、コード変更はなし。Release CTestは145件成功。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-53/wide-reopened-reset.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-53/narrow-reopened-reset.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-53/ctest-release.log)

単独試聴資料は累計17／35図。Repeat 0の6試行、赤い番号、単独試聴後の引継ぎ、保存・別起動を受入。1280 ptのResetオン2回は初期の横倍率で採取し、その後は小節幅を広げて比較した。原版の第7小節の右に続く灰色と斜線の余白や、鍵盤の音名表記の差は残る。原版SMFとの全イベント比較と、候補が3件以上の場合の選択規則も保留。次は図13〜18と、この保存版からRepeatを2に変えた実際の折返しを照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
