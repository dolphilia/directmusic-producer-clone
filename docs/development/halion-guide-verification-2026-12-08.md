# HALion利用ガイドの検証

2026-12-08。macOS 15.8.3（24H241）arm64、コミット **1f20e69a** のmacOS Release、JUCE 9.0.5、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。製品Releaseの実行ファイルのSHA-256は **27493ee11b192c4e2b4202184d708e1f85ef77859b378ed25b528cb69113d47f**。ライブラリはSonic Selectionの工場GM、Model CのAll Bars、各試験で使うローカルの単体Program。音声はCore Audio callbackと48 kHz・16 bitステレオWAVで確認した。[制作計画](../plans/macos-halion-user-guide-plan.md) · [利用ガイド](../guides/halion/README.md)

## 新しいProjectでの音色選択

ガイドと同じ4/4・120 BPM・4小節のスコアを、製品の新規SessionとSegment、Band、Sequenceの編集APIで作った。HALion 7はアプリ既定値、SonicはGM ModeにしたMultiと登録済みGM名を初期条件にした。ノート入力とセッションの作成は検証用の呼び出し、音色選択は実際のダイアログのボタンとメニュー項目を操作した。製品バイナリと検証用アプリを分けた。

両製品でBandのPChannel 1に **[GM 002] Bright Acoustic Piano** を選択した。Sequenceの同じPChannel 1で **Choose Instrument → HALion Programs…** を開き、**[GM 001] Acoustic Grand Piano** に戻した。PChannel 10にはBandから **[GM 129] Stereo GM Kit** を選んだ。プロジェクトを保存し、製品Releaseを別起動して再生と書き出しを確認した。

| 同じスコアを別起動 | HALion 7 | HALion Sonic 7 |
| --- | ---: | ---: |
| 全区間WAV | 384,000フレーム | 384,000フレーム |
| 第3小節からの範囲WAV | 192,000フレーム | 192,000フレーム |
| 全区間WAVの該当範囲との差 | 最大0 LSB | 最大0 LSB |
| 再生時のCore Audioピーク | 0.40209 | 0.40209 |
| この試行でラック準備からTransport開始まで | 約1.09秒 | 約5.01秒 |

PChannel 10のノートだけを省いたスコアとの比較では、両製品ともドラムによる最大差は11,832 LSB。オルガンを加えたHALion 7の作業コピーではModel Cのロード要求と8秒の書き出しを確認した。16パート、All Barsへの境界切替、Sonicの単体Programの倍音照合は先行統合試験を参照。[16パートの統合検証](halion-integrated-release-2026-12-08.md)

## ミキサーとエフェクト

4小節のPChannel 1でCC7とCC10を個別に比較した。最初の音の0.25〜0.48秒について左右のRMSを測った。ドラムの尾と、HALion 7のMultiに含まれる残響も測定範囲に入る。

| 音源 | CC10=0 左／右 | CC10=127 左／右 | CC7=0 左／右 |
| --- | ---: | ---: | ---: |
| HALion 7 | 1,101／635 | 1,131／2,573 | 42／42 |
| Sonic 7 | 1,492／42 | 42／2,079 | 42／42 |

既存のReverb Multiで、PChannel 1のCC91だけを変えた場合、最初のノート後0.60〜1.00秒の残響は0で0.96、127で379.55 LSB RMSだった。CC91を固定した別試験では、CC102の切替後3.60〜4.00秒の残響は287.71 LSB RMSで、Mix最大の対照と一致した。Mix最小の対照は同じ区間で0 LSBだった。[既存試験の対照パートと測定条件](halion-mixer-2026-12-07.md#aux-sendとreverb-mix)

オートメーション設定を空にしたMultiの作業コピーを開き、**プラグイン音源… → Default → HALion Automation…** から **1/102=Reverb.Mix** を入力して **Apply** を押した。保存したProjectにPChannel 1、CC102、公開名Reverb.Mix、ID 303169537が入った。製品Releaseを別起動して全区間336,000フレームと、5952 tickから150,000フレームを書き出した。

新曲の作業コピーでPChannel 1の **No CC Tracks** を右クリックし、**Add New CC Track…** から102を選んで保存した。Segmentの **qCCL** を製品とは別に読み、PChannel 1のCC102が1件増えたことを確認した。CCが音に与える影響は、既に曲線がある比較スコアで照合した。

CC92〜94、Quick Controlsの番号、SonicのLearn CCの手順は、工場MIDI割り当てと製品マニュアルを根拠にした。AUX 2〜4はHALion 7のLua試験でバスの存在を確認した。アプリからの個別PCMによる照合はAUX 1を対象とした。HALion 7のCutoff、Character、Release Noiseは独立ホストで値を変えたPCM差があり、Producerで名前付きルートを通した試験はReverb.Mixを対象とした。[AUXの実機調査](halion-mixer-2026-12-07.md#aux-sendとreverb-mix) · [HALion 7のパラメーター試験](halion-7-followup-2026-11-24.md) · [Sonicの工場割り当て](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/midi_editing_and_controllers/midi_controller_assignment_automation_and_factory_c.html)

## 欠落・復旧、先読みと範囲

| 試験条件 | 製品Releaseでの結果 |
| --- | --- |
| 試験プロセスからHALion 7 VST3の読取りだけを制限 | VST3を利用できない旨を表示。制限解除後に同じProjectで書き出せた |
| 工場Programの識別子が解決しないBandのコピー | Program名とライブラリを表示して停止。有効な参照の版で書き出せた |
| Sonicの単体音色ファイルを参照できないコピー | 音色名を含む欠落診断。互換の単体ファイルを指す版で書き出せた |
| 保存済みの公開VST3 IDに別名が付いたコピー | 名前とIDが一致しない診断。画面でReverb.Mixに登録し直し、別起動で書き出せた |

SonicのGM名が空のProjectで **GM Sound Names…** を開き、**Factory GM** を入力した。Project内に128件が保存され、別起動からガイドのスコアを書き出せた。

HALion 7の先読みを終えた後のPlay、今回の開始用スコアより多い16パートとBand切替、保持音、ポートBと休符による再利用は先行検証を利用した。Sonicの演奏中の待ち時間は独立ホストの測定と製品のGM切替試験に基づき、ガイドでは休符の長さを曲と音色で確認する手順にした。Style／Pattern、Motif、Secondary、MIDI入力は共通のProducer経路の受入記録を案内する。物理出力の録音・聴取は未実施。[開始音色の先読み](halion-start-preload-2026-12-07.md) · [休符を使う場合の成立条件](halion-silent-slot-reuse-2026-12-07.md) · [Sonicの切替測定](halion-sonic-preload-2026-12-07.md)

同じ4小節にBandを足した例では、HALion 7は第3小節頭でAll Bars、Sonicは第2小節の第3拍でDrawbar Organに変更した。第3小節から4秒間の範囲WAVを別起動から出し、無変更のピアノとの発音差と、範囲開始直後の信号を確認した。Band切替後の音の波形には試行差があり、通常のGMピアノとドラムの対照とは分けて記録した。

## 検証資料

新規Projectとスコア、ダイアログ操作ログ、Core Audio診断、WAV、比較に使ったスクリプトをCT2000X8に保管した。254点のSHA-256を照合した。バージョンを確認したReleaseの回帰試験は全161件通過の既存記録を参照した。[測定結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-guide-2026-12-08.nCIgP3/verified-guide.json) · [チェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-guide-2026-12-08.nCIgP3/SHA256SUMS) · [Release回帰試験](halion-integrated-release-2026-12-08.md#検証範囲と資料)
