# Output StatusとSynth StatusのReskia描画

段階2で、Output StatusのPChannel番号・名前、黄色のレベル表示、通常・ホバー・押下・遮断・フォーカスの描画をReskiaへ接続した。改名欄のキャプション、Synth StatusのCPU・Voices・Memory Use・Latencyの数値欄と区切り、同じ部品を使うWAV／MIDI収録先の表示も切替に加えた。計測、減衰、ミキサー、マウス／キー操作と保存処理は既存実装を使った。[Output Status](../../apps/desktop/src/appearance/OutputStatusToolbar.cpp) · [共通の数値欄とSynth Status](../../apps/desktop/src/Main.cpp#L1802)

通常とReskia有効のarm64 Releaseを構築し、CTestは各159件成功。署名済み候補の実行ファイルSHA-256は `04abfeeb5c3c38ff96b8d20cb6af7774e171a5157fc4807723affec607afd375`。候補とライブラリ、ビルド・CTest、署名と入力のハッシュは外部ディスクの `scratch/reskia-status-toolbars.otm0ew/`。同じAppKit窓、英語、1280 pt・Retina 2倍で `Meter Study.pro` の独立したコピーを使った。前回のDLSとPChannel 5／10を含む素材から、最初の音を左へ置き、右の音が3秒後に重なることを照合した。[前回のOutput Status素材](reconstruction-gui-output-status-2026-11-12.md) · [Synth Statusの比較基準](reconstruction-gui-synth-status-2026-11-12.md)

## 通常の操作と画面

- 停止時はメーターが空でVoicesの現在・ピークが0。再生すると5の黄色いメーターとVoices 1が出た。10が加わるとVoicesは2、ピークは2。5をクリックしてMuteすると5は消音・レベル0、10は発音した。停止して再演奏し、5をダブルクリックしてSoloにすると10がレベル0になった。もう一度ダブルクリックするとSoloを解除した。
- 停止後はVoices 0、ピーク2。Resetを押したままの状態と解放後を比較し、解放後にVoicesの旧ピークが0、PCM集計は両方式とも64,206,524 bytesのまま、Latencyの元の値は1,346 samplesであることを照合した。CPUの値は実測のため時々刻々で異なる。
- 右クリックから5を改名し、一度Escで取り消してから `Left Test` を確定した。設定に5の名前だけを保存し、別プロセスの再演奏で復元した。両バーの右グリップから浮動化し、Outputの名前とメーター、Synth側のResetを確認した。各キャプションのダブルクリックで再ドックした。Project、SGP、DLPの3ファイルは両方式とも入力ハッシュと一致した。
- PChannel 5の枠88画素、Mute・Soloで遮断した番号の右側各1,344画素は一致した。レベル上の数字、Synth Statusの数値、収録先の文字には輪郭の差がある。`pixels.json`、`meter-{juce,reskia}/edit/` の各画像とJSON、浮動・再ドックは `reopened/` を参照する。通常表示のReskia側ではメーター、改名キャプション、数値欄と区切りのCPUラスタをログで確認した。

## 実機の収録とオフラインWAV

通常のWAV収録ボタンでCore Audioへの出力を記録し、独立したPCM読取で確認した。48 kHz、512フレームのコールバック。両方式ともRendererの期限超過と外部コールバック欠落は0件だった。16-bit PCMの観測区間のピークは重奏時で左1,082／右1,074、Muteで左11〜12／右999、Soloで左1,072／右18。既定の `Standard Stereo & Reverb` のミックスでは抑えた側にも小さな信号があり、PChannelの計測値は遮断した側が0だった。停止後に採った区間では左右とも0。通常操作のタイミングに応じて録音の全長は異なる。証拠は `Gate.wav` と `verified-meter.json`。

別起動で0〜12,288 tickをオフライン書き出しした。48 kHz・16-bitステレオ384,000フレームのWAVは全バイト一致し、SHA-256は `e19ee1bedd65ee4867c683fcb24d6618e2cb4823bbe0411a9ee3f59896f50ab5`。`offline/range.wav` を参照する。音響録音、物理MIDI、横スクロールが発生する多数のOutput行、合成時間と配布候補の統合は残存描画台帳と正本の検証へ引き継ぐ。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
