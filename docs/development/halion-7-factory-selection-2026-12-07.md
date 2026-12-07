# HALion 7でアプリから選んだ工場音色を指定スロットへ読み込む

2026-12-07。macOS 15.8.3 arm64、HALion 7 VST3 7.5.10.1206、Absolute 7の導入済みコンテンツ、公式VST3 SDK 3.8.1の独立ホスト。標準音源化計画の第1段階を、エディターを開かないホストからの要求、出力PCM、保存・別起動で確認した。[標準音源化計画](../plans/macos-halion-default-synthesizer-plan.md) · [SDKの固定版と単体プリセットの前回検証](halion-vst3-sdk-juce-2026-12-07.md)

## ホストとHALionの受け渡し

1. ホストがMediaBayの索引を読み取り専用で照会し、指定名のProgramから `vstsound://` の識別子を取得した。試験ごとのファイルには対象スロット番号と識別子を書いた。HALionの許可範囲である `Documents/Steinberg` 内の試験専用フォルダーを使った。[HALion Luaの外部ファイル仕様](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/Using-External-Files.html)
2. ホストは、制御用プログラムが公開する `Producer Factory Request` に整数の要求番号を送った。保存した全体状態の復元後、無音ブロックとメッセージ処理を進めてからパラメーターを取得した。対象の制御用プログラムはスロット17のB1に置き、A1〜A16を演奏に使った。音色の選択肢は要求ファイルで変えられ、埋め込みLuaには工場音色名の表を置いていない。
3. LuaのProcessor側のパラメーター変更から `runAsync` でController側を呼び、要求ファイルを読み取った。結果を `loadPresetAsync` で受け取り、対象スロット用に確保したProgram Tableの行へ登録してからSlot Rackに割り当てた。切り替え前の行は次の登録に使う行と分けた。読み込み開始・ロード済み・割り当て済み・失敗・取消しは、要求番号とスロット番号を含むファイル名でホストが判別した。試験用の応答は `savePreset` が生成した。.ackおよび.txtへのLuaの追記はこの条件では失敗した。[非同期ロード](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/loadPresetAsync.html) · [Program TableとSlot Rackの設定](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/setProgram.html)

## 発音、保存と失敗時の動作

独立ホストの出力を48 kHz・256フレーム単位で進め、ステレオ24 bit WAVに保存した。3音色を一つのラックに読み込んで全体状態を保存し、各チャンネルを別のプロセスで演奏した。読み込み前の各対象chは無音。A2の対照 `Init Eagle` は変更前と別起動後でPCM相関0.9999999984、最大85 LSB差だった。

| 音色 | 入力 | 個別選択の割り当て応答 | 個別選択と同じラックの別起動 |
| --- | --- | ---: | --- |
| `[GM 001] Acoustic Grand Piano` | A1、MIDIノート60 | 242 ms | 両方で発音。PCM相関0.9999999997 |
| `[GM 129] Stereo GM Kit` | A10、MIDIノート36 | 183 ms | 両方で発音。PCM相関0.9999999998 |
| `All Bars` | A16、MIDIノート60 | 471 ms | 両方で発音。PCM相関0.870。オルガンは試行間で波形が変わった |

- A16にピアノを要求し、次の処理ブロックでオルガンを要求した。ピアノは `stale`、オルガンは `assigned` を返した。発音したPCMは別起動のオルガンと相関0.987、ピアノと−0.294。同じオルガンを別の要求番号で2回選んだ試験では両方が割り当て済みになった。
- A16のオルガンを鳴らせる状態で、存在しない音色と、読み込み中に取り消した音色をそれぞれ要求した。ホストは `failed` と `cancelled` を区別し、どちらも対照と24 bit PCMが完全一致した。読み込み中の別試験ではラックを閉じ、同じ保存済み状態を別プロセスで開いた。古い要求の割り当て応答は出ず、A16のPCMは対照と完全一致した。
- 応答時刻は `savePreset` の書き込みとホストの観測を含む。発音試験のノートは要求から5秒以上後に送った。ノート以降に30 LSBを初めて超えた位置はピアノ20フレーム、キット0〜1フレーム、オルガン3フレーム。割り当て応答から再生可能になるまでの最短時間は、先読みの段階で測る。

## 製品への接続

既存の共有ラックをHALion 7のVST3にも接続した。手動の `Assign 16 ch`、経路の保存と全体状態の読み書きは同じ入口を使う。Sonicの `GM Sound Names` は引き続きSonicの共有割り当てで使える。製品上の既定音源の切替、MediaBayブラウザーと要求処理の接続は次の段階。今回の応答ファイルは機能実証用で、製品ではProject切替、要求番号の所有と再利用、Program Tableの使用、エラー表示を既存ラックの寿命に結び付ける。[共有ラックの実装](../../apps/desktop/src/playback/PluginRack.cpp) · [VST3の読み込みと全体状態](../../apps/desktop/src/appearance/PluginInstruments.cpp)

HALion 7を共有ラックで初めて音声処理したとき、補助出力が無効な構成ではプラグイン内部のバッファ初期化でSIGSEGVが発生した。HALion 7へ全出力分のバッファを用意し、Masterをアプリ側のステレオに送るようにした。修正後の標準macOS Releaseで製品ターゲットをビルドし、`plugin_shared_midi_channels` が通過した。製品と同じ共有ラックとJUCEを使ったCore Audio試験では、同じ1台のPChannel 1・2・10・16に順にノートを送り、有信号28,340・35,072・36,093・35,071フレーム、代替音源0フレーム、期限超過0件、各停止後のピーク0だった。[Core Audio出力ログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-factory-selection-2026-12-07.Se0qq2I8/logs/core-audio-all-buses.log)

## 再現資料

試験ホストとLua、入力となる全体プリセット、読み込み後に保存した状態、要求応答、WAV、照合スクリプトを外部ディスクへ保管した。第1段階の発音判定は独立ホストの出力バッファを対象にした。物理出力の録音・聴取は未実施。[再現手順](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-factory-selection-2026-12-07.Se0qq2I8/REPRODUCE.md) · [PCMの照合結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-factory-selection-2026-12-07.Se0qq2I8/logs/verified-factory.json)
