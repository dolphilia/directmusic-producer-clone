# 共通警告と情報窓のAppKit所有

通常の警告と情報窓はAppKitで親子関係と表示を扱い、既存のReskiaの本文とボタンを使う。共用の生成経路は、従来のJUCEアラートからレイアウトとショートカットを引き継ぐ。関連付けられた部品がないときは現在の前面ウィンドウを親の候補にする。[実装](../../apps/desktop/src/appearance/ProducerLook.cpp)

先行は `74449488…`。署名展開候補の実行ファイルは `8436f648638b4399098b99ebe0d83f296752896104b21e7fc21c49c686c31735`、ZIPは `befa1d2967bc40f3a3ee1d45bec3d5b9c3e71551063b7deff4b12d777e833db2`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料150ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-generated-alerts-2026-12-03.tsv)

- 英語2×で変更した文書を閉じ、三択警告の単一表示、既定CancelへのReturn、SaveにフォーカスがあるときのEsc、DiscardとSaveを確認した。CancelとDiscardでは入力ファイルを保持し、Saveの出力は保存確認で確定した既存の試験ファイルと全バイト一致した。先行でもDiscardを照合した。
- DLSの1 Hzの入力を拒否し、警告を閉じて入力へ戻った。日本語1×ではNew Projectの空欄を確定したときの警告で初回描画失敗を注入し、復旧後にEscでフォームに戻った。試験後に画面を2×へ戻した。
- 英語2×でHelpのAboutを開いた。両候補で単一の窓、製品情報、Returnで閉じる操作を確認し、候補の診断PNGを採取した。
