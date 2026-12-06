# 独立試作でのSort Treeと別プロセス設定復元

2026年12月5日、macOS 15.8.3（24H241、arm64）。変更先は `apps/retained-ui-prototype`。製品導入の基準となるProject Treeの親子メニューと、基本部品で確定した設定の復元を個別に試した。 [製品への導入順](../plans/macos-post-juce-integration-plan.md#52-最初の製品画面はproject-treeの行メニュー)

## Sort Treeと行の寿命

- `Windows Focus Baseline.pro` の既存照合で採取したSegment7件の名前とファイルサイズを試作用の行にした。ファイル名順とサイズ順を両方向に切り替え、選択行の `DenseStrips.sgp` を同じ部品IDで保持し、移動後も画面に収めた。ファイル形式順は7件が同じ形式なので、ファイル名順になる条件を使う。 [照合元の製品記録](macos-juce-retirement-project-tree-menus-2026-12-03.md)
- 英語のドック表示と、日本語の640×460 pt浮動表示で、右クリック、Shift＋F10、親子のEsc、画面端での子メニュー反転、AXでの並べ替え実行と現在の並べ替えのマークを確認した。日本語の項目名は試作のフォールバック書体に対象グリフがあることも試験した。
- 試作コアでは格納領域を再利用し、部品IDはコンテキスト内で単調増加させる。メニューを開いた状態で行を128回作り直し、古いIDでの再実行や押下途中の解放で別の行が動かないことを確認した。ライブノード96件の上限では追加が失敗し、それ以前のメニューを操作できた。空いた格納領域に追加した部品には新しいIDが付く。
- ポップアップを開いた回に識別子を付け、AX要素を対応づけた。行の置換後、新しいメニューを中間の空フレームを挟まず公開しても、置換前のAX要素が失効し、新しい要素から正しい並べ替えを実行できた。

## 別プロセスでの設定復元

試験専用のplistを外部ディスクの `scratch/` に作成し、実ウィンドウへの合成イベントで **Enable Workspace Toolbar** を有効にし、**All Playback** を選んでOKで確定した。次の編集で **Record Only** を選んでEscで閉じ、ファイルが全バイト一致のまま保たれることを確認した。独立した読込みプロセスで両方の設定が復元され、UIへの反映時の変更通知は各0回だった。試験後に専用ファイルを削除した。 [先行するチェックボックスの受入](retained-ui-uicomponents-checkbox-acceptance-2026-12-05.md) · [ラジオグループの受入](retained-ui-uicomponents-radio-acceptance-2026-12-05.md)

## 再現と受入の範囲

ビルドは `/Volumes/RTL9210B-CG/directmusic-producer-clone/build/retained-ui-sort-and-settings-2026-12-05/` の `release/`、`asan/`、`baseline/` で実行した。外部構成は固定コミット `879210d7ca1afee7ed56f204c4bf31a8fdd02868` の `libuicomponents` と、先行受入で使った `libwindowhost`、Clay、Reskiaを使用した。設定復元の試験には同じ外部ディスク上の `scratch/retained-ui-sort-and-settings-2026-12-05/` を指定した。

| 構成 | CTest |
| --- | --- |
| 外部パッケージ版Release | 6/6 |
| 外部パッケージ版ASan／UBSan | 6/6 |
| 従来構成Release | 3/3 |

ASanのリーク検出は無効。確認した範囲は独立試作の比較用行・試作設定ファイルと、AppKitの実ウィンドウへの合成イベント。製品の通常入口での受入、前面でのVoiceOver操作、製品と同じ文字組版・外観の比較は後続の検証項目。 [試作のビルド・実行手順](../../apps/retained-ui-prototype/README.md)
