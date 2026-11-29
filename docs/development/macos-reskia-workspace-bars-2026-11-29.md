# ツールバー、ステータス欄と最小化した子文書の描画

段階2で、固定と浮動で共有するツールバーのグリップ周辺・背景・区切り、メインの背景と段の罫線、ステータス欄の文字・ベベル・境界、ツールバーのツールチップ、文書作業領域の背景、最小化欄のラベルと閉じるアイコンにReskia描画を接続した。配置・ヒット領域・コマンドは既存実装を使い、両描画を `PRODUCER_RESKIA_CONTROLS` で切り替えた。[ツールバー](../../apps/desktop/src/Main.cpp#L2095) · [ステータス欄](../../apps/desktop/src/Main.cpp#L3905) · [最小化欄](../../apps/desktop/src/appearance/Workspace.cpp#L164)

通常とReskia有効のarm64 Releaseを構築し、CTestは各159件成功。署名済み候補の実行ファイルSHA-256は `a63eb6e905910fbfee252b17e1a207a337e99acb99e759ff0afc147007012cba`。外部ディスクの `scratch/reskia-workspace-bars.ttWWHG/` に署名照合、候補・ソース・入力のハッシュ、ビルドとCTest、再現スクリプトを保存した。同じAppKit窓、900 pt・日本語・Retina 2倍で `Windows Focus Baseline.pro` を別々のコピーから開いた。1280 pt・英語・Retina 2倍でもステータスとツールチップを撮影した。証拠は `tree-{juce,reskia}-recheck/` と `english-{juce,reskia}/`。

## 通常のmacOS操作

- Standardの右グリップを保持して中央へドラッグし、元の段とWorkspaceが保持されるのを確認した。Esc後に解放しても浮動化しなかった。左グリップから中央へ運び、解放で浮動化した。浮動キャプションのドラッグで上辺の案内を出し、上辺右寄せへ再ドックした。押下中、移動中、取消し、浮動中、解放後の窓・作業領域とドック座標は両方式で一致した。
- Transportを左グリップから浮動化し、キャプションで下辺へ移動した。保持中は元の作業領域と浮動窓を保ち、解放で下辺にドックした。別プロセスではStandardの上段右寄せとTransportの下段を復元した。`workspace.zsh` にQuartzの通常ポインター操作を、`states-recheck.json` に座標と状態の照合を記録した。[前回のドック受入](wgui-04-02-2026-11-20.md)
- DenseStripsを最小化するとVelocityが前面・再生対象になった。最小化欄のRestoreを押したまま撮影し、解放するとDenseStripsに戻った。もう一度最小化し、閉じるボタンの押下中と解放後を比較した。閉じた後はVelocityが残り、最小化欄が消えた。Projectの8ファイルは両コピーとも入力と全バイト一致した。初回の採取では旧描画試行のRestore保持中に既に復元された画像があった。再試行ではポインター移動と押下を分け、両方式で保持中の最小化欄と解放後の復元を確認した。
- ツールチップは通常のホバーで出し、別の箇所への移動で閉じた。比較領域のStandard右グリップ600画素、区切り160画素、右側の段の罫線1,120画素、ツールチップ上縁628画素が一致した。ステータス境界は3,600画素のうち4画素で最大2階調差。最小化欄・ステータス・ツールチップの文字と閉じるアイコンの輪郭に画素差がある。`pixels-recheck.json` と各操作時の画面・ウィンドウ一覧を参照する。

## 再生と残件

復元したDenseStripsを下段のTransportから再生・即時停止し、再生中と停止後のステータスを照合した。計測中の48 kHzの実機Core Audioで両方式とも非ゼロ45,562フレーム、期限超過と外部コールバック欠落が0件。別プロセスで0〜6,144 tickをオフライン書き出しし、範囲WAVは全バイト一致した。SHA-256は `609f5dfcca238ac6d6310417ef1c1c2924fe0119ff8166e28f08c7f3c7247248`。証拠は `states-recheck.json`、各 `playing.json`・`stopped.json`、`offline/range.wav`。

通常のReskia側のログで、対象のCPUラスタ実行を確認した。共通の `renderReskiaRaster` で描画結果を画面へ出す経路、最小化欄の横スクロールが出る状態、各補助バーの内側の固有描画、最終合成全体と倍率切替は引き続き台帳で管理する。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
