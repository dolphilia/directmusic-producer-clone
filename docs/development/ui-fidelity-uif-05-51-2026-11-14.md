# UIF-05-51 Forwardの単独試聴とStop Immediate

## 原版の観測

O。SfxCowのWaveをForward、Start 25,541、End 42,921、Length 17,381で試聴した。再生中の画像では緑線と青線の間に黒い位置線があり、左側はStop Immediateを示す。停止後に黒線は消え、緑のPlay From Startが復帰した。両画像の赤い選択カーソルは20,119。Windowsの調査記録では48 kHz出力の反復周期が394.13〜394.15 ms、ループ外の1.055〜1.135秒の波形との最大相関が0.255だった。原版の2枚を目視し、音声値は調査記録を参照した。[再生中](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-42-forward-preview-playing.jpg) · [停止後](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-43-forward-preview-stopped.jpg) · [原版の収録結果](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-editor-loop-options.md#loop-and-release-の保存と単独試聴)

## macOS Release版の照合

L。前ケースのForward入力と同じSfxCowを1280／900 ptの別プロセスで開いた。Wave Propertiesで3つの数値とForwardを確認し、波形の採取時はPropertiesと収録用ツールバーを閉じた。Play From Startで試聴し、両幅で緑・青の線の間を移動する黒線を3回採取した。左側のStop Immediatelyを押すと黒線が消え、Play From Startと右側の緑のPlayが復帰した。緑・青・赤の線は停止前後で同じ座標だった。Macの赤いカーソル位置は試験操作で1280 ptが51,907、900 ptが20,101となった。原版の左下はボタンの操作ヒントを表示し、今回のMac画像には試聴・収録の状態が表示された。MacのWave試聴中、右側はStop Waveと表示され、右側の停止操作は後続ケースで照合する。[1280 ptの試聴中](../../local/evidence/ui-fidelity/UIF-05-51/main-playing-1.jpg) · [900 ptの試聴中](../../local/evidence/ui-fidelity/UIF-05-51/narrow-playing-1.jpg) · [900 ptの停止後](../../local/evidence/ui-fidelity/UIF-05-51/narrow-stopped.jpg)

L。アプリのWave CaptureでCore Audio callbackのミックスを48 kHz・16 bit・ステレオPCMに収録した。両幅で元の冒頭と相関0.9999997、ループ内の4回の窓と相関0.9999925を確認した。周期は18,918出力フレーム、394.125 ms。44.1 kHzの元Wave 17,381サンプルに対応する。最後の有音サンプルは512フレームのcallbackブロック末尾で、その直後から通常幅は86,016フレーム、900 ptは85,504フレームが全て0だった。ループ外の参照区間との相関は探索範囲で最大0.241未満。クリックから停止までの遅延と音響録音・聴取はこのケースでは計測していない。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-05-51/main/Forward-preview.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-05-51/narrow/Forward-preview.wav) · [PCMと画面の照合結果](../../local/evidence/ui-fidelity/UIF-05-51/verification.json)

現行実装で受入。PRO・WVP・両SGPは両幅とも入力と全バイト一致。Release CTest 145件成功。次はLoop and Releaseの単独試聴と左側のStop Immediateを照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-51/ctest-release.log)
