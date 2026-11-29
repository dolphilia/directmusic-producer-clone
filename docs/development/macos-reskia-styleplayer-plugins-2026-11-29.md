# StylePlayerとプラグイン割当の描画

段階2で、StylePlayerの本文、枠、入力欄の背景・縁、項目・エラー・ボタンラベルをReskia切替に接続した。プラグイン割当のウィンドウ背景、行と状態ラベルもReskiaへ接続した。既存の確認、試聴、割当、外部エディターを開く処理を使う。[StylePlayer](../../apps/desktop/src/editors/StylePlayerDialog.cpp) · [プラグイン割当](../../apps/desktop/src/appearance/PluginInstruments.cpp)

通常構成とReskia構成のarm64 Releaseをビルドし、各159 CTestが成功。署名済み候補の実行ファイルSHA-256は `db64fdb047ca7d0a78b021c9975f658ec15c34f82b2217ea991edb5142abb4ee`。英語・1280 pt・Retina 2倍、AppKitメイン窓で描画を切り替えた。候補・ソース・入力のハッシュ、操作、画像とログは外部ディスクの `scratch/reskia-styleplayer-plugins.pemk10/` にある。入力は `StylePlayer Proof.pro` と、以前のプラグイン受入で使用した `Rack comparison.pro` の作業コピー。

## StylePlayer

Add-Insから開き、長さ0でComposeを押すと両方式で入力エラーが表示された。長さを4、Seedを12345にしてPlay Previewを開始し、Stop Previewで停止、Cancelで閉じた。エラー表示と設定のアクセシビリティ出力は一致し、Projectと子文書の全バイトを保持した。通常ログに本文、子ラベル、入力の背景・枠、ボタンラベルとプレビュー進捗のReskia CPUラスタが出た。

実機Core Audioは48 kHz。操作の採取時点でJUCEの非ゼロフレーム79,315、Reskiaで82,899、ピークは両方式で0.0213387。停止後は無音で、期限超過と外部コールバック欠落は0件。今回の範囲は固定Seedでの試聴。確定した生成データ、別起動、オフラインWAVは既存の受入記録を比較基準にする。[生成と復元の実機基準](reconstruction-r5-styleplayer-2026-11-11.md) · [試聴進捗の比較](macos-reskia-progress-bars-2026-11-29.md)

## プラグイン割当

Add-Insから割当窓を開き、PChannel 1の合成VST3がUnavailable、PChannel 2のAudio Unitが利用可能と表示されることを確認した。2行目を選ぶと入力欄が2となった。Open EditorでDLSMusicDeviceの窓を開き、閉じると割当窓へ戻った。両方式で割当行と操作部のアクセシビリティ、AU窓の位置・大きさが一致した。終了時の保存確認は作業コピーで破棄を選び、両方式で入力ファイルを維持した。実行ログは背景・ラベル・行のReskia CPUラスタを示す。

現在の環境では合成VST3の独立編集画面を開けない。割当の確定と別起動、プラグインのCore Audio／WAVを比較した既存の記録を引き継ぐ。専用エディターの所有元と、専用UIがない場合にホストが表示するJUCE汎用エディターを、段階5・6の台帳で個別に追う。[プラグインの既存受入](plugin-instruments-2026-11-22.md)
