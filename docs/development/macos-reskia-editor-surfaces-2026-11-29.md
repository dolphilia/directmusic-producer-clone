# Band・DLS・Wave・ChordMapの背景と枠

段階3で、Bandの文書背景とPChannel表の空き領域・外枠、DLSの文書背景とInstrumentパネルの背景・固有キャプション、WaveとChordMapの文書背景、Wave PropertiesのVariations読み取り枠をReskiaに接続した。共通部品の寸法、表と鍵盤の入力処理、波形編集と履歴を利用した。[Band](../../apps/desktop/src/editors/BandEditor.cpp) · [DLS](../../apps/desktop/src/editors/DlsEditor.cpp) · [Wave](../../apps/desktop/src/editors/WaveEditor.cpp) · [ChordMap](../../apps/desktop/src/editors/ChordMapEditor.cpp)

通常構成とReskia構成のarm64 ReleaseでCTestは各159件成功した。実行ファイルSHA-256 `892b52bc6127ddb4be3ff492599a1aeab87a0a27cf4c9490f0f282bedb6bafab` の署名済み候補を英語・1280 pt・Retina 2倍のAppKit窓で使った。方式ごとに別の作業コピーを用意した。候補と入力のハッシュ、操作手順、画像・AX、実行ログ、保存文書とWAVは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-editor-surfaces.w6oCf5/` にある。

| 試験 | 操作と照合結果 | 両方式で一致した保存ファイルのSHA-256 |
| --- | --- | --- |
| `Band0.bnp` | Add/Remove PChannelsをEscで閉じ、PChannel 10の鍵盤をドラッグした。Undo後の保存は元ファイルと一致し、Redoと別起動で鍵域54〜60を確認した。 | `5d298565b5c8ea3b32fc78e5fd5aa8d84977ae97af64b1cbbafda3ede6310743` |
| `S3 Study.pro` | TreeからInstrument 1のC5〜E5 Regionを開いた。Sustain 100.0%→80.0%、UndoとRedoを実機表示で照合し、保存後の別起動で80.0%を復元した。PCMは入力と一致した。 | `1512c2f031a06e9f1018a80b06e082219036eb26f834a5833671c93aa5d6e840` |
| `Stereo.wvp` | PCM範囲10,910〜15,382をドラッグ選択し、倍率往復後も保持した。ループ終端をドラッグしてUndo／Redoし、保存後に再表示した。ループ開始1,000とPCMを保持し、長さが4,000→5,144フレームになった。 | `fd491a8d8a8d3bd5cb4dc7df49785eeb38298a55fb43d35926fac5aac5cd9b46` |
| `Layer Study.pro` | Wave Part 1のChimeを開いた。VariationsのVariation 2を有効にし、Variation 3以降は無効だった。Undo／Redoと別起動で表示を確認し、保存SGPではChimeのVariationマスクのみが1→3になった。 | `6dc77213eae7518aacb658bccef21bc51137e54aed23a0955bffc95cc5fdedf9` |
| `C to G.cdp` | 通常表示の背景とパレット、Signpost表、節点の重なりを確認した。和声編集と保存・別起動は前段の候補で照合済み。 | [和声鍵盤の試験](macos-reskia-harmony-keyboard-2026-11-29.md) |

実行ログで各固有面のReskia CPUラスタを確認した。採取範囲のBand表の空き領域31,200画素・外枠400画素、DLSパネルの塗り5,700画素、Waveの背景17,280画素・Variations読み取り欄10,184画素、ChordMapの背景11,000画素が両方式で一致した。DLSのConditionキャプションには文字の輪郭差があった。別起動後のBand鍵域の色を示す画素と、36物理画素移動したWaveの青いループ終端の位置も一致した。独立した保存値の検査は `verified.json`、画素比較は `pixels.json` と `restored-geometry.json` にある。

## 音声

別起動でDLS Instrumentの鍵盤を試聴し、Core Audioの48 kHzでDLS 24,705フレーム、ピーク0.0185160、Stop後のピーク0を両方式で確認した。Wave文書も通常の再生と停止を比較し、ピーク0.1577701、停止後0で一致した。手動でStopした時点のWaveフレーム数はJUCE 28,672、Reskia 29,184だった。ルーティング欠落は両方式とも0。各 `reopened/audio-stopped.json` に残した。

オフライン書き出しはS3 Studyの0〜3,072 tickとLayer Studyの0〜6,144 tickを比較した。両方式とも48 kHz・16-bitステレオで、各ケースのWAVは全バイト一致した。S3 Studyは96,000フレームでSHA-256 `bc2b63a25814bf833fdb2673b000929c812698515e3d63dfaa4868a1ee5556ba`、Layer Studyは192,000フレームで `981ea6133e467d9db633bba6744a3767e27a4dd0f6760919e33ee33290ed231f`。別Variationの選択を伴う再生は従来のWave試験を引き継ぐ。[Wave Variationの受入](reconstruction-r4-wave-selection-variation-2026-11-11.md)
