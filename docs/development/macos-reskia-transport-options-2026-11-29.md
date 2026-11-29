# Transport Optionsのラベルとダイアログ

段階2で、Transition Options、MIDI/Performance Options、Echo MIDI Input、Metronome Options、Alternate Tempoのダイアログ背景と固有ラベルを共通のReskia切替に接続した。フォームの座標、既存の入力や確定・取消し処理、macOSのタイトルバーを使った。[実装](../../apps/desktop/src/appearance/TransportOptions.cpp) · [操作と音声の既存基準](reconstruction-gui-transport-options-2026-11-12.md)

通常構成とReskia構成のarm64 Releaseを構築し、CTestは各159件成功した。署名済み候補の実行ファイルSHA-256は `495639d92c5ac4aeafdfb13043ba043f7649e58057e9d408df2736616718a118`。入力は `Count Study.pro` と3素材。両方式で同じ候補、AppKit窓、英語・1280 pt・Retina 2倍を用い、`local/` の独立した作業コピーを開いた。入力、候補・ソースのハッシュ、ビルド、署名、操作スクリプト、画像とログは外部ディスクの `scratch/reskia-transport-options.2Acr6i/` にある。[試験素材](../../local/evidence/gui04c-options/input/)

| 入口 | 通常操作と結果 |
| --- | --- |
| Metronomeを右クリック | 第1拍のVelocityを117から87へ編集して取消し、開き直して117を確認した。87を確定し、別プロセスのダイアログで87を復元した。 |
| Tempo Modifierを右クリック | Alternate Tempoを100%から115%へ仮入力し、Cancel後の再表示で100%を保持した。 |
| MIDI/PerformanceからAdvanced | 発音上限64を32へ仮入力。Echo MIDI Inputの8行と無効な減少スピンを表示し、Cancelで親の32へ復帰した。親もCancelすると64を保持した。 |
| Transitionを右クリック | セグメント既定を使うチェックと、無効状態のBarlineおよび関連項目を確認し、Cancelで閉じた。 |

全5窓の位置・大きさと代表状態のアクセシビリティ出力を比較した。入力欄上端とAlternate Tempo、Echo MIDI Inputの背景は抽出領域の画素が一致した。ラベルの輪郭に画素差があり、配置と文字内容は一致した。通常表示のログで固有ラベルと背景のReskia CPUラスタを確認し、Reskia失敗によるJUCE描画は出ていない。Projectと子素材は無変更。証拠は `options-{juce,reskia}/edit/`、`reopened/` と `pixels.json` にある。

Transitionの設定変更、AudioPathとMIDI機器の切替・発音は既存の動作記録を引き継ぐ。今回の代表ケースでは描画と設定の取消し・復元を比較した。音声の再試験ではメトロノームを有効にした再生、機器選択、録音の既存ケースを使う。入力文字とキャレットは段階5、最終合成は段階6に残る。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
