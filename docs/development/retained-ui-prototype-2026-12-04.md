# 保持型UIの独立試作

2026-12-04（日本時間）。`apps/retained-ui-prototype` に、部品ツリー、配置とクリップ、共通オーバーレイ、入力先とフォーカスを管理するC17ライブラリを追加した。独立したCMake構成を使い、Producerの標準構成や描画退役計画の更新とは別に実施した。 [構成と実行手順](../../apps/retained-ui-prototype/README.md)

macOS 15.8.3 arm64とAppleClang 17で、外部ディスクの `build/retained-ui-prototype-2026-12-04/` に純CとAppKitデモを個別に構成した。両方のReleaseビルドとCTest各1件が成功した。CTestは、記録用描画先での命令順、スクロールのクリップ、重なった座標でのクリック、無効項目、Escによる子・親の順の終了、部品削除時のメニュー消去を照合した。 [試験コード](../../apps/retained-ui-prototype/tests.c)

AppKitデモは固定Reskia `b7e15639ead362c657bc63224b20539c536ae0b5` のCPUビルドを使用した。`--smoke-test` でウィンドウを前面に出さず、同じ座標のAppKitヒット先がネイティブ入力欄、オーバーレイ、ネイティブ入力欄の順に切り替わることを確認した。Reskiaの1×と2×のラスタで同じ重なりの位置が不透明、外側が透明になることも照合した。表示ウィンドウでの手操作、日本語IME、カスタムメニューのアクセシビリティ、WindowsとLinuxのGUIは今回の確認範囲外。 [AppKitスモーク試験](../../apps/retained-ui-prototype/appkit.m)

## Clayによる再配置

C試作で取得済みの固定Clay v0.14を参照して、上部バー、一覧の外枠、Properties、ネイティブ入力欄を配置した。Clayの出力矩形を保持型ツリーの親相対座標に変換し、既存の描画、クリップ、クリック判定に使う。一覧のスクロール位置とポップアップは保持型UIで管理する。 [レイアウトの実装](../../apps/retained-ui-prototype/scene_layout.c) · [矩形の適用](../../apps/retained-ui-prototype/scene.c)

外部ディスクの `build/retained-ui-prototype-clay-2026-12-04/` で、純CとAppKitのReleaseビルド、CTest各1件、前面に窓を出さないAppKitスモーク試験が成功した。親子メニューを開いたまま820×540 ptから640×460 ptへ縮め、Propertiesが一覧の右から上へ移り、入力欄の実際のフレームと部品の矩形が一致した。移動後にサブメニューが入力を受け取り、メニュー終了後に入力欄へ戻った。変更前後のReskiaのオーバーレイを1×／2×で検証した。純C試験ではメニューとフォーカス、直前のコマンド結果を保持することと、幅を戻したときのアンカーを確認した。 [純C試験](../../apps/retained-ui-prototype/tests.c) · [AppKit試験](../../apps/retained-ui-prototype/appkit.m)

## 製品で起きたメニュー切替と一覧端の再現

製品で受入済みの、右クリックとShift＋F10による行メニュー、子・親の順に閉じるEsc、窓内メニューからmacOSのメニューへの切替を試作の検証条件にした。試作は12行のサンプルトラックで再現できる。 [Project Treeの行メニュー](macos-juce-retirement-project-tree-menus-2026-12-03.md) · [macOSのメニューへの切替](macos-juce-retirement-menu-dismissal-2026-12-04.md)

- 窓内の `View` と `Track actions` は一度のクリックで切り替える。親子メニューの切替時は前の階層を閉じ、通常の部品へのクリック通過を防ぐ。`View` から一覧の先頭・末尾へ移動できる。
- 640 pt幅の一覧末尾の右下から開く親メニューは窓の端に収め、子メニューは空きのある左側へ開く。右クリックとShift＋F10は同じ項目を開く。リサイズでメニューの起点がクリップ範囲から消えたときは階層を閉じ、表示されている一覧への入力を再開する。
- macOSのメニュー開始コールバックで窓内の親子メニューを閉じる。窓内メニューを開く前にネイティブ入力欄を編集中だった場合は、その欄にフォーカスを返す。

成果物は外部ディスクの `build/retained-ui-prototype-workspace-2026-12-04/`。純C試験では900→640 ptのレイアウト、2階層の切替、行選択と閉鎖を照合した。CTestはReleaseとASan／UBSanで各1件成功した。AppKitスモーク試験では合成イベントをビューの入口へ送り、窓内の見出し切替、最終行の右クリックとShift＋F10を実行した。Reskiaの1×／2×の両方で、旧メニュー位置が切替後に透明になることを確認した。登録済みのAppKitメニューデリゲートを呼び、オーバーレイが消え、実際の `NSTextField` のエディターへフォーカスとヒット先が戻ることも確認した。システムのメニューバーの手操作と、製品の浮動Tree・別ウィンドウを含む照合は後続。 [再現手順](../../apps/retained-ui-prototype/README.md) · [純C試験](../../apps/retained-ui-prototype/tests.c) · [AppKit試験](../../apps/retained-ui-prototype/appkit.m)
