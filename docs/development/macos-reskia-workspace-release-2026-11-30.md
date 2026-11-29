# 再展開したarm64候補での子窓・表示メニュー・診断PNGの照合

2026-11-30。署名済みZIPを再展開した `release-audit/fresh/DirectMusic Producer.app` を実際に起動した。実行ファイルはSHA-256 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`、ZIPは `bd990008e3c7c1e287e515d0450f7106ed53ca0aaddd6e7ec66a3f5beca88028`。通常構成とReskia構成のarm64 Release、CTest各159件、強制失敗と復旧は同一バイナリの先行試験を引き継いだ。比較は日本語・幅900 pt・Retina 2倍、AppKit窓で実施した。入力 `Windows Focus Baseline.pro` のSHA-256は `5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e`。両方式で別の作業コピーを使用した。[ZIPの照合](macos-reskia-properties-help-release-2026-11-30.md#配布候補の展開と残件) · [ビルドと強制失敗](macos-reskia-auxiliary-integration-2026-11-29.md) · [先行候補での子窓](macos-reskia-appkit-workspace-2026-11-29.md#ウィンドウと編集の照合)

## 子窓の前面・編集・別起動

Velocityが前面のProjectを開き、TreeでEditPositionを展開して開いた。CascadeでEditPositionを手前に配置し、背面のVelocityのタイトルをクリックするとVelocityが前面と再生対象になった。EditPositionを手前に戻して移動・リサイズし、最小化するとVelocityに戻った。最小化欄からEditPositionを復元・最大化した。メイン窓は900×623 ptから全画面1920×1080 ptへ、解除で900×623 ptへ戻り、境界ドラッグで968×685 ptになった。前面文書と寸法は両方式で一致した。Cascadeの実機画像では両キャプション、手前の鍵盤・罫線・音符、奥の子窓が見える範囲を照合した。描画をすべて切り替えた比較では、文字の輪郭やピアノロールの細線に画素差があった。

EditPositionで音符を選択して削除し、保存、Undo、Redoをそれぞれ確認した。独立したRIFF解析で変わったリーフは `seqt` の84→24 bytesのみ。Undoは入力SGP、Redoと別起動後は両方式とも編集済みSGP `2f0937e9e4d6f6d4264bf36f45c96de3b845e35a0fe873d6973d91ac390a3351` とバイト単位で一致した。他のSGP 6本は入力から変化しなかった。両方式のProjectファイルの差はEditPosition参照の `filh` に記録した保存時刻フィールド内の4バイト。各時刻は実際に保存したSGPの更新時刻と一致した。[Project参照のFILETIME](../../modules/formats/src/project.cpp#L241)

## 表示メニューとサブメニュー

Velocityの子窓がある状態で、ウィンドウ内の「表示」から「シーケンス描画」を開いた。親は `145,73,294,469` pt、サブメニューは `439,474,120,46` ptで、両方式で同じ位置と寸法だった。Escで閉じても対象Velocity、位置0 tick、倍率0.375を保持し、再度開いて拡大すると0.46875になった。ProjectとSGPは試験前後で一致した。Reskia側では親の588×938 pxとサブメニューの240×92 pxのAppKitバッキングのラスタをそれぞれ確認した。メニューの項目と背景もAppKitバッキングとして記録された。

共通部品とエディターのReskiaを両方式で有効にして最終提示だけ切り替えると、親551,544画素、子22,080画素はすべて一致した。共通部品も含めて切り替えると、親23,582画素、子994画素にRGB差を観測した。開閉、メニューの位置・寸法、拡大の結果は同じだった。[先行候補でのメニュー比較](macos-reskia-appkit-auxiliary-2026-11-29.md#メニューとコンボの通常操作)

## 診断用PNG

両方式とも共通部品とエディターのReskiaを有効にし、AppKitバッキングへの直接描画の設定を切り替えた。`--snapshot <出力先> --snapshot-reskia --snapshot-delay-ms 10000` を指定し、EditPositionを開いてCascadeでVelocityの手前に置いた。子窓2つのキャプションと手前の罫線・音符を900×595 pxのPNGで確認した。両方式のPNGはSHA-256 `8409a256cb90d93f2add4cfbc871273c84f3c3c6f2560d2046f5e3fd821f4af4` で一致し、ProjectとSGPは入力のままだった。診断のためにファイルへ出力するJUCEビットマップ合成は、この節の試験に記録した。通常の画面提示は実機画像とAppKitバッキングのログで別に照合した。[診断PNGの先行試験](macos-reskia-appkit-workspace-2026-11-29.md#診断用pngの回帰)

## 再実行と台帳への対応

証拠の基点は外部ディスクの `scratch/reskia-band-integration.33mKgR/band-narrow-next/wave-controls-next/release-audit/workspace.i1OOBG/`。起動先は `accepted.app.path`、素材8本と設定は `materials.sha256`。新しい作業コピーで `check-workspace.zsh frame|framework edit` と同じ方式の `reopened`、`menu/submenu.zsh frame|framework`、`snapshot.zsh 0|1` を実行する。最終提示だけの切替は `menu-presentation/submenu.zsh framework`。通常の子窓試験では `PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を両方式で切り替えた。

メイン窓、Tree、子窓の前後関係、最小化欄、Sequence選択、別起動、メニューの7状態群を、実際に表示した画像・操作後のJSON・描画名・実行ログに対応づけた。`verify-workspace.py` で生成した `verified-workspace.json` の `directStateEvidence` を参照する。診断PNGは `snapshot-{0,1}/out/workspace.png`、メニューの画素比較は `menu-pixels.txt`。通常Reskia側の3実行を加え、同じ候補の累計134実行・描画名209種類のログで暗黙のJUCE描画・合成は0件だった。`covered-routes.json` は描画名と出力先を実行ごとに集計する。台帳の残りの表示状態の確認は、通常操作のケースに引き続き対応づける。[描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md) · [移行計画](../plans/macos-reskia-remaining-rendering-plan.md#進捗)
