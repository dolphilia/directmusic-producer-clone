# HALion 7の開始音色の先読み

2026-12-07。macOS arm64 Release、JUCE 9.0.5、HALion 7 VST3 7.5.10.1206、48 kHz。Bandで選んだ音色を、Projectを開いてHALionが使えるようになった時点から準備する。停止中にPrimary Segment、編集位置、Bandまたは音源の配線が変わると、その位置に有効な音色を再確認する。[標準音源の計画](../plans/macos-halion-default-synthesizer-plan.md#4-先読みと演奏中の切替をつなぐ)

## 再生要求の扱い

- 準備中に押したPlayは待機し、同じProjectとSegmentの編集状態・開始位置を確認してから再生する。Stopで待機中のPlayを取り消す。読み込み中のProgramはそのまま準備できるため、次のPlayで再利用できる。Projectの切替時は古いロード結果を取り消す。
- 準備済みのスロットでは保存状態と音色の参照を照合する。ローカルファイルは更新時刻も確認する。該当音色がすでに設定されていれば、固定の待機時間を入れずに通常のTransportを開始する。
- 音楽時刻とミリ秒のBandは秒に換算し、現在位置に有効な音色を求める。Playと範囲WAVの両方で同じ判定を使う。演奏開始後に到達するBandの切替処理は引き続き第4段階の対象。[Transportと準備](../../apps/desktop/src/Main.cpp) · [音色の解決](../../apps/desktop/src/appearance/PluginInstruments.cpp)

## 準備済みの初回と2回目のPlay

`All Bars` と `HALion Solo Analog` を設定したProjectを開いた。監視記録で先読み中を最初に確認したのはプロセス起動から6.09秒、完了を確認したのは7.77秒。初期の区間にはアプリとVST3インスタンスの起動が含まれる。200 ms間隔のCore Audio診断で、押下後に初めてTransportの進行とPCMを同時に観測したのは初回229 ms、2回目96 ms。曲の経過位置から概算したTransport開始は押下後それぞれ約27 msと約32 msだった。押下時刻は画面操作の送信直前に取得したため、これらは入力処理と診断の分解能を含む。両再生で内蔵SoundFont／DLSの発音フレームは0。物理出力の録音・聴取は未実施。

## 起動直後のPlayと取消し

診断 `--halion-start-probe` でProjectを開いた直後、音源の復元を待っている間にPlayを要求した。2音色のProjectではラックが最初に操作可能になったのは要求から37.22秒で、開始音色を準備した後のTransport開始と最初のPCMは38.80秒で観測した。アプリとプラグインの初期化時間には試行ごとに差があり、先読み済みのPlayの待ち時間と分けて記録する。

同じ診断に `--cancel-play` を指定し、16パートにProgramを指定した作業コピーで再試験した。80 ms後に通常の `Stop Immediately` を実行した。準備が終わる47.79秒後からさらに350 ms監視し、Transportの起動回数は増えず、PCMピークは0だった。Releaseの全CTest 161件が通過した。

## 途中位置からのWAV

PChannel 1をGMピアノから `All Bars` に変更するBandを1,000 msに置き、同じ位置にMIDIノート60を置いた。120 BPMの1,536 tickからWAVを書き出し、48 kHz、16 bit、ステレオで48,000フレームを取得した。絶対値8 LSBを超えた最初のフレームは9。ピアノだけとオルガンだけの対照を同じ開始位置で出力し、MIDIノート60の第1〜第16倍音の強度を比較した。正規化した倍音強度のコサイン類似度はオルガンが0.9984、ピアノが0.8197だった。オルガンの対照と波形の位相差があったため、音色の照合には倍音強度を使った。

同じ音高の保持音が新しいノートと重なる別の作業コピーでは、範囲WAVのピークが11 LSBに落ちた。この条件を演奏中の切替と範囲WAVの回帰事例として引き継ぐ。書き出しは前方処理で開始位置までのイベントを追う。旧音色のノートと新音色のノートを、同じプラグイン内の別スロットへ振り分けて処理する必要がある。[範囲WAVの前方処理](../../apps/desktop/src/playback/AudioExport.cpp) · [Sonicでの保持音と別スロットの検証](halion-sonic-preload-2026-12-07.md#演奏中のband切り替え)

先読み後の保存と別起動、曲中の切替、同じ音高が重なる範囲WAVは、後続のポートB接続後に照合した。空きスロット不足時の空白区間の利用は引き続き第4段階で扱う。[ポートBとBand境界の記録](halion-band-slots-2026-12-07.md)

Project、診断ログ、範囲WAVを含む30点を保管し、SHA-256を照合した。[検証資料](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-start-preload-2026-12-07.HAsd7k16) · [チェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-start-preload-2026-12-07.HAsd7k16/SHA256SUMS)
