# GUI-04B S2 SequenceとTransportの統合受入

2026-11-12（日本時間）。Mac Releaseで合成Project `Transport Study.pro` の作業コピーを開き、音符・CCの編集、保存と別起動、境界再生までを一巡した。初期入力から作業コピーを生成する際に、Stageの第2音をGridから48 ticksずらし、Clock Controlの開始を旧拍子の拍と小節の途中へ置いた。Bar停止用の長音と有限ループのSegmentを追加した。比較に使った原版資料はSegmentの選択・履歴、再生位置と境界停止の記録。[ノートと履歴](../../legacy/windows/docs/analysis/original-gui/seg-05-clipboard-history.md) · [再生位置](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md) · [ループと境界停止](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md)

## 編集・保存・再起動

StageのTempo 60 BPM、8/4、Sequence、BandsとExpressionを表示した。Snap To GridでQuantizeし、MIDI 49の開始を10,800から10,752 ticksへ揃えた。Undo後のSGPは編集前と全バイト一致し、Redo後の開始、長さ、論理時刻とoffsetを保存値で確認した。Expressionの終了値を48から64へ変更した。独立したRIFF読取ではSequenceの音符の時刻と曲線の終了値だけが変わり、他のトラックとRIFFチャンクを保持した。Projectの保存前後で、StageとProject以外の子文書はSHA-256が一致した。

通常終了後の別プロセスでProjectが自動復元された。Stageを開くとCCレーンの展開、Gridとカーソル位置7.750秒が戻った。現在位置から再生し、開始から0.832秒の時点で即時Stopした。停止後のOffsetは8.582秒で、Core MIDI受信側の解放と一致した。

## ループとPrimary Queue

Loop Cueを先頭から再生し、1.5秒でOffset 0.5秒へ折り返した。折り返し後に次の小節で停止を要求し、Elapsed 3.000秒、Offset 2.000秒、3,072 tickで停止した。先頭から再開し、再生中にLandingをPrimary Queueへ追加した。SMFにはループ区間のMIDI 61・62が1回ずつ再度現れ、自然終了の7.000秒（10,752 tick）でLandingの60 BPM・8/4へ切り替わった。

## 手動切替と保持音

保存済みStageからLandingへ、8.000秒のBarlineで3モードを実行した。StageにはPrimaryと入れ子のSecondaryのSequence・Style、CC11、10.5秒までのWaveがある。保持モードはDestination Defaultを使った。

| 選択 | PrimaryのSequence／Style終了 | SecondaryのSequence／Style終了 | 仮想Core MIDIのPrimary解放／CC11 Reset |
| --- | ---: | ---: | --- |
| Don't Cut Off | 12秒 | 12秒 | 11.99991秒のNote Off／12.99987秒 |
| Don't Cut Off Secondary Segs | 8秒 | 12秒 | 8.00044秒のAll Sound Off／8.00044秒 |
| Cut Off (Regenerate Secondary Segs) | 8秒 | 8秒 | 7.99949秒のAll Sound Off／7.99949秒 |

全モードでSecondaryのSequenceとStyleが14.000秒に再発音し、15.000秒に終了した。保存済みのCC11終点64が保持モードのSMFに現れた。Waveは保持モードで10.5秒まで継続し、両打ち切りモードでは切替点で終了した。48 kHzの左右PCMの開始・終了と再開は計算位置と一致した。仮想Core MIDIはPrimaryの出力、Style・入れ子・手動枠は演奏SMFで照合した。

## 共有時計をまたぐ予約

Clock Primaryで60 BPM・4/4のまま、4秒で開始したClock Bar HoldのBar停止と、Clock SecondaryのBeat開始を予約した。予約中の画面診断を14.688秒で採取した。旧拍子で次のBeatは15秒、次のBarは16秒。Control Secondaryが14.750秒で90 BPM・3/8を引き継いだため、両予約は11,328 tick、708,000フレームで実行された。SMFでBar枠のNote OffとBeat枠のNote Onが同じtickにあり、WAVではその境界で右チャンネルが途切れず、Beat枠の音は4,000フレーム後に終了した。

Control終了の22.750秒で60 BPM・4/4に復帰し、26秒でPrimaryのTempoイベントにより150 BPMへ進んだ。26.421333秒でCtrlクリックによりPrimaryだけを停止した。手動枠は120 BPMで位相を保って続き、枠のBeat停止で収録が確定した。WAVとSMFの発音・消音は最大1サンプル差。仮想Core MIDIのPrimary Note On時刻はSMF換算値と最大0.71 ms差だった。最初の試行ではBar停止の要求が旧Barの12秒より前だったため、そのBarで停止した。比較には12秒経過後に予約した再試行を使った。

## 範囲書き出しと結果

- Stageを保存済みのProjectから別起動で0〜11,520 ticksを書き出した。720,000フレーム中、14秒までの左PCMと全区間の右PCMが保持モードの演奏収録と一致した。14秒以降の左は、範囲WAVではStageのSequenceとStyleが発音し、演奏収録では手動切替により消音した。
- Clock Primaryの10,752〜23,808 ticksを書き出し、595,200フレームの左PCMが演奏収録と一致した。範囲用Projectには統合Projectとバイト単位で同じClock Primary、Clock ControlとDLSを入れた。
- 入力原本と、編集を保存した後の作業コピーは照合後もそれぞれSHA-256が一致した。Release CTestは136件成功。作業コピー、独立検査の `verify.py` と `audit.json`、Core Audio診断、WAV・SMFと仮想MIDIのログは `local/evidence/gui04-s2/` にある。

S2を受入済みとし、次は原版と条件を揃えた共通画面・Timeline・文書操作の比較へ進む。音響録音・聴取と物理MIDI機器での確認は引き続き計画に含む。[先行再構築計画の実施順序](../plans/directmusic-producer-macos-reconstruction-plan.md#11-次の具体的な作業と後続計画への接続)
