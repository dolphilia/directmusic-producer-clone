# 共用コンボの選択と変更通知

標準の共用コンボは項目のID・文字・有効状態、現在値と候補への対応、矢印キー、同期／遅延の変更通知を製品側で管理する。面は直接Reskiaで描画し、メニューと編集可能な欄はAppKitを使う。選択操作とAX値の変更を同じモデルに接続した。比較構成はJUCEのコンボと旧描画を使う。[共用コンボの実装](../../apps/desktop/src/appearance/ProducerLook.cpp)

arm64展開候補の実行ファイルは `c96e5a6af72db1c4af13ed3cdd3f1f906f443f7a44d617b41f04f285521fbb83`、ZIPは `2d9f2f29c72c5134b7daefe51dad022c0d7ccdcd51e1b1d17ddacbf5c8c7ef4e`。標準160件と比較159件のCTestが通過した。標準の73製品オブジェクトから `juce::ComboBox` の生成参照は0件。描画専用59オブジェクトのJUCEヘッダー参照も0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-application-combo-model-signed.NRbYF4/) · [保管台帳](../../local/external-storage/juce-retirement-application-combo-model-2026-12-04.tsv)

- DLS CollectionでInstrument、Region、Wave、ページと空の選択肢を照合した。英語2×と日本語1×のどちらもループ長360 framesを保存・別起動でき、DLPは先行と同じ `783f86b3…` だった。日本語ではDLS本体、コンボの面と一覧をそれぞれ初回作成失敗から復旧させた。[日英のDLS試験](../../local/juce-retirement-dec01/appkit-application-combo-model-proof.DGdhUy/)
- Segment Triggerの浮動窓とモーダルでBarline、Valid Start、Use Target AudioPathと取消し・Undo／Redo・別起動を照合した。浮動窓と確定後のSGPはそれぞれ先行と同じ `65795a02…` と `86d367a5…` だった。日本語ではPrimaryの役割と無効項目を確認した。DLSとTriggerの英語の11描画領域で991,936画素が一致し、10状態のAXも一致した。[画素・AXと保存](../../local/juce-retirement-dec01/appkit-application-combo-model-proof.DGdhUy/comparison.txt)
- 横SequenceのPChannelで一覧をEscで閉じ、AppKitの文字欄で23を確定した。入力0の拒否と35の取消しでPChannel 23が維持された。各操作後のAXが先行と一致し、候補と先行の試験中に素材の内容は変化しなかった。[PChannelの操作](../../local/juce-retirement-dec01/appkit-application-combo-model-proof.DGdhUy/candidate-pchannel-en2/)
