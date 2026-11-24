# 空のDLS CollectionからBand・Waveを作るS3の照合

2026-11-12（日本時間）。macOS arm64のReleaseで、GUI-05CのDLS作成とS3の保存・再演奏を通した。DLS Tree、依存条件、波形の比較元は原版5.3.0.900の過去撮影。Wave Trackの比較元は同梱Help。合成 `Tone.wav` は400 Hzの正弦波、8,000 Hz・16-bit mono・800 frames。最初の `S3 Study.pro` には60番の音符と埋め込みBand0を持つ `Host.sgp` だけを用意した。[DLSとWaveの原版観測](../../legacy/windows/docs/analysis/original-gui/ui-07-dls-wave-instrument.md) · [Wave Trackの原版Help](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track.md) · [初期Segmentの生成](../../local/evidence/gui05c-dls/fixture.cpp)

## Releaseで通した操作

1. New Filesで `S3 Collection` を作る。Treeの `Instruments` と `Waves` を表示した。`Instruments → Insert Instrument` を空の状態で選ぶと、`DLS Designer` が `Waves → Insert Wave...` を案内した。
2. `Waves → Insert Wave...` のファイル選択を一度取り消して、Toneが増えないことを確認した。同じ操作で `Tone.wav` を取り込み、TreeのToneをダブルクリックした。DLS窓のPCM Editで黒い連続波形、緑の開始線と青の終了線、`8000 Hz 16 bit Mono 800 samples` を確認した。
3. TreeからInstrumentを挿入し、`Instrument: 0, 0, 0` をダブルクリックした。Regionの鍵域・速度域はともに初期値0〜127、Waveのcueは0。鍵域を60〜64、Regionのサンプルループを開始80・長さ160 framesへ変更して試聴した。Macの既定値はBank 0／Program 0。原版記録のBank 1／Program 0は一例として扱った。
4. HostのPartの楽器欄からBand0を開き、PChannel 1に `S3 Collection / Instrument 1` を選んだ。CancelではPiano 1が残り、再入力後にOKで割当を確定した。Hostを再生し、DLSを発音した。
5. DLS内のToneから `Create Wave Document` で `Tone.wvp` を作り、Hostの第2拍に配置した。配置に音量−6 dB、ループ80〜229 frames（終端を含む）、Variationマスク `0x00000003` を保存した。配置の `Open Wave` で `Tone.wvp` へ戻り、Wave文書のPCMを50%に編集して試聴した。DLSのpool Waveとは別のファイルとして保存した。
6. Projectを保存して終了し、別プロセスで開いた。HostのBand割当とWave配置の音量・ループ・Variationを再読込し、`Open Wave` から `Tone.wvp`、DLS Treeからpool Waveを開き直した。Hostを先頭から演奏し、DLSとWaveを同じTransportで発音した。[別起動時のHost](../../local/evidence/gui05c-dls/02-reopened.png) · [再演奏のcallback](../../local/evidence/gui05c-dls/after-replay.json)

## 保存値・音声・欠落参照

DLPのPCMは入力WAVの全800サンプルと一致した。Regionはcue 0とループ80／160を持ち、pool Waveにはループを追加しなかった。WVPのPCMは全800サンプルで50%の整数切り捨てと一致した。Bandの `DMRF` はDLSのGUID、配置の `DMRF` はWVPのGUIDを指していた。配置はClock Timeで開始5,000,000、長さ1,000,000、source offset 0（100 ns単位）。[独立したRIFFとPCMの解析](../../local/evidence/gui05c-dls/verify.py) · [解析結果](../../local/evidence/gui05c-dls/verified.json)

48 kHzのCore Audio callbackでDLS 15,719 frames、Wave 4,800 framesを別々に確認し、自然終了後のエラー欄は空だった。書き出しWAVの96,000 framesを元PCM、2つのループ、音量、Pan、DLSのエンベロープから独立計算し、int16誤差は左右とも0だった。DLSの発音はframe 0から、Waveの発音はframe 24,000から。最終Releaseで書き出したWAVと先行Releaseの別起動時のWAVは全バイト一致した。[最終WAV](../../local/evidence/gui05c-dls/final.wav) · [再読込時の計測](../../local/evidence/gui05c-dls/after-replay.json)

`Tone.wvp` だけを入れずに複製したProjectでは、読込時に `Referenced Wave is not owned by this Project` を表示した。警告を閉じてもHostの配置は見え、閉じる前後でPRO・SGP・DLPのSHA-256は一致した。参照が欠けた配置から `Open Wave` を選ぶ追試は残る。[欠落時のSHA-256照合](../../local/evidence/gui05c-dls/missing-after.log)

Debug／ReleaseのCTestは各137件、core ASan／UBSanは136件成功した。`dls_edit` に、Waveなしでの挿入拒否、Treeと編集窓の共通の既定プログラム、Regionのcue保持の検査を加えた。Mac版はpool WaveをDLS窓のPCM Editで開く。独立WaveはWave窓で編集する。原版HelpのWave TrackのLayerとVariationボタン、項目Propertiesの4タブ、Source欄とEnd／Lengthのロックを照合する作業は継続する。音響録音・聴取は未実施。[回帰試験](../../tests/dls_edit_tests.cpp) · [GUI-05Cの残り](../plans/original-gui-fidelity-plan.md#専用エディターと統合の比較順)
