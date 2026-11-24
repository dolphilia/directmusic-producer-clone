# UIF-04-49 FileOutputでの収録成功

| 原版画像（O、1280×752 px） | 目視した状態 |
| --- | --- |
| `out-101-ascii-start.jpg` | 停止中にWave収録を開始。外部APFarm1と `out-ui13-ascii.wav` が表示され、Waveアイコンは赤。警告は出ていない。 |
| `out-106-wave-sfxcow-record.jpg` | SfxCowの収録用ファイル名を1行で表示。Waveアイコンは赤、Primaryは緑の開始表示。 |
| `out-108-wave-sfxcow-ended.jpg` | 自然終了の記録。Wave側はファイル名と赤いアイコンを保持。この静止画のTransportには「Stop Immediately」のツールチップが残る。 |
| `out-109-wave-sfxcow-stop.jpg` | Waveの手動停止後。Wave欄は空、アイコンは灰色。Primaryは開始表示、カーソルは先頭。Elapsedは1.451秒。 |

原版の本文では、外部APFarm1でWave収録を開始し、Play From Start、自然終了、Wave側の手動停止の順に操作した。収録のタイミングは本文と4枚を合わせて判断した。演奏ありのWAVは22,050 Hz・16 bit・ステレオ、146,169フレームで左右同一。演奏なしのWAVは同じ形式で173,974フレーム、全サンプルがゼロ。原版素材と収録WAVのPCMは本文の測定値を参照した。Windowsの作業フォルダーにある実ファイルはMac側のチェックアウトから取得できなかった。[原版の収録手順とPCM](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#収録に成功した経路)

L。macOS 15.6.1、Retina 2×のReleaseを1280×828 ptと900×828 ptで操作した。UIF-04-47の外部FileOutput Study.aupを選び、埋め込みをオフにしたShort Wave.sgpを使った。Wave TrackはPChannel 12。素材はUIF-04-45で作った44.1 kHz・16 bit・モノラルのShort Tone.wvp。ファイル名はASCIIのみで、Macの48 kHz Core Audioデバイスを使った。[素材の生成条件](ui-fidelity-uif-04-45-2026-11-13.md) · [外部経路の保存条件](ui-fidelity-uif-04-47-2026-11-13.md)

変更前も自然終了後に収録が続き、手動停止で空欄に戻った。長いファイル名は2行に折り返し、収録中にCancel Captureボタンが追加されて行の幅が伸びた。変更後は原版と同程度の102 ptの名前欄で1行に収め、長い名前は右端で切り、フルパスはツールチップとアクセシビリティに保持した。Wave側の取消しは収録ボタンの右クリックまたはShift+F10のメニューへ移した。Wave収録による行幅の変更はなくなった。MacのStatus Barの収録時間と保存結果、文字とタイトルバーの差は残る。[原版の開始欄](../../local/evidence/ui-fidelity/UIF-04-49/original-start-toolbar.png) · [原版の終了欄](../../local/evidence/ui-fidelity/UIF-04-49/original-stop-toolbar.png) · [Macの変更前後](../../local/evidence/ui-fidelity/UIF-04-49/toolbar-comparison.jpg)

両幅で停止中に収録を開始し、演奏中と約1.450秒の自然終了後もファイル名と赤いアイコンが残ることを確認した。Core Audioの収録フレームは自然終了後も増え、手動停止で初めてWAVが確定した。名前欄は空、Waveボタンは灰色で無効、Primaryの位置は先頭へ戻った。900 ptでは無演奏の収録を確定し、別の試行を右クリックのメニューから取り消した。取り消したWAVも一時ファイルも残らなかった。PRO、SGP、AUP、WVPは入力と全バイト一致した。[通常幅の再生中](../../local/evidence/ui-fidelity/UIF-04-49/main-playing.jpg) · [狭幅の自然終了](../../local/evidence/ui-fidelity/UIF-04-49/narrow-ended.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-04-49/ax.json)

| MacのFileOutput WAV（48 kHz・16 bit・ステレオ） | PCMの確認 |
| --- | --- |
| 変更前・演奏あり | 478,720フレーム。 |
| 変更後1280 pt・演奏あり | 318,976フレーム。 |
| 変更後900 pt・演奏あり | 523,776フレーム。 |
| 変更後900 pt・無演奏 | 313,344フレーム。すべてゼロ。 |
| 最終Releaseの900 pt・再演奏 | 314,368フレーム。 |

演奏ありの4本は左右同一で前後に無音があり、開始位置を揃えた発音区間は全バイト一致した。44.1 kHzの素材を48 kHzに線形補間し、中央パンのゲインを適用した値との相関は0.9999999981、最大差はint16で0.500。収録全長は操作間隔で変わる。原版の22.05 kHzとMacの48 kHz、SfxCowと合成素材の差があり、原版とのサンプル単位の一致は未検証。音響録音・聴取は実施していない。[独立PCM検査とcallbackの測定値](../../local/evidence/ui-fidelity/UIF-04-49/verification.txt)

Release CTest 145件成功。UIF-04-49は修正して受入。UI13の実機操作記録の残り2枚は、Projectを閉じる際の保存確認と、開き直した後のViewで扱う。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-49/ctest-release.log)
