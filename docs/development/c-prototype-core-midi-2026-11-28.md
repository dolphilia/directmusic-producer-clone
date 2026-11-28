# C版プロトタイプのCore MIDI直接接続

2026-11-28（日本時間）。C版はJUCE出力とHAL出力の両方でCore MIDIを既定にした。従来経路は `--juce-midi` で選べる。起動時に `--midi-in NAME` と `--midi-out NAME` でポートを指定し、必要に応じて `--midi-echo` で試聴、`--midi-thru` で転送を有効にする。入出力にはCore MIDIのMIDI 1.0イベントリストを使い、既存エンジンのPChannel割り当て、時刻付きキュー、世代切替と消音を共用する。HALの `mHostTime` を出力ブロックの先頭時刻としてエンジンに渡す。送出時刻までのMIDIイベントはアプリのキューに保持し、停止や切断で破棄できる。Rust試作とC++デスクトップの既定はJUCE。

## 候補と実行条件

展開候補 `relocated-11` はProducer `ffebe547` に記録のソース差分を加え、[ANGLE接続で固定した依存](c-prototype-angle-2026-11-28.md#固定依存と展開候補)から増分ビルドしたmacOS arm64 Release。署名を検証し、ZIPを別の場所に展開して起動した。実行ファイルのSHA-256は `0c9db47306861ba236af2a0d6accc68abefb804c40ea6a3c72a203843e57f834`。CTestは157件全件成功した。 [ソース差分](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/source.patch) · [追加ソース](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/c-prototype-sources.tar.gz) · [バンドルのSHA-256](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/bundle.sha256) · [ビルド](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/build.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/ctest.log)

`Transport Study.pro` の `Stage` を、素材の相対配置を保持した試行別コピーで開いた。CPU描画、内蔵出力、48 kHzに固定し、Core MIDIの256／512 framesと、比較用のJUCE MIDIの512 framesを試した。別プロセスで仮想ソース・仮想宛先を作り、受信イベントをCore Audioのホスト時計のナノ秒に変換して記録した。Play・StopはGLFWウィンドウからSpaceで実行した。 [Projectと素材のSHA-256](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/stage-input.sha256) · [GUIと照合の手順](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/verify-native-midi.py) · [仮想ポートのソース](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/virtual-midi.c)

## 仮想ポートの送受信・停止・復帰

各試行で、Stageを開始・停止し、全16チャンネルにSustain Off、All Notes Off、All Sound Offが届いた。Stop後の観測区間で新しいNote Onは0、音声コールバックのピークは0だった。仮想ソースから時刻を付けたProgram Change、Channel Pressure、Pitch Bend、Note On、Expression、Note Offを送り、MIDI Thruの宛先で6件の値と順序が一致した。Timing Clock 1件は対象外として計数した。Core MIDIの両フレーム条件で、再生中にソースを削除して停止・消音を確認し、同じUnique IDで再作成すると再接続した。仮想宛先も削除して再作成し、再接続時の全チャンネルの消音と、同じアプリでの再演奏・停止を確認した。 [256 framesのアプリログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/hal-core-256.engine.log) · [256 framesの受信記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/hal-core-256.midi.csv) · [512 framesのアプリログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/hal-core-512.engine.log) · [512 framesの受信記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/hal-core-512.midi.csv)

Stage冒頭のPCMが閾値を超えた最初のフレームについて、HALコールバックの `mHostTime` とフレームオフセットから予定時刻を求め、仮想宛先に届いた先頭Note Onのパケット時刻と比較した。表の差はMIDIのパケット時刻からPCMの出力予定時刻を引いた値で、各条件2回の再生開始を測った。期限超過、外部レンダラー・HAL・MIDIキュー・Waveの欠落は、3試行のログでいずれも0だった。

| HALのブロック | MIDIの経路 | 先頭Note On − PCM出力予定時刻 | 仮想宛先の受信時刻 − パケット時刻 |
| --- | --- | --- | --- |
| 256 frames | Core MIDI | +0.826 ～ +1.165 ms | +0.289 ～ +0.337 ms |
| 512 frames | Core MIDI | +0.811 ～ +1.202 ms | +0.291 ～ +0.314 ms |
| 512 frames | JUCE MIDI | −0.528 ～ −0.136 ms | +0.279 ～ +0.287 ms |

Core MIDIのMIDI Thruは、仮想ソースが設定した時刻から仮想宛先のパケット時刻まで、256 framesで9.305～13.088 ms、512 framesで15.363～22.719 msだった。上の時刻照合はHALのPCM出力予定時刻を基準とする。実機の音響経路と物理MIDIの時刻は未検証。 [256 framesの照合結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/hal-core-256-check.log) · [512 framesの照合結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/hal-core-512-check.log) · [JUCE MIDIの照合結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-11/hal-juce-midi-512-check.log)
