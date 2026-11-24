# UIF-05-23 3周波数の試験PCMと両方式のProjectを用意する

## 原版の観測

O。DirectMusic Producer 5.3.0.900のForwardとLoop and Releaseの試験Projectの画像を1枚ずつ目視した。どちらも先頭で停止し、Elapsed／Offsetが0.000／0.000秒、120.00 BPM、x100%、4/4の5小節を表示する。Oboeと表示されたPChannel 1にOcarinaが割り当てられ、C7の一つ上に青い3ノート、Bands行の先頭にDLS Note Offがある。両画像の青いノートの開始・終了画素も同じだった。[原版の試験方法](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#note-off-後に出る-pcm-の区間) · [Forward](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-49-probe-forward-notes.jpg) · [Loop and Release](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-57-probe-release-notes.jpg)

## 試験PCMと作業用Project

D。資料の44,601 Hz・16-bit・mono、81,438フレームを使い、次の3区間のPCMを生成した。各区間は位相0の正弦波で、資料の周波数を小数第3位まで再現する整数周期を使った。原版の生成コードと入力PCMは手元にないため、振幅は試験用に16,384 LSBとした。生成と別に、完成WAVの正方向のゼロ交差から周期と周波数を照合した。[生成コード](../../local/evidence/ui-fidelity/UIF-05-23/prepare_probe.py) · [単体WAV](../../local/evidence/ui-fidelity/UIF-05-23/probe.wav) · [生成条件](../../local/evidence/ui-fidelity/UIF-05-23/probe.json)

| 区間 | フレーム範囲（終端を除く） | 周期数 | 周波数 |
| --- | --- | ---: | ---: |
| 冒頭 | 0〜29,198 | 283 | 432.293 Hz |
| ループ | 29,198〜52,374 | 357 | 687.028 Hz |
| ループ後 | 52,374〜81,438 | 739 | 1,134.054 Hz |

D。UIF-05-21／22の作業コピーのDLPでサンプルレート・バイトレートとPCMを差し替え、ForwardとLoop and ReleaseのProjectを別フォルダーに置いた。両DLPに入ったPCMは単体WAVと全バイト一致した。WaveとRegionのループ範囲は開始29,198、長さ23,176で共通。Region RootはC#7、Overrideはオンで、Instrument ArticulationのRelease保存値も共通で約1.200000秒だった。両DLPの差はRegionのループ種別を示す0起算の212バイト目（0／1）だけ。SGPとPROは両方式で全バイト一致し、PROの相対パスとBandのCollection GUIDから各フォルダーのDLPを参照した。ノートはいずれもMIDI 85・Velocity 100で、開始／長さの組は768／576、5,376／2,304、9,984／2,688 ticksだった。[ForwardのPRO](../../local/evidence/ui-fidelity/UIF-05-23/forward-main/FarmGameProject.pro) · [Loop and ReleaseのPRO](../../local/evidence/ui-fidelity/UIF-05-23/release-main/FarmGameProject.pro) · [照合結果](../../local/evidence/ui-fidelity/UIF-05-23/verification.json)

## macOS Release版との照合

L。Retina 2×の1280／900 pt（2560×1656／1800×1656 px）で両Projectをそれぞれ新しいプロセスで開いた。DLS子窓を閉じ、TreeのSegment1.sgpをダブルクリックして子窓を最大化すると、保存した鍵盤の位置（スクロール値35）でOcarinaのC#7の3ノートが表示された。4通りとも、ノートの横位置・長さ、DLS Note Off、停止時の先頭位置とElapsed／Offset 0.000／0.000秒が一致した。原版とMacで譜面の先頭から5小節を同じ幅に換算すると、各ノートの開始位置の差は譜面全幅の0.6%未満。MacにはPart・Snap・PChannelの操作行があり、試験用Project TreeはDLPとSegmentだけを収めている。[Forward 1280 pt](../../local/evidence/ui-fidelity/UIF-05-23/forward-main.jpg) · [Forward 900 pt](../../local/evidence/ui-fidelity/UIF-05-23/forward-narrow.jpg) · [Loop and Release 1280 pt](../../local/evidence/ui-fidelity/UIF-05-23/release-main.jpg) · [Loop and Release 900 pt](../../local/evidence/ui-fidelity/UIF-05-23/release-narrow.jpg)

現行実装で試験素材の読み込み、3ノートの初期表示、各ファイルの保持を受入。Release CTestは145件成功した。今回は停止時の表示と入力の照合まで。次は両方式を先頭から再生して演奏WAVを採り、Note Off後のループ終端と3周波数を照合する。[操作記録](../../local/evidence/ui-fidelity/UIF-05-23/ax.json) · [試験前後の入力ハッシュ](../../local/evidence/ui-fidelity/UIF-05-23/input.sha256) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-23/ctest-release.log)
