# UIF-09-04　S3のBand・DLS・Wave

UIF-09-04を受け入れた。固定した展開済みarm64 Releaseで、Bandの割り当て、条件付きDLSの試聴、Wave配置の保存と別起動を確認した。移動後のWave PCMは48 kHzと44.1 kHzで独立計算と一致し、48 kHzの範囲WAVは別起動の演奏収録とも一致した。Release CTestは147件成功した。[独立照合結果](../../local/evidence/ui-fidelity/UIF-09-04/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-09-04/ctest-release.log)

## 原版と比較入力

O。SEG-09の図64はSequenceの楽器欄から開いたBand0のPChannel一覧とPan／Volume格子。図67はPChannel 1のPropertiesとPan R29・Vol 92。UI07の図09は追加したInstrumentがTreeに並び、波形画面のToneが8 kHz・16-bit・mono・800 samples。D。同梱Helpの図05・06ではWaveの参照先・Start／End／Length・Samples・ロック、およびLoopの両端が見える。本文と5図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[Bandの図64](../../legacy/windows/docs/analysis/original-gui/figures/timed-64-band-from-part.jpg) · [図67](../../legacy/windows/docs/analysis/original-gui/figures/timed-67-band-ch1-properties.jpg) · [DLSの図09](../../legacy/windows/docs/analysis/original-gui/figures/dls-archive-09-instrument-created.jpg) · [Waveの図05](../../legacy/windows/docs/analysis/original-gui/figures/wave-help-05-item-wave-tab.gif) · [Loopの図06](../../legacy/windows/docs/analysis/original-gui/figures/wave-help-06-item-loop-tab.gif) · [原版資料のハッシュ](../../local/evidence/ui-fidelity/UIF-09-04/original.sha256)

L。R7で保存した `S3 Study.pro` とHost、DLS、WVP、取込元WAVの5ファイルを作業用と無編集対照に複製した。1280 ptでBand・DLS・Waveを開き、900 ptの別プロセスで復元と再演奏を行った。演奏と範囲書き出しはR7との比較用にStandard Stereoを指定した。[R7保存版の検査](../../local/evidence/ui-fidelity/UIF-09-04/r7-input-check.txt) · [無編集対照のSHA-256](../../local/evidence/ui-fidelity/UIF-09-04/r7-control.sha256) · [評価条件の設定](../../local/evidence/ui-fidelity/UIF-09-04/initial.settings)

## BandとWave配置

Sequence Partの楽器メニューからBand0を開いた。PChannel 1、Volume 100、Panの表示R1・保存値64を確認した。Assign DLSでConditional CollectionとConditional Instrumentを確認し、Escで閉じた。HostのBandチャンクとCollection GUIDは保存前後で一致した。900 ptの別起動でも同じPChannelと音量を確認した。原版の図67は別の楽器・音量で、比較したのは入口と項目。Macの割り当てダイアログとネイティブ枠は原版と異なる。[Bandウィンドウ](../../local/evidence/ui-fidelity/UIF-09-04/band-opened.jpg) · [DLS参照](../../local/evidence/ui-fidelity/UIF-09-04/band-dls-reference.jpg) · [別起動のBand](../../local/evidence/ui-fidelity/UIF-09-04/reopen-band.jpg)

HostのWave Partを展開し、レイヤーaのToneを選んでF11を開いた。時計時刻で開始750 ms、終了850 ms、Length固定100 ms。850 msの入力後にApplyせず閉じると、元の時刻が保持された。再入力してApply PlacementとSave Projectを実行すると850〜950 msになった。ループ80〜229 samples、−9 dB、Variation 1・2、Offset 0、Toneの参照GUIDは保持した。保存値のStartは7,500,123から8,500,000へ変わり、桁は100 ns単位。今回の入力はms単位のため、旧値の小数ms部分は持ち越さなかった。[確定前の再表示](../../local/evidence/ui-fidelity/UIF-09-04/wave-before-apply.jpg) · [Apply後](../../local/evidence/ui-fidelity/UIF-09-04/wave-applied.jpg) · [Loop](../../local/evidence/ui-fidelity/UIF-09-04/wave-loop.jpg) · [Performance](../../local/evidence/ui-fidelity/UIF-09-04/wave-performance.jpg) · [別起動のWave](../../local/evidence/ui-fidelity/UIF-09-04/reopen-wave.jpg)

RIFFの `waih` は物理Startだけが変わり、設計用 `wvcu` にレイヤーと既存ループ端点が明示された。PROの差はHost参照のFILETIMEとサイズ。DLP・WVP・取込元WAVのSHA-256は入力と一致し、DLSの3条件式とPCM、Waveの保存PCMを保持した。再演奏と書き出しの後も保存済み5ファイルのSHA-256は一致した。[保存後のハッシュ](../../local/evidence/ui-fidelity/UIF-09-04/input-saved.sha256) · [RIFFの独立照合](../../local/evidence/ui-fidelity/UIF-09-04/verify.py)

## DLS試聴と通常再生

L。MIDI 60でMac Software Synthesizerは330 Hz、44.1 kHz QAは550 Hzだけが出た。両方とも48 kHz／256 framesのCore AudioでDLSを24,719 frames処理した。44.1 kHz QAのままRegion 1を選ぶと条件偽、Region 3は解決不能と表示された。それぞれAudition後の0.6秒以上で非ゼロ・DLS・Wave出力は増加せず、収録の発音は二つだけだった。44.1 kHz QAを別起動で復元すると、550 Hzの発音区間は前回とバイト一致した。[内蔵出力のプロファイル](../../local/evidence/ui-fidelity/UIF-09-04/dls-native-profile.jpg) · [偽のRegion](../../local/evidence/ui-fidelity/UIF-09-04/dls-condition-false.jpg) · [解決不能のRegion](../../local/evidence/ui-fidelity/UIF-09-04/dls-unresolved.jpg) · [初回の試聴WAV](../../local/evidence/ui-fidelity/UIF-09-04/output/S3%20Auditions.wav) · [別起動の試聴WAV](../../local/evidence/ui-fidelity/UIF-09-04/output/S3%20Reopened%20Audition.wav)

同じ44.1 kHz QAの表示でHostを先頭から通常再生した。48 kHzの実出力に合う330 HzのRegionを使い、DLS 15,719 framesとWave 4,800 framesを処理して2.000秒で自然終了した。保存済みHostの0〜3,072 tickを48 kHzと44.1 kHzで書き出すと、48 kHzは330 Hz、44.1 kHzは550 Hz。770 Hzは両方で検出されなかった。48 kHzの演奏収録と範囲WAVは開始位置を合わせた96,000 framesがバイト一致した。[Core Audio診断](../../local/evidence/ui-fidelity/UIF-09-04/host-ended.json) · [演奏WAV](../../local/evidence/ui-fidelity/UIF-09-04/output/S3%20Host.wav) · [48 kHzの範囲WAV](../../local/evidence/ui-fidelity/UIF-09-04/output/saved-48.wav) · [44.1 kHzの範囲WAV](../../local/evidence/ui-fidelity/UIF-09-04/output/saved-441.wav)

## PCMとR7との差

Toneの保存PCM、ループ、減衰、BandのPan／Volumeから線形補間して求めた左右PCMが、48 kHzのフレーム40,800〜45,599（4,800 frames）と44.1 kHzの37,485〜41,894（4,410 frames）で全サンプル一致した。両レートでDLSとWaveの間、およびWave終了後は無音だった。48 kHzのWave区間は移動前のR7とバイト一致した。[保存済みTone](../../local/evidence/ui-fidelity/UIF-09-04/input/Tone.wvp) · [PCM計算](../../local/evidence/ui-fidelity/UIF-09-04/verify.py)

同じ編集前の入力を48 kHzで出力してR7と比較した。差はDLSのNote Offとなる15,000フレームから15,718までの716フレームに限られた。R7のPCMの量子化を考慮して直線減衰をUIF-05-25の−96 dB傾斜へ置き換えると、現行の左右PCMを最大1 LSBの差で説明できた。DLSの開始とWaveの元の配置はR7と一致した。今回の観測はアプリのCore Audio callbackとWAV。原版の条件評価との比較、音響録音・聴取、物理MIDIは未検証。[R7の範囲WAV](../../local/evidence/r7-dls-transport/output/S3.wav) · [現行の無編集対照WAV](../../local/evidence/ui-fidelity/UIF-09-04/output/control-48.wav) · [EG1 Releaseの変更](ui-fidelity-uif-05-25-2026-11-14.md)

次は同じ候補でUIF-09-05のS4 Style・和声を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-09-統合と引継ぎのケース)
