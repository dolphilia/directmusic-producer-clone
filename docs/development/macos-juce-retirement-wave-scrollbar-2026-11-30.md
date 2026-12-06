# Wave文書の横スクロールバー

2026-11-30。Wave文書の横バーを共用 `NativeScrollbar` に接続し、矢印・レール・つまみの描画を固定ReskiaとAppKitの専用面へ移した。Waveが表示するサンプル範囲と編集履歴は既存の文書ホストを使う。ズーム、収まり、表示開始の範囲を通知なしで更新する場合も、変更後の値をつまみに反映する。[Wave文書の接続](../../apps/desktop/src/editors/WaveEditor.cpp)

## 候補と素材

先行する展開arm64は `6ea2130ab17e136f9187f4f56e379edbfb34cb092134db4ca2209e62505602fc`。今回の展開arm64は `6d503eb83fb6a3e6f4b3b2da12f4ac411bd7cff3e92990718b221226a09a52ba`、アドホック署名ZIPは `4907299b05e18100e11625dc5117fed6cd825b76678d9a8a6e68f023f432b806`。固定Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。空の場所へ展開して署名とarm64を確認し、標準Releaseの全160 CTestと従来構成の全159 CTestが成功した。

英語1280 pt・2×で `Stereo.wvp` の別作業コピーを開いた。素材は `f0d2b345ce494f446f9d43657b4a0b6e48a51398aaacbb9967924fc7b01a2e68`、設定原本は `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`。`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を各1。機器列挙を省く診断用ライブラリを作業コピーの起動に適用した。

## 操作と保存

全体が収まる初期表示で両矢印の無効状態を確認した。拡大後にバーのAX値が6932になり、右矢印で8682、ページ送りで26186、つまみを左へ動かして23247に移った。縮小して全体が収まると値は0、矢印は無効になった。通常・拡大・矢印・ページ・押下・ドラッグ・縮小後の7状態で、横バーの71,944画素とAXの位置・寸法が一致した。先行候補の `Scrollbar track` と `Scrollbar buttons` の旧描画ログは新候補の同じ操作で出なかった。

波形を選択してズームし、ループ端のドラッグとEscを確認した。取消しで入力と全バイト一致した。確定、Undo／Redoと保存を照合し、保存WVPは両候補で `fd491a8d8a8d3bd5cb4dc7df49785eeb38298a55fb43d35926fac5aac5cd9b46`。先行のWave文書試験と同じ5,144サンプルのループ長だった。[Wave文書とループ編集の先行比較](macos-juce-retirement-dls-instrument-2026-11-30.md)

## 専用波形ビューとの組み合わせ

引き継いだ専用波形用の `PRODUCER_NATIVE_WAVEFORM=1` を両候補に指定した。最初の比較では診断出力のタイミングとページ操作が一致せず、ページ後の位置に差が出た。同じ時刻に診断画像を採取し、ポインター移動・押下・解放を分けた再試験では、拡大後から `0 → 5250 → 32672 → 29733` サンプルと画素が一致した。横バー71,944画素の初期・拡大・矢印・ページ・押下・ドラッグ・縮小後の7状態を比較した。

保存WVPを別プロセスで開き、専用波形PNG `7d02b396c90a09e00c7e546e32dd0340fffe8cb1c0e5d16013ec0f98d2403987` と全窓PNG `989065323081291832b290478c273c4834bccff4d4443eb5f9c0b0176aff9c12` を採取した。`PRODUCER_SCROLLBAR_SURFACE_FAILURE=initial` ではAppKitによる初回の状態表示をログに記録し、復旧後に同じループ編集とスクロールを行った。復旧後の保存WVPは通常試行と全バイト一致した。

証拠は外部ディスクの `scratch/juce-retirement.ve8TlH/`。候補とCTestは `wave-scrollbar-native/`、通常操作のAX・画像と保存ファイルは `wave-scrollbar-tests-v2/`。専用波形とバーの組み合わせは `wave-scrollbar-tests-matched/`、保存と別起動、初回失敗の証拠は `wave-scrollbar-tests-waveform-settled/` の `wave-doc-candidate/{edit,reopened}/` と `wave-doc-failure/edit/`。専用波形を選ぶ既存設定の除去は波形本体の退役項目に引き継ぐ。
