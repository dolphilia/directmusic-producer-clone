# AppKitの保存パネル

標準の文書・Project・Runtimeの保存、DLS Wave PoolとWaveのPCM保存、SMFと範囲WAVの書き出し、WAV／MIDI収録先を `NSSavePanel` に接続した。OpenとSaveは初期パス・拡張子の検査と完了通知を共用する。ファイルパネルの表示中はAppKitの編集アクションを有効にし、閉じると製品のメニューバーへ戻る。保存形式を設定してから初期名を入れることで拡張子の重複を防ぐ。標準の入口が使うパネルはAppKitが所有し、比較構成は従来のFileChooserを使う。[共用パネル](../../apps/desktop/src/appearance/AppKitFilePanel_mac.mm) · [文書と出力の入口](../../apps/desktop/src/Main.cpp) · [PCM保存](../../apps/desktop/src/editors/WaveEditor.cpp)

展開した署名済み候補は `2883b65936b699568ba0118f4e0f92b7ac76d529c9d7d4fd82932dcd099dfc0e`、ZIPは `dcfa77961c6d33fa191811ddca436a4a45281ebf01b9ee27b5114e1846908aed`。標準160件と比較159件のCTestが通過した。候補253ファイルと証拠291ファイルを保管先と照合した。[保管台帳](../../local/external-storage/juce-retirement-appkit-file-panels-2026-12-03.tsv)

- 英語2×でSegment Save Asを開き、初期名に拡張子が1回だけ出ること、名前欄をCommand＋Aで置換できること、通常のCancelと上書き確認のCancelを照合した。確認を取り消した時点では既存ファイルの検証用バイトを保持した。Replace後のSGPは元のSGPと全バイト一致した。日本語1×では同じ入口から `保存した拍子.sgp` を保存し、2×へ戻した。
- 英語2×で新規Projectの初回保存、既存Projectの複製、SegmentのRuntime Save As、Wave文書の別名保存、DLS Wave Poolの `Save As` を通した。Wave文書の別名保存とExport PCMの音声データはいずれも元のステレオ48 kHz・48,000フレームと一致した。DLSから保存したモノラル8 kHz・800フレームはCollectionのWave Poolのデータと一致した。
- SMFの書き出しは最初のCancelと再選択後のMThdを確認した。範囲WAVは16 bitステレオ48 kHzの1,514,283フレームだった。収録ツールバーからWAVと `.midi` の出力先を選び、実際に再生・停止して両ファイルを生成した。WAVには非ゼロのサンプルを含む160,768フレームがあり、MIDIは2,493バイトでMThdとMTrkを確認した。音響録音と聴取は最終候補の確認事項に引き継ぐ。
- Open側はPerformance OptionsからSoundFontを選んで設定に保存するケースと、SMFをSegmentへ読み込むケースを同じ展開候補で再試験した。
