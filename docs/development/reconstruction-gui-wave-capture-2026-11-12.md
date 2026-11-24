# GUI-04 演奏中のWAV収録

2026-11-12。R3-05のWave側を実装した。原版の全ツールバー表示には、空の出力先と無効な開始ボタンが写っている。同梱Helpは、演奏前に収録を開始すると無音も入り、手動で収録を止めるまで記録すると説明している。原版側の動的な収録は調査時の追試項目。[UI13の原版調査とHelp図](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#wavemidi-export-toolbar)

## 操作と実装

- View → Wave/MIDI Export Toolbarを表示し、`...` で `.wav` の出力先を指定する。`Start WAV Capture` で現在の出力を記録し、`Stop WAV Capture` で確定する。保存先の選択を取り消すと、直前の選択を保持する。既存のWAVを再利用する場合は収録開始時に置換を確認する。`Cancel Capture` は確定前の収録を破棄する。
- Core Audioへ渡すProducerの出力を、Primary、Secondary、プレビューを合成した後に取得する。出力デバイスのサンプルレートで16-bitステレオPCMを保存し、モノ出力は左右に複製する。オーディオcallbackでは固定長の262,144フレームのバッファへコピーし、別スレッドでWAVを組み立てる。デバイス停止・変更やバッファ超過時は収録を失敗として扱う。[Core Audioとの接続](../../modules/engine/src/audio_player.cpp) · [収録処理](../../apps/desktop/src/playback/WaveCapture.cpp)
- 一時ファイルを確定する直前まで、既存の出力は保持する。取り消しや保存失敗では一時ファイルを除去し、同じ出力先で再試行できる。通常終了時は進行中の収録を確定してからアプリを終了する。Fileの範囲WAV書き出しも共通のPCM書き込み処理を使う。両方が同じ出力先を同時に使う操作は拒否する。[WAVの書き込み処理](../../modules/formats/src/pcm_wave_output.cpp)

## Releaseでの検証

合成Project `Performance Capture` は、C3の持続音と1秒後に始まるWaveを持つPrimary `Host Mix`、別のWaveを持つSecondary `Cue Mix` で構成した。Apple SiliconのMacBook Pro内蔵出力を使用。Releaseビルドの検証用コピーをローカルで再署名し、別のUI設定で起動した。

| 操作 | 結果 |
| --- | --- |
| 出力先なし→選択取消し→指定 | 空の状態と取消し後に開始ボタンが無効。`Performance.wav` を指定すると開始できた |
| 停止中に収録開始→Primary→Secondary | 48 kHz、2 ch、16 bit、793,600 framesを出力。最初の194,048 framesは無音。PrimaryのSequenceは194,048、Waveは242,048、手動で重ねたSecondaryは398,848フレームから始まった |
| 演奏を止めてから収録を停止 | 演奏は602,112フレームで停止。音のリリース後にも190,769フレームの無音を記録し、収録ボタンを押して確定した |
| 同名出力の確認を取り消す→同名で再収録→Cancel Capture | 置換確認と収録中の取消しの両方で開始画面に戻った。最初に保存したWAVのSHA-256は一致した |
| 確定時に出力先をディレクトリと競合させる→再試行 | 置換失敗を表示し、競合先のマーカーと元のWAVを保持。一時ファイルは残らなかった。競合先を移動して再試行すると `Retry.wav` に225,792フレームを保存できた |

独立したPythonのWAV読取で全793,600フレームを確認した。合成素材の波形、音量、パン、発音・リリース時刻から左右のPCMを計算し、最大誤差はint16で1。Projectと子文書5ファイルは操作前後のSHA-256が一致。合成入力、callbackの時系列、WAV、独立検査の `check.py` と `audit.json` は `local/evidence/gui04-wave-capture/` にある。

Debug／ReleaseのCTest各130件、core ASan／UBSan 129件、`wave_capture` のcore TSanが成功した。新しいケースはバッファの折り返し、PCM順序とモノ出力、取消し、デバイス停止の通知、バッファ超過、確定失敗、再試行を検査する。範囲WAV書き出しとSMF入出力の既存試験も成功した。[WAV回帰試験](../../tests/wave_playback_tests.cpp)

検証したWAVはProducerの出力ミックスの記録。音響録音・聴取、実デバイスを切り替えながらの収録試験、AudioPathのバッファ別FileOutputは残る。次は同じツールバーに演奏MIDIの待機・停止と開始位置の設定を接続する。[GUI-04の受入条件](../plans/original-gui-fidelity-plan.md#gui-04の区切り)
