# AppKitが所有するメインウィンドウの試作

`PRODUCER_APPKIT_WINDOWS=1` で、AppKitの `NSWindow` がメイン窓の表示、リサイズ、ウィンドウタイトル、閉鎖要求を管理する。既存C++画面は埋め込みビューを通じて入力と描画を継続する。ウィンドウの閉鎖要求は既存の保存確認へ渡す。試作と通常起動の両方で同じメイン窓の保存設定を使う。[実装](../../apps/desktop/src/appearance/AppKitWindow_mac.mm) · [移行計画](../plans/macos-reskia-rendering-migration-plan.md)

## ビルドと入力

通常・Reskia試作のarm64 Releaseを構築し、CTestは各159/159。比較は同じReskia試作バンドルで窓の方式を変更し、共通部品には両方式でReskiaを使用した。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/appkit-main/`。実行ファイルSHA-256は `41f9808768dec1250970cd7935b48cb057a958c0b7428dd94676b198ecbd9dc4`。

`local/evidence/gui02-close/native-input/` の独立したコピーを `--open` と `--ui-settings` で指定した。入力 `Close Study.pro` は `ee919328e91bc0b7607225ebc24e55a5f5b877f56cfa19b5dede3155c99af647`、`Alpha.sgp` は `177fd4a83b117384e562590deaecdc4563a6e42d9ceaecde374e5b891ef329aa`。他の入力・出力のハッシュは各ケースの `before.sha256` と `after-save.sha256` に記録した。

## 実機の画面・操作

- 日本語・Retina。起動時のウィンドウ外枠は両方式とも `(45,25,900,623)` pt、作業領域は `(184,80,716,494)` pt。初期の内容画像 `start.png` は全バイト一致。AppKit窓はタイトルバーのズーム操作で外枠1920×983 ptと作業領域1736×854 ptに拡大し、もう一度の操作で900×623 ptに戻った。
- AppKit窓からF11でPropertiesを開き、F11で戻った。AlphaのピアノロールでCommand+A／Xを使い、ネイティブの閉じるボタンから保存確認へ進んだ。［Cancel］で変更済みの文書に戻り、そのままCommand+Zで変更を取り消せた。
- JUCE窓とAppKit窓で同じCommand+A／Xの編集を行い、ネイティブの閉じるボタンから［Yes All］を選ぶと保存して終了した。`Alpha.sgp` は両方式で全バイト一致し、SHA-256は `648ece8f260d2425f0ec031dd7f7594af0647ce45f708cb6404ff21bfa03968d`。`Bravo.sgp` は両方式で入力と一致した。
- AppKit窓で別起動し、同じ外枠と作業領域で保存済みのAlphaを開いた。`--snapshot-reskia` を指定した `reopened-reskia-sequence.png` と `reopened.log` で、AppKitが所有する窓でSequenceのReskia CPUラスタが実行されることを確認した。

## 音声コールバックと残件

AppKit窓の通常GUIからAlphaを再生・停止し、内蔵48 kHzでピーク0.0335038、コールバックの期限超過と外部コールバック欠落は各0件だった。条件を固定した両方式の音声比較は統合検証で扱う。

この記録ではメイン窓の起動、拡大・復元、保存と取消しを確認した。ネイティブ窓からの破棄、2文書の切替・整列、メイン窓の最小化と全画面の往復、複数ディスプレイでの位置復元を追試する。浮動Propertiesと子文書の移行は後続。
