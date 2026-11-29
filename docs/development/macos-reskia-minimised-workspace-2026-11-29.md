# 最小化した子文書のスクロールバー寸法

`local/evidence/wgui-5a6974aa/WGUI-06-01/integrated/work/` の `Windows Focus Baseline.pro` を日本語900 pt・2倍で開いた。候補 `701168a7…` のAppKit窓でDenseStrips、EditPosition、MixedRulers、DockOther、DockTargetを順に開き、子文書のボタンから最小化した。欄に横スクロールが現れ、両方式で左端と右端へ移動できた。右端のDockTargetを復元するとTransportの対象がDockTargetに変わり、DockOtherを閉じても維持された。

同じ右端状態で、DockTargetのRestoreは旧方式が `(743,649,174,24)`、Reskiaが `(743,639,174,24)`。表示と操作領域がともに10 ptずれており、枠の画素差も同じ移動を示した。最小化欄の横バーが既定のLookAndFeelの幅を参照し、8 ptと18 ptを使っていた。Project Treeと同じクラシック寸法17 ptを最小化欄のViewportに明示した。[最小化欄の設定](../../apps/desktop/src/appearance/Workspace.cpp#L229) · [2文書での先行受入](macos-reskia-workspace-bars-2026-11-29.md)

証拠ルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-warning-integration.fyTNqt/`。修正前の画像とAXは `verified-workspace-{direct,legacy}/edit/`、操作は `workspace-actions.zsh`。更新した通常構成とReskia構成のarm64 ReleaseでCTestは各159件成功した。更新候補は署名を検証したarm64 ZIP展開バンドルで、実行ファイルSHA-256は `baed6da375867897dfb3f3b5fb124f172b315c3f691921b52b69206f73a2f016`。ビルド、CTest、ZIPとバンドルのハッシュは `workspace-build-*.log`、`workspace-ctest-*.log` と `fixed.sha256`。

## 更新候補の実機比較

同じ素材・言語・窓・倍率で、Restoreの矩形は両方式とも `(743,640,174,24)`、手前のDockOtherのCloseは `(715,640,24,24)` となった。横つまみを左端へ運び、右端に戻したときのDenseStripsのX座標は両方式とも `-61 → 233 → -65`。最初の位置は最後に最小化した項目を自動で表示した位置で、右端まで追加で4 pt動かせた。Restoreの通常・押下の上端は各2088画素、Closeの上端は288画素が両方式で一致した。右端からDockTargetを復元し、DockOtherを閉じても前面とTransportの対象を保持した。通常ログで最小化欄のラベル、Closeアイコン、スクロールバーのReskiaからAppKitへの出力を確認した。証拠は `fixed-workspace-{direct,legacy}/edit/` と `pixels/fixed-minimised-*.json`。

Velocity、DenseStrips、EditPosition、MixedRulersの4文書で水平整列、垂直整列、重ねて表示を比較した。各状態で4窓の最小化ボタンの座標と有効状態が一致した。重ねた状態で奥のVelocityのキャプションをクリックすると前面とTransportの対象がVelocityになった。Tile Horizontallyのツールチップは両方式で `(210,139,74,19)` に表示され、ポインターを外すと閉じた。通常ログで文書枠・キャプション・ツールチップのReskiaからAppKitへの出力を確認した。証拠は `fixed-arrange-workspace-{direct,legacy}/edit/` と `workspace-arrange-actions.zsh`。両ケースで入力8ファイルを保持し、ProjectのSHA-256は `5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e`。

新候補でProject Treeの縦横スクロールも再試験した。角がReskiaからAppKitに出力され、横ドラッグと縦ホイールの座標は先行候補の比較結果と一致した。証拠は `fixed-tree-scroll-direct/edit/`。[先行候補のTree比較](macos-reskia-warning-reference-integration-2026-11-29.md#project-treeの縦横スクロール)

## 強制失敗からの復帰

更新候補でAppKit描画面の作成を一度だけ強制失敗させた。明示されたJUCEへの切替と、復帰後のChordmap PropertiesでのReskiaによる名前欄の描画を確認した。取消し、ReturnとTabによる確定、Undo／Redo、保存と別起動で `Focus Map` とFixedを照合した。保存CDPのSHA-256は `1d2877b79dbc8e2883531d82414b38959f629d75d8d848a6d79e9de6bba032d6`。証拠は `fixed-recovery/direct/{edit,reopened}/`。

更新候補の通常4実行で描画名68件を識別した。この範囲で暗黙のJUCE描画・合成と分類できない描画ログ行は0件。集計は `fixed-covered-routes.json`。先行候補の41実行のログは影響範囲を評価するために引き継ぐ。[先行候補の通常経路](macos-reskia-warning-reference-integration-2026-11-29.md#通常経路の集計)
