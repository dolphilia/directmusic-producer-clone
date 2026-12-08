# 症状別の復旧

| 症状 | 確認と復旧 |
| --- | --- |
| どのパートも無音 | 再生が進んでいるか、**表示 → シンセの状態** とオーディオ出力を確認。**プラグイン音源…** の **Default** 行で対象VST3を開けるか、HALionのMasterがミュートされていないかを確認。 |
| HALionが一覧にない、開けない | VST3のインストールとライセンスを確認。Producerを開き直し、**プラグイン音源…** で **Scan** を実行。 |
| 起動時にHALionの応答待ちが報告される | ProducerでProjectの編集を続けられます。MediaBayに接続できない場合は[復旧手順](#mediabayが応答しないとき)を参照してください。**MIDI/Performance Options** で現在のHALionを選んで適用するか、Projectを開き直すと、音源の読み込みを再試行できます。 |
| 一部の工場Programが無音、一覧で見つからない | 製品のMediaBayで同じライブラリとProgramを探す。Steinberg Library Managerでコンテンツの場所を登録し、音源を開き直す。 |
| 単体Programが **Missing** | 音色ブラウザーの **Open Preset File…** で対応する単体ファイルを選び直し、試聴してBandを保存。 |
| ピアノが鳴るはずの位置で違う音色が出る | ノートのPChannelと、カーソル位置・グループで有効なBandを確認。別プラグインやDLSの個別割り当てがあるときは該当音源を確認。SonicではGM Mode、番号、Ratingを確認。 |
| Playを押しても位置がすぐ進まない | ラックと開始音色の準備が終わるまで待つか、Stopで取り消す。変更を保存して別起動し、準備済みの状態と比べる。 |
| 曲中のSwitchで次の音が遅れる | HALion 7はポートBの空きと、再利用時の休符・サステイン・残響を確認。SonicはProgram Changeから最初のノートまでの空きを長くする。 |
| パンや音量が戻る | 次に通過したBandの **Vol**／**Pan** の有効状態と、SequenceのCC7／10／11の時刻を確認。HALion Mixerで変更した後、演奏データが同じ値を更新する場合がある。 |
| CC91を送ってもリバーブが聞こえない | 使用中のSlotに **Send → AUX FX 1**、共有 **AUX FX 1** に **Reverb** があるか確認。Mixとバス出力、対象のMIDIチャンネルを確認し、CC91を0と127にして書き出しを比較。 |
| CC102の割り当てが古い | HALionの公開一覧で現在の名前を確認。Producerの **HALion Automation…** で古い項目を削除して **Apply** し、現在の名前を再入力して保存。別起動から同じ区間を出して確認。 |
| Projectを開き直すと状態が違う | 保存したProjectの **Default** 行、Multi、Bandの参照先、Sonic独自音色のGM割り当てを順に確認。演奏位置が変わった場合は有効BandとCCも確認。 |
| 途中から書き出すと冒頭の音が違う | 全区間WAVの同じ位置と比較し、音色切替、ノートの持続、残響、CCの復元を切り分ける。書き出しが中断された場合は表示されたProgram名やオートメーション名を直して再試行。 |

復旧したら対象パートを鍵盤で試聴し、該当箇所を再生します。別起動でも状態が再現されることを確かめ、必要なら短いWAVに書き出して前後を比べます。[再生の準備](arrange.md) · [保存・書き出し](save-export.md) · [欠落と復旧の検証](../../development/halion-integrated-release-2026-12-08.md)

## MediaBayが応答しないとき

1. 作業を保存してProducer、HALionのスタンドアロン版、CubaseなどのMediaBayを使うアプリを閉じます。
2. macOSの**アクティビティモニタ**で `SteinbergMediaBayServer` が残っていれば、選んで**終了**します。終了できないときは、保存と関連アプリの終了を確認してから**強制終了**します。[Appleの操作手順](https://support.apple.com/guide/activity-monitor/quit-a-process-actmntr1002/mac)
3. Producerを起動し、HALionを標準音源に設定したProjectを開きます。MediaBayはHALionが自動起動します。Producerを開いた状態でMediaBayが復旧した場合は、**MIDI/Performance Options** で現在のHALionを選んで適用するか、Projectを開き直すと、保存済みのMultiの読み込みを再試行できます。
4. まだ接続できない場合は、Macを再起動してからProjectを開きます。[Appleの再起動手順](https://support.apple.com/ja-jp/guide/mac-help/-mchlp2579/mac)

繰り返し発生する場合は、復旧操作の前に警告の **Open Log** で開く `~/Library/Application Support/Steinberg/MediaServer/` から `Logs/Clients` と `Logs/Server` を確保します。アクティビティモニタで `SteinbergMediaBayServer` を選んで**プロセスのサンプルを収集**し、発生時刻とmacOS、HALion、MediaBayのバージョンを添えると、Steinbergサポートへの問い合わせに使えます。[Appleのサンプル採取手順](https://support.apple.com/ja-jp/guide/activity-monitor/actmntr2225/10.14/mac/15.0) · [このMacでの調査記録](../../development/halion-startup-mediabay-2026-12-08.md)
