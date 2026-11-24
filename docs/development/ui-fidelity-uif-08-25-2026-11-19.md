# UIF-08-25　Farm DemoでNight中にCowを重ねる

原版の図19を目視し、Farm Demo実機資料は累計21/39点。macOS Releaseの1280／900 ptで、配布版FarmMusicのNight本体にCowを1回重ね、Cowの自然終了後も同じNightが続くことを確認した。Script Designer経由を根拠付きの近似として受け入れた。[照合結果](../../local/evidence/ui-fidelity/UIF-08-25/verification.json)

## 原版の観測

O。図19はNight再生中にCowを押した後の464×285 pxの画面。ポインターはCowにあり、画面からは同時発音の有無や時刻を判別できない。本文は、混合録音とCowの素材の大きな180 ms区間との正規化相関を0.9507と報告する。Cowを当てはめた後の残差RMSは単独時0.0162、Night中0.0494で、Cowの前後にも音があった。原版の発音判定にはこの記録を使用した。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のバイト列と一致した。[原版の重ね合わせ](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#背景birdendall-stop) · [照合ハッシュ](../../local/evidence/ui-fidelity/UIF-08-25/reference/windows-reference.sha256)

## Macでの再生と停止

L。前ケースの配布版21ファイルを幅ごとに複製し、macOS 15.6.1の同じReleaseを別プロセスで起動した。各幅で `dmBGNight` の単独WAVを収録し、`dmAllStop` で停止。再度 `dmBGNight` を呼び、3.600秒のIntroを経てNight本体に入った後、`dmSfxCow` を1回実行した。ステータスに `Playing BGNight` と `Audition: Script: SfxCow` が同時に表示され、Core AudioではSecondary 1件でWave出力が69,517 frames増えた。自然終了後はSecondary 0件で、同じPrimaryの起動トークンと再生回数を保持したままOffsetと発音が続いた。All Stopで残っていたNightが停止し、左右のWAV末尾は1秒以上無音だった。[900 ptの重ね合わせ](../../local/evidence/ui-fidelity/UIF-08-25/narrow-cow-playing.jpg) · [1280 ptのCow終了後](../../local/evidence/ui-fidelity/UIF-08-25/wide-night-after-cow.txt) · [900 ptの呼び出し履歴](../../local/evidence/ui-fidelity/UIF-08-25/narrow-messages.txt)

## Mixの独立照合

L・D。48 kHz／256 framesのCore Audioを16-bitステレオWAVで収録した。Night単独とMixをIntroの最初の非ゼロ標本で揃え、対応する各サンプルを差し引いた。Cow以前のPCMは単独とバイト一致した。差分に現れたCowはNight本体の開始から1.640／1.758秒の位置で、前ケースの単独Cowの62,677フレームと両チャンネルとも最大1 LSB差、正規化内積0.9999999以上で一致した。Cow終了後のNightはAll Stopまで1.902／1.843秒の連続した区間で単独Nightとバイト一致した。[1280 ptのNight単独](../../local/evidence/ui-fidelity/UIF-08-25/wide-night-control.wav) · [1280 ptのMix](../../local/evidence/ui-fidelity/UIF-08-25/wide-night-cow.wav) · [900 ptのNight単独](../../local/evidence/ui-fidelity/UIF-08-25/narrow-night-control.wav) · [900 ptのMix](../../local/evidence/ui-fidelity/UIF-08-25/narrow-night-cow.wav) · [照合コード](../../local/evidence/ui-fidelity/UIF-08-25/verify.py)

両幅の通常終了後も各21ファイルのSHA-256と更新時刻が一致した。製品コードは前ケースと同一で、Debug／Releaseの構成・ビルド・CTestは各147件成功した。原版のボタン表示、ミックスの音量・音色とWindows録音の直接比較、音響録音・聴取は保留。次は図20のNight中のBirdを照合する。[Debug CTest](../../local/evidence/ui-fidelity/UIF-08-25/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-25/ctest-release.log) · [計画書](../plans/macos-original-gui-refinement-plan.md)
