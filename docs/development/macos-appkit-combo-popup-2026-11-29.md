# AppKit文書に重なる候補一覧

Bookmarkの参照を再割当するとき、Secondaryの候補一覧の右端がAppKit文書ビューに隠れた。クラシックコンボのJUCE子ポップアップとAppKit文書ビューが、同じウィンドウ内で別々の描画階層にあった。候補一覧の領域が可視のAppKit作業領域に重なる場合は、既存の独立ポップアップ経路を使う。候補、座標、選択処理、通常の子ポップアップを使う条件は従来の実装を使った。[配置判断](../../apps/desktop/src/appearance/ProducerLook.cpp#L335) · [AppKit側の重なり判定](../../apps/desktop/src/appearance/AppKitWorkspaceView_mac.mm#L104) · [修正前の再現](macos-reskia-bookmarks-2026-11-29.md#描画と音声)

通常構成とReskia構成のarm64 Releaseで、CTestは各159件成功。署名済み候補の実行ファイルSHA-256は `73ddc99ad88954a20612734dbc6f93c61a8c1dab21a0a0747acdc73fb7bc029f`。比較条件は同じAppKit窓、英語・1280 pt・Retina 2倍、Cue Aが欠けた `Secondary Slots.pro` の別コピー。候補・入力のハッシュ、操作・画像とログは外部ディスクの `scratch/reskia-appkit-popup.0aPXUB/` にある。

1. Cue BをTreeから開き、`Prepared Cues` を呼び出した。Hostを最大化した状態で、1枠目は `Unavailable: Cue A` と表示され、開始ボタンは無効だった。
2. 1枠目の一覧を開くと、両方式で `(116,188,149,41)` ptの全幅が文書ビューの手前に表示された。Escで一覧を閉じると、参照と無効状態を保持した。
3. 開き直し、修正前に文書ビューが被っていた右端寄りの座標 `(257,208)` ptで2行目をクリックした。Cue Bが選ばれ、一覧は閉じ、開始ボタンが有効になった。作業コピーの入力ファイルは無変更。

証拠は `missing-{juce,reskia}/edit/{popup,cancelled,selected}.*`。Reskia側で一覧の枠と行のCPUラスタを確認した。ポップアップの現行の画面出力にはJUCEのウィンドウ経路が残る。段階6で他のポップアップと併せて最終出力を照合する。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
