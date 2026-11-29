# WaveとDLSの専用PropertiesおよびSegmentダイアログの描画試験

段階1の共通部品切替を、Waveの専用タブ・スライダー・範囲ロック・背景、DLSの専用スライダー、Segment Boundaryのグループ枠とラジオ、Segment Lengthの時間方式ラジオに接続した。描画先の切替には `PRODUCER_RESKIA_CONTROLS=0/1` を使う。[共通の切替](../../apps/desktop/src/appearance/ReskiaRaster.h#L36) · [Wave](../../apps/desktop/src/editors/WaveEditor.cpp#L67) · [Boundary](../../apps/desktop/src/editors/ProducerProperties.cpp#L296) · [DLS](../../apps/desktop/src/editors/ProducerProperties.cpp#L3086) · [Length](../../apps/desktop/src/editors/SegmentCreation.cpp#L35)

通常構成とReskia構成のarm64 Releaseを構築し、CTestは各159件成功。Ad hoc署名を検証した同一候補を両方式で使用した。実行ファイルSHA-256は `0a505d3b3e63d55babe090d2e2b792c749e79a93cdf2e4ad8066e8cfcdd0cc94`。`/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/remaining-specialised-properties/` に候補・ソースのハッシュ、ビルドとCTestのログ、起動・操作スクリプト、画素・RIFF比較結果を保存した。Projectの別コピーと各実機実行の画像、状態、描画ログはチェックアウトの `local/reskia-specialised-properties.U0m9iD/` に保存した。

## Wave項目の実機比較

日本語、Retina 2倍、1280 ptのAppKit窓で `local/evidence/gui05c-wave-track/input/` の `Layer Study.pro` を個別に開いた。Wave Part 1を展開し、Chimeを選択してF11を押した。WaveタブのEndロックを切り替え、Loop、Performanceへ移動した。減衰のスライダーを `-6.15 dB` に設定してApplyし、Undoで `0.00 dB`、Redoで `-6.15 dB` を確認した。Command＋Sで保存し、両方式とも別プロセスの同じPerformanceタブで `-6.15 dB` を復元した。空いているLayerからWave Track Propertiesも開いた。比較の手順は `check-wave.zsh`、証拠は `wave-{juce,reskia}/{initial,reopened}/` にある。

`Layer Host.sgp` は入力SHA-256 `0b8a28bbb10f068f291474a7e3b2ac7e7fef917436058450aa05e982136cbbbf`、両方式の保存後SHA-256 `65a3e87630c2782cc57fb68c3a6ef8075ca529da1b5c5dac0f612f832625bb16`。`waih` の音量は `-615`（0.01 dB単位）になった。`Chime.wvp` と `Pulse.wvp` は入力と一致。Projectファイル間の差は保存したSGPの参照更新時刻。`wave-riff.json` に比較を記録した。

Reskia側の通常描画ログでWaveの項目背景、専用タブとストリップ、範囲ロック、スライダー、トラックプロパティ背景のCPUラスタを確認した。比較したスライダーのレールと同じ位置までドラッグ中の領域、タブの選択端、トラックタブのストリップ、項目背景の画素は一致した。範囲ロックの輪郭の外接範囲は同じだった。タブ文字の暗画素の外接範囲は、Loop・Performance・Variationで横幅が一致し、縦はReskia側が物理1画素上に出た。Waveの省略表記の右端はReskia側が物理1画素左だった。`wave-pixels.json` と `wave-geometry.json` に記録した。英語・900 pt・Retina 2倍でタブの表示と `-6.15 dB` の復元を両方式で追試した。証拠は `wave-{juce,reskia}/english-900/read/`、再現手順は `check-wave-english.zsh`。等倍と倍率往復は代表ケースの追試に引き継ぐ。

## Segment LengthとBoundaryの実機比較

900 ptの日本語AppKit窓で `Start Length Proof.pro` の別コピーを開いた。入力 `Segment1.sgp` のSHA-256は `65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32`。PropertiesのLengthを開き、`Clocktime` へ切り替えてCancelし、21小節に戻ることを確認した。再度開いてスピンで22小節を確定し、Undoで21、Redoで22を確認した。音楽時刻欄の有効状態と表示値を両方式で照合した。

プロジェクトを開いたままSegmentエディターを閉じ、TreeでSegment1を選択してF11から専用の「境界」を開いた。即時のときにValid Startのラジオが無効になることを確認し、「準備時間の後」を押下中に撮影してから選択した。Undoで「すぐに応答」、Redoで「準備時間の後」を確認してプロジェクトを保存した。別プロセスで22小節と「準備時間の後」を両方式で復元した。通常描画ログはLengthの時間方式、Boundaryのグループ枠とラジオでReskiaのCPUラスタを記録した。比較した左右のグループ枠は画素が一致し、ラジオの押下領域と文字の輪郭には差があった。押下中の「準備時間の後」の文字の横範囲は一致し、暗画素の縦範囲は上下各1物理画素の差だった。手順は `check-segment-specialised.zsh`、画素集計は `segment-geometry.json`、画像・AX・ログは `segment-{juce,reskia}/{edit,reopened}/`。

保存した `Segment1.sgp` は全バイト一致し、SHA-256は `995921a70a600a52ccad839447c88401b1d3847ce6a690ee30dce2594de255e0`。独立RIFF比較では `segh.mtLength` が64,512→67,584 ticks、`dwResolution` が `0x20`→`0x420` に変わり、開始は3,072 ticksのまま。別のSegmentは入力と一致した。比較結果は `segment-riff.json`。[Lengthの既存回帰基準](reconstruction-gui-start-length-2026-11-11.md) · [Boundaryの既存回帰基準](reconstruction-segment-boundary-2026-11-11.md)

保存後の3,072〜6,144 ticksのWAVは全バイト一致し、SHA-256は `fecfba923b4750cbfc5f18eb95de9bbd1f6d3dd7b1153b8d6dfba0502e202f31`。Core Audioの48 kHz実機診断で発音・停止・再演奏を確認し、ピークは0.0366204、停止後は0で一致した。`segment-{juce,reskia}/audio/` にWAVと実機結果を保存した。

## DLSリージョンの実機比較

900 ptの日本語AppKit窓で `local/evidence/r4-audio-export/gui/` の `BandProject.pro` と参照一式を別々に複製した。Treeで `Mac Tone.dlp` を展開し、Instrument 1のC4〜C7リージョンをダブルクリックしてエディターを前面にした。F11でプロパティを開いて減衰Overrideをオン、スライダーを15.39 dBに設定した。UndoでOverrideが外れて `0.00 dB` のスライダーが無効になり、Redoで `15.39 dB` とOverrideが復元された。エディターを前面にして保存し、別起動で同じ値を確認した。Reskiaの通常表示で専用スライダーのCPUラスタを確認した。比較した変更後の減衰レール・つまみと無効な微調整スライダーの画素は一致した。

最初の試行は保存時の前面文書が揃わず、同梱SegmentのWave参照チャンクが異なった。再試験では保存直前の窓を記録し、両方式で同じ操作から保存した。DLSは両方式で全バイト一致、SHA-256 `0c7141b29cd69dfe75bb1692eb41a11c935f3bf93691b3ea6bb2351139ff89e1`。入力SHA-256は `988c7a59af8f97f9bb17b62eca93d54e75121affd159d59c576ad6b3fadf6001`。C4〜C7リージョンの `wsmp` の減衰が `0`→`10085990` に変わった。他の子文書は入力と一致し、Projectファイル間の差はDLS参照の更新時刻。再現手順は `check-dls-pair.zsh`、RIFF比較は `dls-controlled-riff.json`、再試験の画像とログは `dls-{juce,reskia}/controlled-v2/{edit,reopened}/` にある。

## 保存後のWaveとDLSの音声

両方式で保存した別コピーから0〜6,144 ticksを個別に書き出した。Wave、DLSとも48 kHz、16-bitステレオ、192,000フレームの非無音WAVを生成し、各素材の2本のWAVが全バイト一致した。WaveのSHA-256は `803956797c2a1f0ac8940bed1f6c0d6158b6adf3f4af974044ff45c47b96bd5c`、DLSは `230a6a6243bb5404fc492fb162849668e935a08e1b59f358225a37aa91ab3f35`。

実機の診断ではMacBook ProのスピーカーをCore Audioの48 kHzで開き、発音・Stop・再演奏を両方式で確認した。累積Waveフレームは55,296／55,808、DLSフレームは43,296／43,808。ピークはWaveが0.101491、DLSが0.168778で、各方式とも停止後は0だった。出力は `wave-{juce,reskia}/audio/` と `dls-{juce,reskia}/audio/` に保存した。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
