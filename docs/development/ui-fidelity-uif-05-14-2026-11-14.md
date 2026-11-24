# UIF-05-14 DLS CollectionからOcarinaを開く

## 原版の観測

O。DirectMusic Producer 5.3.0.900の `dlsrelease-05-collection-file.jpg` と `dlsrelease-07-instrument-open.jpg` を目視した。Project TreeのFarmGame.dlpをダブルクリックすると、空の作業領域のままFarmGameが選択され、その下にInstrumentsとWavesが現れる。Instrumentsを展開してOcarinaを開くと、最大化されたInstrument Editorの上段にDLS1の黄色い行、OCARINAのRegion矩形と鍵盤がある。中央にはMSB 0、LSB 1、Patch 0、Wave Ocarina、Root C#7、鍵域C6〜D#9、速度域0〜127、Note Overlap AllowedとUse Instrument Articulationのチェック、No Groupが見える。下段はVolumeの設定とグラフ。DLS1 Articulationはオンで、Vib LFOとFilterは灰色。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#instrumentregionwave-の入口) · [Collection](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-05-collection-file.jpg) · [Instrument Editor](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-07-instrument-open.jpg)

## macOS Release版の修正と照合

L。原版のFarmGame.dlpはcheckoutに含まれないため、同じBank／Patch、鍵域、Root、速度域、重なり設定とDLS1 Volumeを持つ合成DLSを作った。Ocarinaという名前のWaveは48 kHz・16 bit・monoの合成PCM 81,438フレームで、原版本文と同じForwardループのStart 29,198・Length 23,176を持つ。WaveのRootは60、RegionのRootは85。macOS 15.6.1、Retina 2×で、修正前はファイル行のダブルクリックでCollectionエディターが開き、ツリーの楽器名は `Instrument: 0, 1, 0`。楽器を開いても右の波形と下端の鍵盤を表示し、RegionとEnvelopeは別のページだった。[試験素材の生成](../../local/evidence/ui-fidelity/UIF-05-14/fixture.cpp) · [修正前の画面](../../local/evidence/ui-fidelity/UIF-05-14/baseline-instrument.jpg)

DLPファイル行からCollectionを展開し、Instrumentを名前とBank／Patchで表示する。楽器を開いた画面に、鍵盤に沿ったRegion矩形、InstrumentとRegionの設定、Volumeのグラフを上から並べた。設定は既存のDLS編集と履歴に接続した。Collection行またはDetailsから従来の管理画面を開ける。RegionのWave横のEditは従来のPCM Editを開く。[Project Treeと画面の切替](../../apps/desktop/src/Main.cpp) · [Instrument Editor](../../apps/desktop/src/editors/DlsEditor.cpp)

1280／900 ptの別プロセスで、DLP行をダブルクリックしてInstrumentsとWavesを確認し、Ocarinaをダブルクリックして子窓を最大化した。両幅でDLS1の矩形が鍵盤のC6〜D#9に対応し、Wave、Root、速度域、両チェック、DLS1 Articulation、Volumeの数値とグラフが同時に見えることを確認した。1280 ptでDetailsとWaveのEditを確認し、900 ptでRootをD7に変更して文書のUndoでC#7に戻した。無変更保存後のDLPとPROは入力と全バイト一致。RIFFを独立に読み、Bank／Patch、Region鍵域・速度域、Root、DLS1のVolume接続とPCMの長さを確認した。Release CTestは145件成功した。[1280 ptのCollection](../../local/evidence/ui-fidelity/UIF-05-14/main-file.jpg) · [1280 ptのEditor](../../local/evidence/ui-fidelity/UIF-05-14/main-instrument.jpg) · [900 ptのEditor](../../local/evidence/ui-fidelity/UIF-05-14/narrow-instrument.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-14/ax.json) · [独立照合](../../local/evidence/ui-fidelity/UIF-05-14/verification.json)

今回の入口、RegionとVolumeの初期表示を修正して受入。原版との差として、Spin、Audition Options、Articulationの追加スライダー、Pitch／Mod LFOの編集、レイヤー編集が残る。DLS1 Articulationは現行値の表示で、切替は未対応。画面の試聴・録音は今回の照合範囲外。
