# UIF-05-57 同一プロセスで再読込したWaveへのSnap To Zeroの引継ぎ

## 原版の観測

O。CowでSnap To ZeroをオフにしてProjectを閉じ、同じProducerプロセスで開き直すと、CowのSnapはオフだった。選択0〜0ではSet Loop From Selectionが灰色で、Find Best Loop End From Selectionは有効だった。初めて開いたAlarmでもSnapはオフだった。Alarmはループなしで、両ループコマンドは灰色。原版の2枚を目視し、Projectを閉じる前の操作順は調査本文を参照した。Cowの図はUIF-05-48で目視済みで、今回はAlarmの図1枚を台帳に加えた。[開き直したCow](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-62-reopened-snap-menu.jpg) · [初めて開いたAlarm](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-65-fresh-alarm-snap-off.jpg) · [原版の操作順](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-editor-loop-options.md#保存で復元される値とエディターの状態)

## macOS Release版の照合

L。UIF-05-56のCowと2つのSegmentを用い、採取済みの原版SfxAlarm.wvpを同じProjectの試験用コピーに追加した。AlarmのSHA-256は元資料の取得時と一致した。1280／900 ptを独立したプロセスで起動した。CowのSnapが初期状態でオンと確認し、Shift+F10で開いた波形メニューからオフにした。File → Close Projectで保存確認なしで閉じ、File → Open Projectから同じPROを選んだ。閉じる前と開き直した後でPIDと起動時刻が一致した。今回はSnapの設定だけを切り替える手順とし、明示保存後の保存確認はUIF-05-56で照合した。[前回の保存確認](ui-fidelity-uif-05-56-2026-11-14.md) · [今回のプロセスと入力の検証](../../local/evidence/ui-fidelity/UIF-05-57/verification.json)

L。一致。両幅のCowでSnapオフ、Loop and Releaseの25,541〜42,921、Length 17,381、Selection 0〜0、Length 1を確認した。Set Loop From Selectionは無効で、Find Best Loop End From Selectionは有効だった。同じProjectで初めて開いたAlarmもSnapオフだった。Alarmの波形は44,100 Hz・16 bit・mono・64,528サンプルで、Loopオフ、灰色の0〜64,527とLength 64,528、Selection 0〜0、両ループコマンドの無効を確認した。PRO、2つのWVP、2つのSGPは両幅の実行前後で全バイトが一致した。今回の受入項目は現行実装で成立し、製品コードは編集していない。Release CTest 145件成功。[1280 pt Cow](../../local/evidence/ui-fidelity/UIF-05-57/main-reopened-cow-menu.jpg) · [1280 pt Alarm](../../local/evidence/ui-fidelity/UIF-05-57/main-fresh-alarm-menu.jpg) · [900 pt Cow](../../local/evidence/ui-fidelity/UIF-05-57/narrow-reopened-cow-menu.jpg) · [900 pt Alarm](../../local/evidence/ui-fidelity/UIF-05-57/narrow-fresh-alarm-menu.jpg) · [900 pt AlarmのProperties](../../local/evidence/ui-fidelity/UIF-05-57/narrow-fresh-alarm-properties.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-57/ctest-release.log)

原版の右クリック画像はPropertiesと波形メニューを同時に表示している。MacはF11とShift+F10で個別に採取した。AlarmのClone Loopは、原版の画像では有効に見え、Macでは無効だった。ループのない原版で実行したときの結果が未観測なので、この差は保留する。MacのWaveエディターは共通のSnap値を参照している。開いたままのCowへの波及と、後から開くRoosterの初期値はUIF-05-58で照合する。[原版のAlarm](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-65-fresh-alarm-snap-off.jpg) · [Macのメニュー実装](../../apps/desktop/src/editors/WaveEditor.cpp#L576)
