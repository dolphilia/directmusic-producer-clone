# Mute Trackの上位PChannelへのRemap

2026-11-12（日本時間）。コミット `e48dba8` の原版調査（O）には、第2小節第2拍からPChannel 3を6に再割り当てし、保存・別起動で復元した記録がある。DirectMusic SDKの `DMUS_MUTE_PARAM` にも上位チャンネルへの例がある（D）。Producer Helpには下位チャンネルへの制限を示す記述もある。Macでは、画面で指定して保存した宛先を上下どちらにも適用する仕様（I）にした。原版調査で確認した範囲は画面と保存値。[原版のRemap操作と画面](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md) · [SDKのDMUS_MUTE_PARAM](https://documentation.help/DirectMusic/dmusmuteparam.htm) · [SDKのDMUS_IO_MUTE](https://documentation.help/DirectMusic/dmusiomute.htm)

グループが重なるSequenceのNote OnとControllerは、その時点の宛先へ送る。新しい音符は宛先のBandとDLSを使い、すでに発音した音符のNote Offは開始時のPChannelに送る。1回の照会で元のPChannelに設定された宛先を使う。制御SegmentのRemapも同じ規則で、別グループは従来どおり。Bandのプログラム変更は元のPChannelに保持し、Waveの既存の消音・配置経路も保持する。[Mute Trackの基本動作](reconstruction-r6-mute-2026-11-11.md) · [共有Mute](reconstruction-r6-shared-mute-2026-11-11.md)

## 更新候補での照合

固定JUCEからarm64 Releaseを新規構成し、ad-hoc署名を付けたZIPを展開して照合した。Apple M1 Pro／macOS 15.6.1のMacBook Proで、内蔵出力48 kHz／256 framesを使用した。[更新したZIP](../../build/r7-remap-distribution/DirectMusic%20Producer%20macOS%20arm64.zip) · [候補のSHA-256](../../local/evidence/r7-mute-remap/candidate.sha256) · [ソースのSHA-256](../../local/evidence/r7-mute-remap/source.sha256)

1. Mute TrackのPChannel 3のセルを右クリックしてRemapを開き、6を入力して取消しを確認した。続けて第2小節第2拍からの割り当てを確定し、Undo／Redo後にProjectを保存した。
2. 別プロセスで開き、Mute行の `6` とPropertiesの位置 `2:2:0`、Source PChannel 3、Destination 6を確認した。RIFFではtick 3840に0起点2→5、tick 6144に2→2が記録された。Segmentの他のトラックとDLSは元のバイトを保持し、Projectの変更はSegmentのファイルヘッダーに限られた。
3. 4秒の演奏をWAVとSMFに同時収録した。MIDI 60のNote On／OffはPChannel 3で3072／4608 ticks。Remap後の音符はPChannel 6の移調を使い、MIDI 72のNote On／Offは3840／5376 ticksだった。PChannel 3のProgram 0と6のProgram 1は、それぞれのチャンネルに残った。
4. 48 kHzのWAVでは左の元音色がframe 96,000〜143,999、右の宛先音色が120,000〜167,999。24,000 framesの重なりがあり、Remap前から鳴っていた音符は元の音色で終了した。開始位置を揃えた演奏収録、別プロセスの範囲WAV、PCMから独立に算出した期待値は192,000 frames全て一致した。Core Audioは発音区間72,000 framesを数え、4.000秒で自然停止した。[別起動の画面](../../local/evidence/r7-mute-remap/reopened.png) · [演奏WAV](../../local/evidence/r7-mute-remap/output/Remapped.wav) · [演奏SMF](../../local/evidence/r7-mute-remap/output/Remapped.mid) · [独立照合](../../local/evidence/r7-mute-remap/verified.json)

初回は合成素材の宛先に別プログラムを割り当てる処理が誤っていた。素材を修正し、Remap確定から保存、別起動、収録まで再実施した。従来の候補で同じ保存ファイルを再生すると、音声はRemapを設定する前のWAVと全バイト一致した。4トラックの旧S5例では差が対象の発音区間に収まり、R7のS5・S6と条件付きDLSの44.1 kHz書き出しは基準と一致した。[合成素材の生成](../../local/evidence/r7-mute-remap/fixture.cpp) · [照合スクリプト](../../local/evidence/r7-mute-remap/verify.py)

Debug／ReleaseのCTestは各144件、core ASan／UBSanは143件成功。局所・共有Muteの試験に上位宛先、DLS、移調、Note Off、グループ分離と処理中のメモリ確保・解放の検査を含めた。実音の録音・聴取と物理MIDI機器での送受信は未検証。[Release CTest](../../local/evidence/r7-mute-remap/ctest-release.log) · [Core Audio診断](../../local/evidence/r7-mute-remap/reopened.json)
