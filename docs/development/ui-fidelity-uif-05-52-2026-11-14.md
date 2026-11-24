# UIF-05-52 Loop and Releaseの単独試聴とStop Immediate

## 原版の観測

O。SfxCowのLoop and ReleaseはStart 25,541、End 42,921、Length 17,381。Play From Startで単独試聴すると緑・青の端点の間に黒い位置線が現れ、左側のStop Immediateで停止すると消えた。赤い選択カーソル20,119と両端は同じ位置にあり、Transportは緑の再生ボタンへ戻った。Windows側の調査記録では反復周期が394.13 ms、ループ外の1.055〜1.135秒の波形との最大相関は0.271で、この波形は検出されなかった。原版の2枚を目視し、音声値は調査記録を参照した。[試聴中の原版画像](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-45-release-preview-playing.jpg) · [停止後の原版画像](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-47-release-preview-settled.jpg) · [原版の音声照合](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-editor-loop-options.md#loop-and-release-の保存と単独試聴)

## macOS Release版の照合

L。UIF-05-50で保存したSfxCowを1280／900 ptの別プロセスで開いた。Wave PropertiesのLoop and Release、開始・終了・長さを確認し、波形の採取時にPropertiesと収録ツールバーを閉じた。各幅で3回、緑線と青線の間の異なる位置に黒線を確認した。左側のStop Immediatelyを押すと黒線は消え、左右のTransportボタンが緑の再生表示へ戻った。赤いカーソルは両幅で20,101を維持し、緑・青の線も同じ座標だった。Macの採取画像の左下には試聴・収録状態があり、原版画像はマウスが乗ったボタンの操作ヒントを表示する。[1280 ptのProperties](../../local/evidence/ui-fidelity/UIF-05-52/main-props.jpg) · [1280 ptの試聴中](../../local/evidence/ui-fidelity/UIF-05-52/main-playing-2.jpg) · [900 ptの停止後](../../local/evidence/ui-fidelity/UIF-05-52/narrow-stopped.jpg)

L。Wave CaptureでCore Audio callbackの出力ミックスを48 kHz・16 bit・ステレオPCMで収録した。両幅の反復周期は18,918フレーム（394.125 ms）。元Waveと照合した4回の反復窓は相関0.9999925で、対応するループ内のサンプル数は17,381。再生開始を合わせると、前回のForward収録との共通区間は通常幅115,712フレーム、900 ptで113,152フレームがサンプル単位で一致した。

最後の有音サンプルは、ループの途中に当たる512フレームのcallbackブロックの末尾だった。以降は各90,624／88,576フレームが全て0。元Waveの1.055〜1.135秒の参照窓との最大相関は、収録中の探索で両幅0.2404未満、停止前後120 msの全候補位置では0.1628／0.1242で、参照波形は検出されなかった。クリックから停止までの遅延、音響録音と聴取は未計測。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-05-52/main/Release-preview.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-05-52/narrow/Release-preview.wav) · [数値と画面座標](../../local/evidence/ui-fidelity/UIF-05-52/verification.json)

現行実装で受入。PRO・WVP・両SGPは両幅で試験入力と全バイト一致し、WVPの `smpl` と `wsmp` に種別1と同じ範囲を確認した。Release CTest 145件成功。次はForwardの単独試聴を右側のStop at Boundaryで停止するケースを照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-52/ctest-release.log)
