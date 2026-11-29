# WaveとDLSの波形・鍵盤・エンベロープをReskiaで描画

Wave文書の波形、PCM選択色、ループ端と再生位置、DLSコレクションとプールWaveの波形、InstrumentのRegion・鍵盤・音量エンベロープをReskiaに接続した。既存のフレーム変換、キー・Region判定、プレビュー、履歴、音声処理を使う。同じarm64 Release試作バンドルを `PRODUCER_RESKIA_EDITORS=0` と `=1` で別起動して比較した。[移行計画](../plans/macos-reskia-rendering-migration-plan.md)

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/wave-dls/`。候補の実行ファイルSHA-256は `a4fb9c4253e27aaa6bb0d7e0ce007e116a765929339b56d14cd1c7564a03f5db`。入力は `local/evidence/r4-wave-loop-tools/before/Stereo.wvp` と `local/evidence/gui05c-dls/input/S3 Collection.dlp` の独立したコピー。入力・出力のハッシュ、起動設定、操作後の監視出力とスクリーンショットはケース別のディレクトリに保存した。通常構成と試作構成のarm64 Releaseを構築し、CTestは各159/159。

## Wave文書

- 900×595 pt・Retina・日本語。左右の波形と緑／青のループ端を確認した。2倍画像の `(643,570)` から `(790,570)` にドラッグし、両方式でSamples 8728〜13419を選択した。`(527,650)` から `(563,650)` にループ終点をドラッグ。Undoで変更済みマークが消え、Redoで戻った。1:64→1:32→1:64の往復後も同じ選択範囲を表示した。［ファイルを保存］で確定した。
- 保存WVPは全バイト一致し、SHA-256は `d3abae9aea8b8f232be9266c6701e829edf71c65871a3aa20a922d06002bf4dc`。独立したRIFF検査で、PCMを保持したままWSMPが開始1000／長さ4000から開始1000／長さ5176に変わったことを確認した。
- 別プロセスでWVPを読み込んだ画像では、ループ端の緑と青が各475 pxで、座標が一致した。左右の波形を含む領域の最大色チャンネル差は25。ログにWaveのReskia描画が記録された。

## DLSコレクション

- 900×595 pt・Retina・日本語。TreeからInstrument 1を開き、鍵盤のC5付近を押して試聴した。音量のサステインを100.0%→80.0%に設定し、Undoで100.0%、Redoで80.0%を確認して保存した。Instrumentの［編集］でプールWaveを開き、`(600,680)` から `(845,680)` にドラッグすると両方式で同じ範囲が青く表示された。
- 保存DLPは全バイト一致し、SHA-256は `1512c2f031a06e9f1018a80b06e082219036eb26f834a5833671c93aa5d6e840`。独立検査でサステインのDLS EG1接続が0.8、PCMが入力と全バイト一致することを確認した。両方式で別プロセスからInstrumentを開き直し、80.0%を復元した。
- 別起動後のコレクション波形は、青い波形画素同士の距離が両方向で最大1 px。プール波形、Instrument鍵盤、音量エンベロープの描画は実機で確認し、Reskiaの実行ログを保存した。

## 音声コールバック

Instrument鍵盤からの試聴は両方式で内蔵出力48 kHz、DLS 24,719 frames、最大ピーク0.0198163で一致した。コールバック期限超過と外部コールバックの欠落は各0件。別起動後のWaveとDLSの短い試聴・Stop・再演奏の診断も両方式で成功し、作品ごとの最大ピークと停止後ピーク0は一致した。時間指定で停止する診断の発音フレーム数は試行間で差があり、各 `audio.json` に記録した。音響録音と聴取は未実施。

## Wave Trackの配置

別の候補でTimelineのWave Trackのレーン、サムネイル、名前、選択とドラッグ表示をReskiaへ接続した。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/wave-track/`。実行ファイルSHA-256は `1bb83ecf79dd4725bbb730acb4edf53f95264251fe97f1f99968483bf46d5fb5`。通常・試作のarm64 Releaseをビルドし、CTestは各159/159。

- `local/evidence/gui05c-wave-track/input/` の同一コピーを使い、日本語・1280 pt幅・Retinaで比較した。［Wave Part 1］を展開し、Chimeを選択。2倍画像の `(573,525)` から `(621,445)` へドラッグしてレイヤーbからaへ移した。Undoで変更済みマークが消え、Redoで戻ることを両方式で確認して、［ファイルを保存］で確定した。
- `Layer Host.sgp` は入力 `0b8a28bbb10f068f291474a7e3b2ac7e7fef917436058450aa05e982136cbbbf` から両方式で `7d3e50013bf795529086c213da86b68682fa7f3ece3956795d45cc9c27e31c45` に変わった。独立したRIFF検査で、Chimeの `qWLd` が1→0、`waih` の物理時刻が0→5,000,000（100 ns単位）。Pulseはレイヤーc、1秒を維持。Projectファイルの4バイト差は、実際のSGPの更新日時に一致する `filh` のタイムスタンプだった。
- 別起動の `reopened.png` で、展開状態と配置位置を両方式で確認した。Reskiaのログはレーンと項目のCPUラスタ実行を示す。Treeからのドロッププレビューは実機で未確認。
- 通常GUIで［開始位置から再生］し、両方式で内蔵出力48 kHz、Wave 48,000 frames、ピーク0.203843459486961、ストリーム欠落と外部コールバック欠落0件、4秒での自然終了を確認した。Reskiaは再生直前から自然終了後まで期限超過0件。JUCEは起動からの累計139件で、再生区間単独の期限超過は未測定。別起動で0〜6144 tickを書き出したWAVは192,000 framesで全バイト一致し、SHA-256は `b4c9c04920ad2ecd5052c8bc5b96563b87b6fec9fc8b57a3935a09077a385957`。

## TreeからのWave配置ガイドを押下中に照合

JUCE窓・JUCE描画とAppKit窓・Reskia描画を、同じ署名済み展開候補のローカルコピーで比較した。候補の実行ファイルSHA-256は `a932fa9b73fbd87d9c95132de5cd0bd917a824b696bce22aeaa8af1aa61534f2`。 `Layer Study.pro` のコピーを日本語・1280 pt・Retina 2倍で開き、Wave Part 1を展開して時間軸を7回拡大した。Projectの入力ハッシュは試行ごとの `before.sha256` にある。

スクリーン座標 `(130,161)` にあるChime.wvpを押し、レーン内の `(550,240)` と `(662,242)` に順に動かして、解放前に画像と状態を採取した。空レイヤーaの背景と縦の案内線が途中の位置に追従した。両方式とも、最終の保持中に移動通知4回、有効な移動3回、ガイド描画6回。ガイドの色の最大差は各色チャンネル2で、位置は一致した。解放すると案内線の位置の2,304 tick（1.500秒）へChimeが配置された。Undoで追加項目を取り消し、入力4ファイルは全バイト一致を保持した。

証拠はチェックアウトの `local/reskia-variation-reopen.n7Wv0x/` の `native-wave-juce.uqNEgI/` と `native-wave-appkit.kd6b2N/`。各 `held-first.png`、`held-last.png`、`released.png` と対応するJSONが押下中と解放後の記録。比較領域は外部ディスクの `scratch/reskia-sequence.s3AFs8/native-shadow-fix/ime-wave-pixels.json` に記録した。
