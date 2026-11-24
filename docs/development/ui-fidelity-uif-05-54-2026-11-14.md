# UIF-05-54 Loop and Releaseの単独試聴とStop at Boundary

## 原版の観測

O。SfxCowのWave PropertiesでLoop and Releaseが選択され、Start 25,541、End 42,921、Length 17,381。再生中はループ内に黒線があり、右側のStop at Boundaryで停止した画面では黒線が消え、左右のボタンが緑の再生表示に戻った。緑・青のループ端と赤いSelection 20,119を保持した。停止後の1枚を新たに目視し、前に確認した再生中の画像を再参照した。音声は原版の調査記録を参照した。反復周期394.13 ms、再生開始から最後の有音区間まで2.474秒、ループ外の1.055〜1.135秒の波形との最大相関0.239。原版のクリック時刻は未計測。[試聴中の原版画像](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-45-release-preview-playing.jpg) · [右側ボタンでの停止後](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-52-release-boundary-stopped.jpg) · [原版の収録結果](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-editor-loop-options.md#loop-and-release-の保存と単独試聴)

## macOS Release版の照合

L。UIF-05-50で保存したSfxCowを1280／900 ptの別プロセスで開いた。Propertiesで方式と範囲を確認し、波形の採取時はPropertiesと収録ツールバーを閉じた。各幅で黒線をループ内の異なる3位置で採取した。縦棒付きの右側のStop at Boundaryを押すと黒線が消え、Play From StartとPlayが復帰した。緑・青の線と赤いカーソルは停止前後で同じ位置。Macの選択カーソルは両幅とも20,101。原版画像の左下にはボタンの操作ヒントがあり、Macの採取画像には試聴・収録の状態が表示された。[1280 ptのProperties](../../local/evidence/ui-fidelity/UIF-05-54/main-props.jpg) · [1280 ptの試聴中](../../local/evidence/ui-fidelity/UIF-05-54/main-playing-2.jpg) · [900 ptの停止後](../../local/evidence/ui-fidelity/UIF-05-54/narrow-stopped.jpg)

L。Core Audio callbackの出力ミックスを48 kHz・16 bit・ステレオPCMで収録した。両幅で反復周期は18,918フレーム（394.125 ms）。開始から約2.453／2.517秒、ループ内の14,288／17,360フレームを出力した時点で停止した。最後の有音フレームは512フレームのcallbackブロック末尾で、続く89,600／91,648フレームは全て0。停止の前後120 msでループ外の参照波形との最大相関は0.1628／0.1877で、この波形は検出されなかった。Loop and Releaseを左側で停止したUIF-05-52と、Forwardを右側で停止したUIF-05-53の各収録は、再生開始を合わせた共通区間でそれぞれ全サンプル一致した。クリックから出力停止までの遅延と音響録音・聴取は未計測。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-05-54/main/Release-boundary.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-05-54/narrow/Release-boundary.wav) · [PCMと画面座標の検証](../../local/evidence/ui-fidelity/UIF-05-54/verification.json)

現行実装で受入。両幅でPRO・WVP・両SGPは全バイト一致し、`smpl` と `wsmp` の方式1と同じループ範囲を確認した。Release CTest 145件成功。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-54/ctest-release.log)
