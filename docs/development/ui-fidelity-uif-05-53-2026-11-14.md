# UIF-05-53 Forwardの単独試聴とStop at Boundary

## 原版の観測

O。SfxCowのForwardをPlay From Startで試聴すると、緑・青の両端間を黒線が移動する。右側の停止ボタンは縦棒付きの赤い四角。右側を押して停止した画像では黒線が消え、緑の再生ボタンに戻り、Loop 25,541〜42,921とSelection 20,119を保持した。今回新たに目視した画像は `waveoptions-50-forward-boundary-stopped.jpg`。再生中の `waveoptions-42-forward-preview-playing.jpg` を再参照した。原版の音声値は調査記録を参照した。周期は394.10〜394.15 ms、開始から最後の有音区間まで2.479秒、ループ外の1.055〜1.135秒の波形との最大相関は0.239。クリックから停止までの原版の時間は未計測。[試聴中](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-42-forward-preview-playing.jpg) · [右側ボタンでの停止後](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-50-forward-boundary-stopped.jpg) · [原版の収録結果](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-editor-loop-options.md#loop-and-release-の保存と単独試聴)

D。配布版の `Conductor.dll` と `DLSDesigner.ocx` を実行せず調べた。Conductorの停止処理はTransportの仮想関数表の +0x10 に停止方式の引数を渡す。WaveのRTTIが示す `CWaveNode` の `IDMUSProdTransport` の当該関数（0x454306）は、方式の引数を参照せず、Waveの停止処理（0x44683a）へ進む。原版の単独Waveでは左右が同じ停止処理に入る根拠とした。[配布バイナリのハッシュと命令の抜粋](../../local/evidence/ui-fidelity/UIF-05-53/reference/stop-excerpts.txt)

## macOS Release版の変更と照合

L。修正前の右側は赤い四角だけで、操作名はStop Waveだった。単独Waveの試聴中も既存の縦棒付き停止アイコンとStop at Boundaryの操作名を表示するよう変更し、View → Transportの同名コマンドも単独Waveの停止処理に接続した。ツールバー右側とメニューから停止できることを確認した。[修正前後のアイコン](../../local/evidence/ui-fidelity/UIF-05-53/transport-comparison.png) · [変更箇所](../../apps/desktop/src/Main.cpp#L6157) · [Transportメニュー](../../local/evidence/ui-fidelity/UIF-05-53/main-menu.jpg)

L。1280／900 ptの別プロセスでForwardを開き、右側をクリックして停止した。各幅で黒線をループ内の3位置で採取し、停止後は線が消え、Play From StartとPlayが復帰した。緑・青の線と赤いカーソルを保持した。波形採取時はPropertiesと収録ツールバーを閉じた。Macの赤いカーソルは20,101、原版画像は20,119。Macの状態表示は試聴・収録を示し、原版の左下にはボタンの操作ヒントが出る。[1280 ptの再生中](../../local/evidence/ui-fidelity/UIF-05-53/main-playing-2.jpg) · [900 ptの停止後](../../local/evidence/ui-fidelity/UIF-05-53/narrow-stopped.jpg)

L。Core Audio callbackのミックスを48 kHz・16 bit・ステレオPCMのWAVで収録した。両幅で周期18,918フレーム（394.125 ms）。最後の有音サンプルは開始から約2.443／2.421秒で、ループ内の13,776／12,752フレーム目まで出力して512フレームのcallbackブロック末尾で止まった。収録の残り92,160／88,576フレームは全て0。停止前後120 msを全候補位置で調べ、ループ外の参照波形との最大相関は0.1411／0.1444だった。共通区間のPCMは前回の左側停止の収録と全サンプル一致した。クリック要求から停止済み画面の採取完了までは458／439 msで、画面採取の時間を含む。クリックから音が止まるまでの遅延とスピーカー出力の録音・聴取は未計測。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-05-53/main/Forward-boundary.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-05-53/narrow/Forward-boundary.wav) · [PCM・座標・計時の検証](../../local/evidence/ui-fidelity/UIF-05-53/verification.json)

修正して受入。試験後のPRO・WVP・両SGPは両幅とも入力と全バイト一致。Release CTest 145件成功。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-53/ctest-release.log)
