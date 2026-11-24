# UIF-05-25 DLSの静的EG1 Releaseの減衰を修正する

## 根拠と変更

O。原版の周波数試験では、Loop and Releaseで長い2音にだけ1,134 Hzを検出し、3音目の終端後の振幅は2音目の約8.05%だった。UIF-05-24のMac版は3音とも検出し、同じ振幅比は約72.94%だった。原版の入力PCMと元録音は手元にない。原版報告と再生成した44,601 Hzの試験PCMで照合を続けた。[原版の測定](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#note-off-後に出る-pcm-の区間) · [変更前の測定](ui-fidelity-uif-05-24-2026-11-14.md)

D・L。DLS Level 1.1bの静的EG1 Releaseに従い、DLS音源はNote Off時のレベルから一定のdB傾斜で減衰し、フルスケールに対して−96 dBに達した時点でボイスを終了する。Release設定値はピークから−96 dBまでの所要時間として使う。連続レンダリングと途中位置の状態復元で同じ計算を使う。変更範囲はDLSサンプルのRelease。Waveと合成音の停止経路は従来の処理を使う。既存の `dls_sampler` に、Release途中のレベル、Sustain 50%から−96 dBに達するフレーム、減衰中のシークのサンプル一致を追加した。[実装](../../modules/engine/src/renderer.cpp#L477) · [試験](../../tests/dls_edit_tests.cpp#L220) · [Downloadable Sounds Level 1.1b、pp.11–13](https://citeseerx.ist.psu.edu/document?doi=544167bbd9658afa41ee684d91ec9827f598d071&repid=rep1&type=pdf)

## 再収録と周波数比較

L。前回と全バイト一致するDLP・SGP・PROを読み込み、ForwardとLoop and Releaseをそれぞれ1280／900 ptで先頭から演奏収録した。最初の起動で自動選択された出力ではWAV収録ボタンが無効だったため、試験用設定だけを内蔵スピーカーの48 kHz／512フレームに固定した。4回とも10.000秒で自然終了し、画面のOffsetは0.000秒に戻った。4本のCore Audio演奏WAVは10秒分の480,000フレームが方式ごとの範囲書き出しと全バイト一致した。試験前後の入力ハッシュも一致した。[検証結果](../../local/evidence/ui-fidelity/UIF-05-25/verification.json) · [Forwardの演奏WAV](../../local/evidence/ui-fidelity/UIF-05-25/outputs/forward-main.wav) · [Loop and Releaseの演奏WAV](../../local/evidence/ui-fidelity/UIF-05-25/outputs/release-main.wav)

L。前回と同じ20 msのHann窓、5 ms間隔、0.0006とForwardの8倍を超える窓が4回連続する条件で照合した。生の振幅では短い音は閾値未満、1.500秒の音は1.690秒で検出、1.750秒の音は閾値未満だった。終端後の3音目／2音目の振幅比は8.34%。原版の報告値8.05%と0.29ポイント差で、DLSの傾斜による計算値8.35%とも一致した。[測定コード](../../local/evidence/ui-fidelity/UIF-05-25/verify.py) · [全測定窓](../../local/evidence/ui-fidelity/UIF-05-25/spectrum-windows.json)

I。試験PCMの入力振幅と出力経路の差を含む絶対レベルを切り分けるため、2音目の終端後の最大値を原版資料の0.020505に合わせ、両方式と全ノートに共通倍率4.2466を掛けて測定窓を再判定した。短い音は閾値未満で、長い2音はそれぞれ1.690秒／2.215秒に検出した。補正は測定値の比較にだけ適用した。原版の絶対音量との一致は保留。実音の録音・聴取は未実施。

## 途中再生と回帰確認

L。5.1875秒（7,968 ticks）から6.000秒までの範囲WAVは両方式とも連続再生の同区間と39,000フレームすべて一致した。独立したDLSサンプラー試験でも、Release途中からのレンダリングと連続再生は一致した。標準のStereo & ReverbでGUIの5.1875秒から再生した演奏WAVでは、同区間の連続再生との差は最大51 LSBで、開始1秒後以降は最大1 LSBだった。途中開始時の残響履歴は保留とした。GUIの終了は開始から4.8125秒、Offsetは先頭へ復帰した。[途中再生中](../../local/evidence/ui-fidelity/UIF-05-25/release-seek-playing.jpg) · [自然終了](../../local/evidence/ui-fidelity/UIF-05-25/release-seek-ended.jpg) · [途中再生の演奏WAV](../../local/evidence/ui-fidelity/UIF-05-25/outputs/release-seek.wav)

L。Waveの途中再生・停止・継続とDLSのkey group停止を含むRelease CTest 145件、core ASan／UBSan 144件が成功した。Releaseの減衰傾斜と音量比を修正して受入。次は試験用DLPを開き直し、Region Propertiesで見るループ設定と演奏で使われる設定を照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-25/ctest-release.log) · [core ASan／UBSan](../../local/evidence/ui-fidelity/UIF-05-25/ctest-asan.log)
