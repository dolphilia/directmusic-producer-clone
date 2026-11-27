# HALion Sonic 7とNovel Pianoのホスト接続試験

2026-11-24。macOS 15.6.1、Apple M1 Pro、HALion Sonic VST3 7.5.10.1206、Novel Piano、固定JUCE 9.0.5（`d60b7a78030661574a615b586d9325ba7a7fa7dd`）。製品のソース変更を伴わない調査。Reconstructionの既存プラグイン対応Releaseと、同じJUCEを直接使う独立したarm64 Releaseのプロトタイプを使用した。

- VST3を走査し、楽器として1件を検出した。エディターのMediaBayに工場音色 `Fairy Tale Piano`、`Novel Piano`、`Scoring Piano` の3件を確認した。JUCEの `getNumPrograms()` は、初期状態と3音色をロードした後でいずれも0件だった。
- ホストからは3,537個のパラメーターを取得した。`S1 Mute`、`S1 Volume`、`S1 Pan`、`S1 Program Change` などが見え、スロット16までProgram Changeの項目を確認した。
- 3音色を1つずつスロット1へロードし、`getStateInformation()` で保存した。別プロセスの `setStateInformation()` で3件とも発音した。1インスタンスを停止した状態でNovel PianoからFairy Tale Pianoの保存状態へ入れ替えて、別のPCMが得られた。ライブラリのサンプルはインストール済みのVST Soundから読む。
- VST3の `getPreset()` で保存したインスタンス全体の `.vstpreset` は、別プロセスで `setPreset()` から読み込んで発音した。HALion自身の `Save Program` で作ったFairy Tale Pianoの単体 `.vstpreset` は同じ `setPreset()` が拒否した。両ファイルのクラスIDは同じで、前者は `Comp` と `Cont`、後者は `Prog` と `Info` を持つ。単体プログラムを任意スロットへ読み込めるホストAPIや、MediaBayを全件列挙する経路はこの試験では確認できなかった。
- Scoring Pianoをスロット1、Fairy Tale Pianoをスロット2に置いた同じインスタンスで、MIDIチャンネル1と2を独立に発音させた。スロット1のMuteはチャンネル2の発音を保ち、スロット2のMuteでチャンネル2は24 bit WAV上で無音になった。CC7を0にして無音、CC10を0にして左出力のみになった。スロット1のVolumeとPanをホストパラメーターで直接変更しても同じ種類の変化が得られた。
- Novel Pianoのマクロ画面で `Assign to New Automation` を使うと、Character、Release Noise、Reverb Mixが、ホストに `Studio EQ.High Gain`、`Release.Level`、`Reverb.Mix` として出た。読み込み後に名前と値を再取得して上下限を適用し、3件ともPCMが変わった。Reverb Mixの最小・最大でリリース後の左RMSは0.003242と0.008897だった。初期化中に書いたパラメーターが、プラグインの状態復元により上書きされる条件も確認した。
- 音色の切り替えを登録していない初期設定で、MIDIのProgram Change 1を送ったWAVは、同じ保存状態を読み込んだ対照とPCMが一致した。`S1 Program Change` を直接変更すると表示値は0から1になった。この表示値だけでは音色の切り替えを確認できなかった。
- 製品の既存Releaseでは、同じ試験SegmentにNovel PianoまたはFairy Tale Pianoの状態を付けた`.pro`を別々に開いた。実Core Audio callbackで発音と停止後のピーク0を確認した。範囲WAVでは冒頭のHALionパートが無音で、2音色のWAVは同一PCMだった。プロトタイプでは新しいインスタンスをすぐオフライン処理した場合が全区間無音で、先に無音処理とイベント配送を行った場合に発音した。書き出しへの組み込みには、初期化完了を待つ手段の検証が必要。
- AUv2バンドルは存在したが `auval -a` にHALionが出ず、`auval -v aumu has1 Stbg` はコンポーネントを発見しなかった。AUでの発音、GM／Multiモードでの割り当て済み音色への変更、全16チャンネルの実発音、音響出力の録音・聴取は未検証。
- 出力は16バス、32チャンネルとして列挙された。試作の途中でメイン以外のバスを無効化した構成はプラグイン内で例外終了した。最終試験は全バスを保持し、メインの2チャンネルを収録した。個別バスへの配線や、初期試作の異常終了の原因は未検証。

## 再現資料

`/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/halion-sonic-novel-piano-2026-11-24/` の `src/` にプロトタイプと試験スクリプト、`results/` にJSON、WAV、状態ファイル、試験Projectを保存した。ビルドは同ディスクの `build/halion-sonic-novel-piano-2026-11-24/`。`src/CMakeLists.txt` を構成するとき `PRODUCER_JUCE` にリポジトリの `third_party/JUCE` を渡す。`src/run_checks.py` にビルド済みの実行ファイルと `results/` のパスを渡すと、取得済みの状態ファイルの試験を再実行できる。音声は48 kHz、256フレームのプラグインブロックで生成し、ステレオ24 bit WAVのPCMを `src/summarize.py` で集計した。既存製品のcallback試験は外部ヘッドフォンの44.1 kHzコールバックを使用した。`results/v5-checks.log` と `results/pcm-summary.json` に最終値がある。

[従来のプラグイン音源受入](plugin-instruments-2026-11-22.md) · [HALion Sonic 7.5のプリセット操作](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/common_editing_methods/vst_presets_handling_t.html) · [Novel Pianoの製品資料](https://www.steinberg.net/vst-instruments/novel-piano/)
