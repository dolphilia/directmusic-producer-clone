# UIF-05-29 DLS内のWaveのInfoとCompression/Streaming

## 原版の観測

O。原版2枚を目視した。Infoは左にSubject・Authorと読み取り専用のSample Rate・Sample Size・Length、右にCopyright・InformationとEdit GUIDを置く。値は44,601 Hz・16-bit・81,438サンプル。Compression/StreamingはCompressedオフ、TypeはCCITT A-Law、AttributesはNo valid compression。File Sizeは162,876 bytes、Compression Ratioは1:1.000000。Decompressed Startは0、下段はStreamingとDon't pre-rollがオフで、Read Ahead 500 msと22,000 samplesが灰色で表示される。[原版のInfo](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-72-wave-info.jpg) · [原版のCompression/Streaming](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-73-wave-compression-streaming.jpg)

## 修正と照合

L。InfoをCollection内のWaveに接続し、PCM形式をDLPから読み出した。4つのメタデータはWaveのUNFOに保存し、既存のINFOも読み取る。Edit GUIDは同じWaveの識別子を編集する。Waveのチャンク長が変わる場合はプール内の参照位置を更新する。形式の回帰試験で既存のINFO、Unicode保存、Wave GUID、PCM、別のWaveへの参照とCollection GUIDを照合した。[Infoパネル](../../apps/desktop/src/editors/ProducerProperties.cpp#L2357) · [DLP編集](../../modules/formats/src/dls_edit.cpp#L340) · [形式の回帰試験](../../tests/dls_edit_tests.cpp#L83)

L。Compression/Streamingでは非圧縮PCMのバイト数と圧縮比を表示する。MacはDLS Waveの圧縮・ストリーミングを扱わないため、原版で操作できそうに見えるType・Attributesも含めて操作を無効にした。Read Aheadのサンプル数は原版の表示に合わせて整数kHzから求める表示上の近似。Selectionの数値欄とLock、TransportのWave名は引き続き保留。[Compression/Streamingパネル](../../apps/desktop/src/editors/ProducerProperties.cpp#L2427) · [圧縮タブ](../../local/evidence/ui-fidelity/UIF-05-29/tabs-compression.jpg)

L。Releaseの1280／900 ptでInstrumentのEditからWaveを開き、F11、両タブへの移動、プロパティを閉じてF11で開き直したときのC5とLoop End 52,373を照合した。1280 ptで左右キーの切替とEdit GUIDの取消し、900 ptでSubjectに `Ocarina 比較` を入力して保存し、別プロセスで復元した。保存差分はWaveのSubjectチャンクと、それを含むチャンクの長さ欄だけだった。PCMとPRO・SGPは全バイト一致し、編集しない試行のDLPも全バイト一致した。[1280 ptのInfo](../../local/evidence/ui-fidelity/UIF-05-29/tabs-info.jpg) · [900 ptのCompression/Streaming](../../local/evidence/ui-fidelity/UIF-05-29/narrow-compression.jpg) · [別起動後のSubject](../../local/evidence/ui-fidelity/UIF-05-29/reopen-info.jpg) · [RIFFの検証結果](../../local/evidence/ui-fidelity/UIF-05-29/verification.json)

Infoと非圧縮Waveの表示・操作を修正して受入。Release CTest 145件成功。次はProjectの保存確認と閉鎖後のViewを照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-29/ctest-release.log)
