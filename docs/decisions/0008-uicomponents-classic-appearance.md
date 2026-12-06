# クラシック外観を汎用UI部品と共に配布する

2026年12月5日採用。ProducerのWindowsクラシック風の外観を維持し、同じ外観を他のアプリでも利用できるようにする。

`libuicomponents` のCMakeターゲットは、部品ツリーと入力を扱う `uicomponents::core`、部品の操作を扱う `uicomponents::widgets`、クラシック外観を提供する `uicomponents::classic` とする。依存は `classic → widgets → core`。クラシック側は部品の表示状態を読み、色・余白・書体の役割と、ベベル・押下時のラベル位置・点線のフォーカス枠などの描画規則を提供する。描画命令の実行、実フォントの解決、OSへの表示と入力の受け渡しは利用アプリのアダプターが担当する。

Producerはクラシック外観を組み立て時に選び、画面構成、コマンド、製品固有のラベルとアイコンを渡す。テーマが複数の利用先で独自のリリース周期を必要とする段階で、別リポジトリへの分割を判断する。

最初は現行のボタン描画を比較基準に、独立試作の `Dock Tree` で既存の操作と描画結果を照合する。 [部品の移行と受入](../plans/macos-ui-components-library-plan.md) · [現行のボタン描画](../../apps/desktop/src/appearance/ClassicButtonPaint.cpp)
