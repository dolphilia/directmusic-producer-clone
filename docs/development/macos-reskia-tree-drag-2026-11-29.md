# Project TreeのドックとWave配置中の描画

段階2でProject Treeのドック用グリップ、幅調整の分割線とガイド、ドラッグ中の半透明の像、浮動枠・キャプション・閉じるボタン、Waveの許可／禁止マークを既存の描画切替へ接続した。フォルダーへの移動・複製時の枠と両スクロールバーが交差する角も切替対象に加えた。座標計算、ドロップの判定、キーフォーカス、編集履歴は既存の処理を使う。[Treeの描画](../../apps/desktop/src/Main.cpp#L292) · [浮動枠](../../apps/desktop/src/appearance/FloatingStatusWindow.cpp#L119) · [Waveのマーク](../../apps/desktop/src/editors/Timeline.cpp#L4072)

変更前のAppKit窓では、右側へのドック案内と分割線の移動ガイドが、手前のAppKit子文書の下に隠れた。同じ候補の旧JUCE窓では子文書に重ねて表示された。AppKit窓では子文書と重なる部分を入力透過のビューで描き、ReskiaのCPUサーフェスからCore Graphicsを通じてAppKitに提示した。作業領域の外側はメインビューの描画を使い、同じ範囲に二重に色を重ねない。旧比較と強制失敗では、同じ案内をJUCEのCPUラスタで生成してAppKitに提示する。[AppKitへの提示](../../apps/desktop/src/appearance/AppKitWorkspaceView_mac.mm#L23) · [作業領域との境界](../../apps/desktop/src/Main.cpp#L5325)

## 候補と比較条件

通常構成とReskia構成のarm64 Releaseを構築し、CTestは各159件成功。署名済みの最終試験候補の実行ファイルSHA-256は `bf20de4eb24cfdbde857b4b9dfa5bcbcae62fa7d4aa47361875e6284fcf97353`。`codesign --verify --strict --deep` を通した。証拠は外部ディスクの `scratch/reskia-tree-drag.YANznO/`。候補とライブラリ、入力、ソースのハッシュは `candidate-final.sha256`、`input.sha256`、`source-final.sha256`。`build-final-*.log`、`ctest-final-*.log`、`verify-final.log` を参照する。

同じAppKit窓で `PRODUCER_RESKIA_CONTROLS` と `PRODUCER_RESKIA_EDITORS` を共に0または1にした。日本語・Retina 2倍で、Treeは900 ptの `Windows Focus Baseline.pro`、Waveは1280 ptの `Layer Study.pro`。元の素材から各方式に別のProjectと設定を用意した。`launch.zsh`、`dock.zsh`、`wave.zsh` はQuartzから通常のマウスとキー入力を個別に送る。モニターJSONは画面操作を置き換えず、表示した時点の座標と対象の照合に用いた。

## ドック、分割線、フォーカス

- TreeでVelocityからDenseStripsを開く。分割線をドラッグしたまま画像を採り、Escで取り消す。次は29 pt幅を増やして確定する。Treeのグリップを中央へ運んだまま像を確認し、Escで取り消す。もう一度ドラッグして浮動化する。キャプションから右端へ移動し、ガイドを表示してEscを押すと浮動窓の位置が戻る。右端で解放する試行では右ドックに移る。`dock-state-final.json` の12状態で、両方式の窓・表示枠・選択・ガイド座標とフォーカスが一致した。
- 保持中とEsc後には元の作業領域を保持した。右へ再ドックした時点でTreeのフォーカスとDenseStripsの再生対象を保持し、Velocityの行を選んでEnterを押すと前面化と再生対象がVelocityに戻った。窓の位置とTreeの幅は画像、Quartzの窓一覧、モニターログを照合した。証拠は `tree-{juce,reskia}-final/edit/`。
- 旧JUCE窓を含め、子文書に重なった右ドック枠2,720画素、分割ガイド5,440画素は一致した。AppKit上のJUCE／Reskia間で青い半透明の塗りの差は最大12階調。Esc前の浮動状態と取消し後の同領域87,040画素が一致し、ガイドの残像を認めなかった。浮動キャプションのグラデーションと文字・ドラッグ像の輪郭には差がある。`overlay-final-pixels.json` と `pixels-final.json` に比較範囲と画素差を記録した。
- 通常のReskia側では `Workspace drag guide: Reskia CPU raster presented by AppKit` を確認した。`PRODUCER_RESKIA_TEST_SURFACE_FAILURE=1` の比較用起動では強制失敗とJUCEのCPUラスタ描画がログに出る。`tree-reskia-surface-failure/edit/` に強制失敗時のガイド、取消し、再ドック、文書前面化を記録した。同じ強制失敗設定でDenseStripsを `Recovery Check` に改名して保存し、強制設定を外した別起動で新しい名前を確認した。証拠は同じディレクトリの `continued-edit/` と `recovered/`。

## フォルダーの移動と複製

比較用のProject直下に `Transfer Source/Nested` と `Transfer Target` を用意した。SourceをTargetの行へドラッグし、保持中の青い枠と、解放後に下位フォルダーまで移ることを確認した。次に移動済みの行をプロジェクト行へドラッグし、Optionを保持したまま「＋」の撮影と解放を行った。元の階層を残してプロジェクト直下に複製し、両方式のフォルダー一覧と既存文書のハッシュが一致した。Reskia側の `runtime.log` で `Project Tree file drop highlight: Reskia CPU raster` を確認した。証拠は `tree-{juce,reskia}-folder/edit/` の `move-held.png`、`copy-held.png`、`moved.png`、`copied.png` と、各試行の `folders.txt`、`documents.sha256`。普通の移動とOptionを保持する複製で、元の文書ファイルは変更しなかった。

## Waveの許可と禁止の表示

Wave Part 1を展開し、時間軸を7回拡大する。Chime.wvpの画面座標 `(130,161)` から `(275,236)` のヘッダーへ複数回移動し、保持中の赤い禁止マークを撮影して解放する。ガイド描画と有効移動は0件で、保存しても4ファイルのSHA-256が一致した。次は `(550,240)` から `(662,242)` へ移動しながら青い許可マークとレーンの背景・縦線を撮影して解放した。Undo後の保存では元の4ファイルに一致した。Redoと保存で追加されたChimeのレイヤーa、1.500秒、Variationマスク3と既存2項目の保持を独立したRIFF読取で確認した。両方式の保存SGPのSHA-256は `238bbf097464e6a328a7e0d143f89e830ee88ccad46856f83720b67140bd81e2`。別起動の画像で配置を確認した。[元のWave素材と操作](macos-reskia-wave-dls-2026-11-29.md#treeからのwave配置ガイドを押下中に照合)

Reskia側でWaveのマークとレーンのプレビューの実行ログを確認した。半透明のレーンの比較領域で色の差は最大2階調。マークの輪郭と隣接した縦の罫線の端に画素差がある。試験の画像・保存ハッシュとRIFF検査は `wave-{juce,reskia}-final/` と `placements-final.json`。ドラッグ像の中身にはReskiaで描くTree行が含まれ、ポインターに追従する像の作成・透明度・最終出力はJUCEのTreeView／DragAndDropContainerに残る。

保存後の別起動から通常の［開始位置から再生］を実行した。両方式とも実機Core Audioの48 kHzコールバックでWave 96,000フレームを処理して自然終了し、計測区間のレンダー期限超過と外部コールバック欠落は0件。別のオフライン出力で0〜6,144 tickの48 kHz・16-bitステレオWAVを比較し、192,000フレームが全バイト一致した。SHA-256は `12760d9e034e7cfd7f3e0e2bd694c5f32fe892adc722d5adbb29aca65f57868f`。`playback/core-audio-result.json`、`playback/range.wav`、`final-audio.sha256` を参照する。

## 引継ぎ

TreeViewが内部で生成する挿入位置と対象グループのマーク、通常のドラッグ像の最終出力、ツールチップ、両スクロールバーが出る状態を台帳で追う。作業領域側はツールバーのつかみ・区切り、ステータス行と最小化した子文書、補助窓ごとの画面を順に比較する。今回のAppKit提示はドック案内に適用した。ほかのアプリ所有面の最終合成、異なる倍率・別ディスプレイ、全体の描画時間と配布候補の統合は正本の試験へ引き継ぐ。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md) · [移行計画](../plans/macos-reskia-remaining-rendering-plan.md)
