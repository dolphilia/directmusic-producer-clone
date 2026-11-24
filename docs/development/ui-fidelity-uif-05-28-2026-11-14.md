# UIF-05-28 RegionのEditからCollection内のWaveを開く

## 原版の観測

O。原版の2枚を目視した。Instrument EditorのRegionにあるEditを押すと、子窓は「Wave: Ocarina」になり、Project TreeのWaves配下でOcarinaが選ばれる。波形は白地に黒、サンプルの後ろは灰色。Zoom 1:128で緑の開始線と青の終端線が見える。F11のWaveタブには減衰と調律、Root C5、Sample Length 81,438、Forward、Start 29,198、End 52,373、Length 23,176が並ぶ。[原版のWave](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-70-wave-edit-button.jpg) · [原版のWave Properties](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-71-wave-properties.jpg)

## 修正と照合

L。RegionのEditとWaves配下のWaveを開く操作から、既存のCollection内PCMを専用のWave表示に切り替えるようにした。作業領域を使って波形を表示し、既定を1 ptあたり128フレームとした。原版の画像に合わせ、各表示位置のサンプル値を黒線で結び、PCMの終端より右を灰色で表示する。下段に横スクロールと拡大・縮小を置き、Status Barに倍率とPCM形式を表示した。従来のPCM EditはCollectionノードを開き、ページ一覧から引き続き利用できる。[波形描画](../../apps/desktop/src/editors/DlsEditor.cpp#L86) · [TreeとPropertiesの更新](../../apps/desktop/src/Main.cpp#L3530) · [既存PCM Editへの入口](../../local/evidence/ui-fidelity/UIF-05-28/pcm-legacy.jpg)

L。F11はCollection内のWaveを対象に浮動Wave Propertiesを開く。Waveタブに減衰と調律、Root Note、Loop、Forward／Loop and Release、Start／End／Lengthを配置し、既存のWaveサンプル編集に接続した。Endは最後のサンプルを含む。Info、Compression/Streaming、Selectionの数値欄とLockは後続の照合に残す。比較中のTransportは既存のPrimary Segmentを表示しており、原版はWave名を表示する。[Waveタブ](../../apps/desktop/src/editors/ProducerProperties.cpp#L2230) · [1280 ptのWave Properties](../../local/evidence/ui-fidelity/UIF-05-28/main-properties.jpg) · [900 ptのWave Properties](../../local/evidence/ui-fidelity/UIF-05-28/narrow-properties.jpg)

L。1280／900 ptの別プロセスで、Wave名とTree、Zoom 1:128、44,601 Hz・16-bit・mono・81,438サンプル、WaveのC5／Forward、Start 29,198／End 52,373／Length 23,176を確認した。原版の緑／青の線は波形先頭から228／410 px。Macでは両幅ともRetina画像で458／820 pxで、表示倍率に換算すると原版の位置との差は1 pt以内だった。1280 ptで1:64へ拡大して1:128に戻し、900 ptでEndを52,374に変更するとLengthが23,177になり、元に戻すと23,176を復元した。Instrumentに戻るとRoot C#7を表示した。ファイルの独立照合でRegion種別1、Wave種別0、PCMのハッシュを確認し、保存後のDLP・PRO・SGPは入力と全バイト一致した。[1280 ptの波形](../../local/evidence/ui-fidelity/UIF-05-28/main-wave.jpg) · [900 ptの波形](../../local/evidence/ui-fidelity/UIF-05-28/narrow-wave.jpg) · [拡大](../../local/evidence/ui-fidelity/UIF-05-28/main-zoom.jpg) · [終端の増加](../../local/evidence/ui-fidelity/UIF-05-28/narrow-end-increased.jpg) · [検証結果](../../local/evidence/ui-fidelity/UIF-05-28/verification.json)

Editの遷移、波形とループ線、WaveのRoot・ループ値を修正して受入。Release CTest 145件成功。次はInfoとCompression/Streamingを照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-28/ctest-release.log)
