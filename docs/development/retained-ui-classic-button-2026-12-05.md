# 独立試作のクラシックボタン比較基準

2026年12月5日、macOS 15.8.3（24H241、arm64）。外部ライブラリ構成の **Dock Tree** ボタンに、`uicomponents::widgets` の状態を製品の `ClassicButtonPaint` に渡す接続を追加した。製品と同じ `SequenceRaster` でReskiaに描画し、主窓に表示する。ライブラリ側の `uicomponents::classic` が実装された際に、この結果と比較する。

- `retained_ui_two_windows` で通常・ホバー・押下・フォーカス・無効の各状態を1×／2×に描き、外枠、上下左右のベベル、面の色、点線フォーカス枠の画素を照合した。押下時はラベルの画素の左端と上端から、右下へ各1 pt移ることを確認した。
- AppKitのボタンビューをビットマップに描画し、外部ライブラリのボタンがマウス・Space・アクセシビリティからドック復帰を実行することを確認した。既存の二窓、描画失敗時の復旧、親子メニューの試験も同じ実行で通過した。
- CTestは外部パッケージ版Release、外部パッケージ版ASan／UBSan、従来構成Releaseで各2/2件。サニタイザーでは独立試作と直接組み込んだ描画コードを計測した。外部ライブラリは既存Release版を用い、リーク検出は無効とした。ウィンドウ操作に合成イベントを使用し、VoiceOverでの読み上げと実モニター間の移動は別の実機確認項目とする。

構成とソースの組は前回の接続試験を引き継いだ。外部ディスクの `build/retained-ui-external-2026-12-05.zWDmJ6/` 配下の `producer-classic-reference`、`producer-classic-reference-asan`、`producer-baseline` で実行した。比較に使った製品コードのSHA-256は `ClassicButtonPaint.cpp` が `ab9cc5aa95b93271ca82aab191e0a7beb5448f03ce3ebc07d1b8aaf44c9fccf3`、`SequenceRaster.cpp` が `33dcda7570fdaf7157697b6420c74b4e280f9ad0a40ddcdf21d8461241823272`。 [依存と構成](retained-ui-external-libraries-2026-12-05.md#使用したソースとビルド) · [試作のビルド手順](../../apps/retained-ui-prototype/README.md#別リポジトリのライブラリを接続する) · [外部ライブラリの受入条件](../plans/macos-ui-components-library-plan.md#4-最初の別リポジトリ作業と完了条件)
