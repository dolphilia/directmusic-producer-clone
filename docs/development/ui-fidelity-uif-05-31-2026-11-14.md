# UIF-05-31 SfxCowの既存項目からWave文書を開く

## 原版の観測

O。`waveloop-11-existing-loop-before.jpg` ではClock TimeのSegmentを背景にWave Propertiesを開き、LoopオフでSamplesのStart 0、End 63,867、Length 63,868を灰色で表示する。`waveloop-12-wave-document.jpg` ではTreeの `SfxCow.wvp` 配下のSfxCowを選択すると、Segmentを表示したままTransportがSfxCowになり、Wave／Info／Compression/Streamingが見える。`waveloop-13-wave-editor.jpg` は子ノードから開いたWaveで、白地の黒い波形、中心線と端の点線、下段の横スクロールと拡大・縮小、Zoom 1:64と44,100 Hz／16-bit／mono／63,868 samplesを表示する。[Loopオフの項目](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-11-existing-loop-before.jpg) · [Treeの選択](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-12-wave-document.jpg) · [Waveエディター](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-13-wave-editor.jpg)

## macOS Release版の照合

L。原版のSfxCow PCMは手元の資料から取得できなかった。合成した44,100 Hz・16-bit・mono・63,868サンプルのWVPと、同じWaveを参照するClock Timeの項目1件を持つSGPを用意した。波形の振幅や個々のピークの一致は検証範囲外とした。RIFFを独立に読み取り、Waveと項目のループがともにオフで、項目の `waih` が0／0であることを確認した。[試験素材の生成](../../local/evidence/ui-fidelity/UIF-05-31/fixture.cpp) · [検証結果](../../local/evidence/ui-fidelity/UIF-05-31/verification.json)

L。項目のF11はSegmentを表示したまま浮動Wave Propertiesを開く。1280／900 ptでLoopタブの灰色の0／63,867／63,868、0秒と約1.448秒を照合した。時刻はMacの精度を保持する1欄表示が残り、原版はMin／Sec／Grid／Msに分かれる。浮動窓のタブ外形とApply／Revert／Open Waveにも差が残る。[浮動Propertiesの入口](../../apps/desktop/src/Main.cpp#L3836) · [通常幅のLoop](../../local/evidence/ui-fidelity/UIF-05-31/main-item-loop.jpg) · [900 ptのLoop](../../local/evidence/ui-fidelity/UIF-05-31/narrow-item-loop.jpg)

L。TreeからWVPを展開してSfxCowを選ぶと、Segmentを保ったままTransportの対象とF11の表示を切り替えた。子ノードを開くと `Wave: SfxCow` の波形と3タブを表示した。両幅で1:64、PCM形式、Root C5とLoopオフを照合し、1280 ptで1:32から1:64に戻し、900 ptで右矢印による4,569サンプルの横移動を確認した。従来のPCM編集とStreaming設定は波形の右クリックにあるWave Toolsから開ける。Selection欄とLock、試聴中の位置線、WVPのGUID編集とCompression/Streamingタブ内での設定は未照合または未接続。[Tree選択時](../../local/evidence/ui-fidelity/UIF-05-31/main-wave-props.jpg) · [1280 ptのWave](../../local/evidence/ui-fidelity/UIF-05-31/main-wave-overview.jpg) · [900 ptのWave](../../local/evidence/ui-fidelity/UIF-05-31/narrow-wave-overview.jpg) · [Wave Tools](../../local/evidence/ui-fidelity/UIF-05-31/narrow-tools.jpg)

L。1280 ptでTransportのPlay From Startから単独試聴し、48 kHzのCore Audio callbackでWave 69,516 framesと、SegmentのTransport Runが0のままであることを確認した。音響録音・聴取は未実施。両幅でWaveを閉じると親SegmentのTransport名と編集位置Offset 0.562秒が戻り、終了コードはともに0だった。無変更で閉じたPRO・SGP・WVPは入力と全バイト一致した。[Core Audio診断](../../local/evidence/ui-fidelity/UIF-05-31/main-monitor.json) · [親Segmentに復帰](../../local/evidence/ui-fidelity/UIF-05-31/main-return.jpg) · [操作の記録](../../local/evidence/ui-fidelity/UIF-05-31/ax.json)

Loopオフの表示、Wave文書を開く導線と親への復帰を修正して受入。Release CTest 145件成功。次はWaveの範囲選択と右クリックからのループ設定を照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-31/ctest-release.log)
