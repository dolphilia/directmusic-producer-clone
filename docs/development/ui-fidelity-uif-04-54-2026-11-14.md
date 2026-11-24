# UIF-04-54 Synth StatusのLatencyとMIDI/Performance Options

| 原版画像（O、566×350 px） | 目視した状態 |
| --- | --- |
| `meter-93-midi-performance-readback.jpg` | 左列にMIDI Input、Echo MIDI Input、Adjust Latency。55 msのスピン入力とSet to Default、Persist to all Audiopathsがある。右列にNumber of Voices 64、縦並びのSample Rate（22 kHzを選択）、Otherの欄に22050 Hz、Default SynthesizerにNot Specified (Use DirectMusic Default)、Download Status。右下にOKとCancel。 |

原版ではTransport Optionsの右端から開き、編集せずCancelで閉じた。同じ調査でSynth Statusは109〜118 msを表示し、同梱ヘルプは直近10秒の平均と説明する。設定画面の55 msとステータスの値は別の欄。原版の再計測は行っていない。[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#latency-と設定画面) · [原版の設定画面](../../legacy/windows/docs/analysis/original-gui/figures/meter-93-midi-performance-readback.jpg)

L。macOS 15.6.1、Retina 2×のRelease、親窓1280×828 ptと900×828 pt。前ケースの合成Projectを作業用に複製し、試験用の設定ファイルから起動した。変更前は860×439 ptのAlertWindowで、Sample Rateは自由入力のみ。変更後はネイティブタイトルの568×363 pt。2列の角形グループ枠、右下のOKとCancel、Number of VoicesとMIDI output offsetのスピン、11／22／44／48／96 kHzとOtherのラジオを原版に合わせた。Device Defaultを追加して保存値0を扱い、Other選択時だけHz欄を編集できる。Default SynthesizerはProducer PCM and built-in tonesの読み取り欄、Download Statusはロード済みPCMとAudioPathの表示とした。Core Audioの出力先とバッファ欄も配置した。[変更前](../../local/evidence/ui-fidelity/UIF-04-54/before-options.jpg) · [変更後](../../local/evidence/ui-fidelity/UIF-04-54/main-dialog.jpg)

| 操作 | Macでの確認 |
| --- | --- |
| 通常幅でTransport Optionsから開く | 64声、Device Default、実際の出力48 kHz／512 frames、MIDI output offset 0 ms。Synth Statusと設定画面はいずれもCore Audio出力遅延28.0 ms。 |
| スピン、Other、Set to Default、Cancel | 63声、offset 1 ms、Other 32000 Hzを入力。Set to Defaultでoffsetは0 msへ。Cancel後の再表示で64声とDevice Defaultに戻り、試験用設定ファイルは全バイト一致。 |
| 900 ptでキー操作とEscape | 44 kHzのラジオにフォーカスし、右矢印で48 kHzを選択。offsetに−17 msを入力してEscape。再表示で64声、Device Default、offset 0 msへ戻り、試験用設定ファイルは全バイト一致。 |
| Returnで確定し、別起動 | 2声、offset 17 ms、Device Defaultを復元。Nightの重奏ではCore Audio callbackが最大2声と非ゼロのDLS出力を記録。PRO、SGP 2本、DLPのハッシュは一致。 |

Macの28.0 msはCore Audioデバイスが報告した1346 samplesを48 kHzで換算した値。画面上の値はoffsetを0から17 msへ変更しても28.0 msだった。offsetはCore MIDI出力イベントの送出時刻に加える値。10秒平均、原版のDownload／Unload、Persist to all Audiopathsは今回の比較では差として記録する。サンプルレートの変更適用、物理MIDIの送出時刻、実音の録音・聴取は今回未検証。両幅の表示と取消しを修正して受入。Release CTest 145件成功。[通常幅](../../local/evidence/ui-fidelity/UIF-04-54/main-synth.jpg) · [狭幅](../../local/evidence/ui-fidelity/UIF-04-54/narrow-synth.jpg) · [別起動の設定](../../local/evidence/ui-fidelity/UIF-04-54/restart-options.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-54/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-54/verification.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-54/ctest-release.log)
