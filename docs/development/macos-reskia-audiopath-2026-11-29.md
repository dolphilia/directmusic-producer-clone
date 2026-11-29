# AudioPath Designerの表と効果セル

段階3で、4列のルーティング表・選択面、効果名と区切り、Palette、分割線、Busと効果挿入ダイアログの固有面をReskia切替に接続した。見出しとボタン、入力枠と通知には共通のクラシック部品を使い、右クリックメニューはアプリのLookAndFeelを使う。効果のクリック領域・挿入位置・ドラッグ・履歴とルーティング処理は従来の実装を使った。[AudioPath Editor](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [既存のAudioPath受入](reconstruction-gui-audiopath-designer-2026-11-12.md)

通常構成とReskia構成のarm64 Releaseをビルドし、両方でCTest 159件が成功した。署名済み候補の実行ファイルSHA-256は `a75d3a9f5cbaf67789eaf626f29f246a8543bae03d1593146325d170fa88c8c1`。同じ候補を英語・1280 pt・Retina 2倍のAppKitメイン窓で起動し、`Path Designer Proof.pro` と3子文書をそれぞれ別の作業コピーにした。ビルド、候補と入力のハッシュ、操作、画像、保存値と音声は外部ディスクの `scratch/reskia-audiopath.zBwHB0/` にある。

## 操作と保存

- Buffer 1のBus一覧を開き、Reverb Sendの追加が無効であることを確認してCancelした。効果挿入の初期値AECではOKが無効になった。PaletteからWavesReverbを開くとInstance nameと有効なOKが表示され、Cancel後も元の効果を保持した。
- Send Propertiesで減衰−300を取り消すと、再表示は−600だった。宛先4のまま−900を適用した。SendをFirst Takeの後ろへドラッグし、UndoとRedoをSave Fileでそれぞれ保存した。初回JUCE試験ではドラッグ後のフォーカスを表に戻してからUndoを再試行した。Reskia側も同じ表のフォーカスで比較した。
- 変更をAssign to Primaryで埋め込み、Segmentも保存した。別起動でFirst Take→Sendの順と宛先4、減衰−900を確認した。独立したRIFF読み出しで、両方式のAudioPathと埋め込み先Segmentがそれぞれ全バイト一致し、ほかのBuffer、PChannelルート、Track、DLS素材を保持したことを照合した。

Reskia側の通常ログで表と効果セル、Palette、Bus一覧、見出し、分割線、挿入ダイアログのCPUラスタを確認した。抽出した見出し罫線3,336画素、選択面4,480画素、ダイアログ背景3,440画素は両方式で一致した。効果とBusのラベルには文字の輪郭の差があった。画像と保存値は `audiopath-{juce,reskia}/{edit,reopened}/`、画素比較は `pixels.json` にある。

## 音声

Save後と別起動で通常のPlay From Startを実行した。48 kHzのCore Audio callbackで両方式ともDLS 72,000フレーム、ピーク0.0456931、2秒の自然終了を確認した。演奏後のブロックは無音でルーティング欠落は0。別プロセスのオフライン書き出しは両方式の48 kHz・16-bitステレオ96,000フレームが全バイト一致した。DLS PCMと−9 dBのSendから計算した左右サンプルとの最大誤差は0。WAVのSHA-256は `f853eea09449a9cf7f789d6b506bfdbad5a39fe92cc50288a711b330def08ae0`。独立照合は `verified.json`。

入力文字とキャレット、ポップアップとドラッグ像の最終合成、幅変更と他のルートの追加状態は台帳に残す。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
