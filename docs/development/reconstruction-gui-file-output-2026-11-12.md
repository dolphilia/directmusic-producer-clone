# GUI-06B AudioPathのBuffer別WAV収録

2026-11-12（日本時間）。原版同梱Help（D）のWave/MIDI Export ToolbarとFileOutputの図を基に、AudioPathに保存した効果からBufferごとに演奏を収録できるようにした。調査コミット `e48dba8d07ba373fe14b3741fbc44f5b54025c6b` にはツールバーの原版撮影（O）と、複数のBufferを選択名・連番で書き出すHelpの説明（D）がある。原版でのPCMの採取位置と実機収録は追試項目として残る。[原版のツールバー・Help](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#wavemidi-export-toolbar) · [旧Windows再構築版の複数Buffer検証](../../legacy/windows/docs/analysis/file-output-multi-contract.md)

## Mac版の操作と収録経路

- `View > Wave/MIDI Export Toolbar` の左側でWAVの名前を指定し、`Start WAV Capture` を押す。`Automatic` は再生中のPrimary AudioPath、停止中は選択したPrimaryに適用されるAudioPathにFileOutputがあれば、選択名から `Stems.wav`、`Stems1.wav` のように生成する。FileOutputの設定がない場合は出力ミックスを収録する。開始ボタンの右クリックで `Mix Output` または `AudioPath FileOutput` を選べる。
- 直接接続Bufferを文書のPort／Route順に一度ずつ数え、Sendで到達するMix-inを続ける。各WAVはFileOutput位置での信号を収める。直前までのDSPと上流からのSendを反映し、そのBufferの最終音量・パンおよび出力段のリミッターを適用する前に取り出す。Bandのパンは音源側で反映済み。出力はデバイスのサンプルレートでステレオ16-bit PCMとする。
- Mac側の選択（I）として、開始時のAudioPathの設定を収録終了まで使う。別のAudioPathで鳴る音、独立試聴、クリック音は既存の出力ミックスで収録できる。FileOutputのWAVは対応するBufferが無音の間も同じフレーム数を進める。楽曲のStopや自然終了とWAVの停止は独立する。
- 出力名を開始前にすべて調べ、衝突を報告する。ファイル書き込みはcallback外で行い、停止時にすべてのWAVを確定する。確定中に連番の出力先を別の処理が作った場合は、そのファイルを保持し、同じ操作ですでに確定した出力を取り消す。FileOutputの設定が読めても未接続などで収録できない場合は理由を表示する。

## Releaseでの照合

AudioPath Designerで保存した合成Projectの作業コピーを、macOS 15.6.1のReleaseアプリの別プロセスで開いた。48 kHzのCore Audioデバイスで、停止中の `Automatic` から収録を始め、同じSegmentを2回先頭から再生した。1回目の自然終了後も収録が続き、2回目の終了後にWAVを確定した。右クリックで `Mix Output` に切り替え、同じSegmentを再度収録した。

| 出力 | 照合結果 |
| --- | --- |
| `Stems.wav` と `Stems1.wav` | ともに667,648 frames。Segment開始位置は収録内の196,096と506,368 frames。開始から0〜23,999 framesは2本目の右ch、24,000〜71,999 framesは1本目の左ch。収録開始からの無音、演奏間の無音と自然終了後の無音を含めて独立に計算し、最大int16誤差は両方1 |
| `Mix.wav` | 155,648 frames。開始位置1,024からの96,000 framesは前回の範囲書き出しと全バイト一致。残りは無音 |
| 文書とcallback | DLS 216,000 frames、ルート欠落0。Project、Segment、AudioPath、DLSのSHA-256は入力4ファイルとも一致 |

Debug／ReleaseのCTestは各141件、core ASan／UBSanは140件成功。既存の `transport_audio_path` でReverbとSendの後段、Buffer最終ゲインの手前、別AudioPathの分離、callbackの動的確保0件を確認した。`wave_capture` では逆順ルート・共有Buffer・Send先への連番、未接続時の扱い、別処理による連番衝突と全出力の再試行を確認した。Release実機では保存済みの直接接続2バッファで収録した。音響録音・聴取はR0-04で扱う。[AudioPathの合成入力の来歴](reconstruction-gui-audiopath-designer-2026-11-12.md) · [独立照合スクリプト](../../local/evidence/gui06b-file-output/verify.py) · [数値と入力のハッシュ](../../local/evidence/gui06b-file-output/verified.json) · [Core Audioの記録](../../local/evidence/gui06b-file-output/monitor.json)
