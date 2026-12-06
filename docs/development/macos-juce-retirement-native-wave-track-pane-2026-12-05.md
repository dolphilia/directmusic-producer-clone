# Wave Track Propertiesの本文をAppKitへ移行

2026-12-05。段階6b。標準のWave Track PropertiesはAppKitの操作部とReskiaのタブ・ラベル・操作面を使う。Wave項目とTrackで同一の浮動窓を使い、項目本文のときにJUCE peerを接続し、Trackへ切り替えると外す。履歴、Wave Partの設定、ProjectのPChannel名は従来の文書操作を使う。[画面](../../apps/desktop/src/editors/NativeWaveTrackProperties_mac.mm) · [文書との接続](../../apps/desktop/src/editors/WaveEditor.cpp) · [窓の本文切替](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `a97fa32e1507868af6e2421cb2972a24923c6c5122f1caf9e35cb9e2793e3a81` |
| 署名済みZIP | `4d6a6fa3ccd5def624d8734a821771b519ad1d9c94d06c4c1cbb7a5c2e935935` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

`Layer Study.pro` のWave Part見出しからF11で開いた。英語2×では先行と同じ391×239 ptの窓で4タブの位置を確認した。右下を42 pt右・31 pt下へ動かし、閉じるボタンとEscで主窓に戻った。再表示した位置は(660, 410) ptだった。最初の候補で減衰のつまみ位置とスライダーのAX名を修正し、署名し直した候補で先行と同じスライダー領域と読み上げ名を確認した。日本語1×では本文の初回失敗、英語2×ではテスト用倍率変更時の失敗と復旧を確認した。[英語の操作と診断](../../local/juce-retirement-dec01/appkit-native-wave-track-pane-proof.9Sf5vX/signed-track-en2/) · [日本語の初回復旧](../../local/juce-retirement-dec01/appkit-native-wave-track-pane-proof.9Sf5vX/signed-track-ja1/) · [倍率変更](../../local/juce-retirement-dec01/appkit-native-wave-track-pane-proof.9Sf5vX/signed-track-resize/)

TabによるPart名の確定、Escによる仮入力の取消し、PChannel 3と `Proof Channel`、Part減衰−4.35 dB、Track減衰−10.9 dB、再生順 `with no repeats`、Lock ID 1、Track Group 2を照合した。Part名のみの保存SGPは `7adcf9664b1b25dd2ced51d71ae589bfd108d0463242ffaa7c1bf5ee26d90151`、各設定を組み合わせた保存SGPは `8c24b7cc51b2bcc703713dd2cb36aba46da9d2de5ec8495df3ef005602c49d1a` で、いずれも先行と全バイト一致した。Projectの差は子SGPの更新時刻を格納する `filh` 内だけだった。別プロセスでSGPとProjectの設定を復元した。[設定と保存](../../local/juce-retirement-dec01/appkit-native-wave-track-pane-proof.9Sf5vX/signed-options-en2/) · [別起動](../../local/juce-retirement-dec01/appkit-native-wave-track-pane-proof.9Sf5vX/signed-options-cold-en2/) · [Projectの時刻欄検査](../../local/juce-retirement-dec01/appkit-native-wave-track-pane-proof.9Sf5vX/project-reference-timestamp.json)

TrackからWave項目へ切り替え、同じ窓の位置を保ってTrackへ戻った。埋め込みpeerの診断は順に `false → true → false` だった。Trackへ戻った後に減衰スライダーを−48 dBへドラッグし、Undo後のSGPが入力と全バイト一致することを確認した。Wave項目では既存の開始時刻編集とUndo／Redoを再試験した。[窓の切替と減衰のUndo](../../local/juce-retirement-dec01/appkit-native-wave-track-pane-proof.9Sf5vX/signed-switch-retry-en2/) · [Wave項目の時刻と履歴](../../local/juce-retirement-dec01/appkit-native-wave-track-pane-proof.9Sf5vX/signed-item-en2/)

標準ReleaseのCTest全160件と比較構成全159件が通過した。展開実行ファイルと再リンクの `__TEXT,__text` が一致し、描画専用93オブジェクトのJUCEヘッダー参照は0件だった。`juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。候補265件と証拠717件をCT2000X8に保管し、ハッシュと展開アプリの署名を照合した。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-wave-track-pane-fixed-signed.5eDUw3/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-wave-track-pane-2026-12-05.tsv)
