# Segment Propertiesの開始時刻枠と部品の試作

2026-11-30。段階2の1件目。入力は `Start Length Proof.pro`（SHA-256 `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204`）、`Segment1.sgp`（`65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32`）、`Segment2.sgp`（`a522e62606c0e1ca05ad8a83111280f8af532c5199ad383575ff630581e3f73e`）。起動設定 `props.settings`（`7e14268088b1bb9fbd8b01e910501baf64ef8f6e2c8cb967db7125bdb094f807`）で日本語、メイン900 pt、浮動Properties 410 pt、物理2×を使用した。比較候補は段階0の展開候補 `816576df…`。[素材の来歴](macos-reskia-segment-properties-2026-11-29.md) · [先行候補の同操作](macos-reskia-properties-help-release-2026-11-30.md#浮動propertiesの文字と位置)

## 開始時刻グループ枠

アドホック署名したarm64 ZIP `44ffd50e55a667f8abb82cb515e5c4a00bca6511c0713763a68a2c4551cb47f6` を展開し、実行ファイル `0806957d4255261bda5b23e575f9b0ca0cdcf15d219e898eaf7951b8beb9fb07` を起動した。`PRODUCER_NATIVE_START_FRAME=1` で開始グループの枠・切り欠き・文字を専用NSViewから提示する。試作を選んだグループの旧 `ProducerGroupFrame` は非表示になり、ログの `Property group frames` は先行候補にだけ出た。Reskia／AppKitの従来設定は同じ。浮動窓の初期画面は410×410 pt。画面全体の差は672,400画素中6,410画素、RGB成分差1超は2,776画素。枠の端と小節欄のクリック位置は実機画像と操作で照合した。

各回に素材を複製し、「セグメント」タブで小節2を選択、キャレットを移動、Tabで拍へ移動して2を入力、Escで1へ戻った。小節に3を入力してReturnで確定し、Undoで2、Redoで3。確定値は両方式とも6,144 tick。保存した `Segment1.sgp` は両方式全バイト一致で `029db4da94e8658a5b53f44826a7c738981433ddfd6ff0d3f40db25955c8fbe3`。別プロセスで小節3・拍1を表示した。段階2のうち、この試行で直接描画を確認したのはグループ枠。入力・履歴・保存は従来の部品と照合した。

## 上下スピンと小節欄の追加

候補 `32f28dc731a0686a6cfd0744dbecfc47accca463e8ae35ad83c8203f156c2289` で開始時刻の5組の上下スピンを追加した。旧ボタンのクリック領域と編集コマンドを保ち、押下・無効をReskiaの描画モデルへ渡す。上昇・下降の再試験は浮動Propertiesを前面にした状態で、AXのボタン矩形から実入力を送って確認する。

候補 `26785eaac13cb6327b27ff933e4ab883f9ee127804aa7067b000001ee3c3e1c3` で `PRODUCER_NATIVE_START_INPUT=1` を追加すると、Barのネイティブ欄を表示できた。数字入力にはAppKitのフィールドエディター、ベベルにはReskiaを使う。最初はJUCE peerの子に付けたため、画面に表示してもアクセシビリティから `Start Bar` を取得できなかった。アクセシブルなグループと数値欄をホストNSViewのJUCE peerと同階層に移した候補で、この操作から再試験する。拍・グリッド・ティック・グループの入力、チェック、共通ラベル、非数字を使う日英IMEは後続。候補毎の有効Releaseは160件のCTestに成功した。[ネイティブ欄](../../apps/desktop/src/appearance/PropertyNumberInput_mac.mm) · [Reskia枠とスピン](../../apps/desktop/src/appearance/PropertyFrame.cpp)

候補 `d0b4c45d1c07f7c8a631eb86e3e4aacc93f6ecf96648dd6b3656474f079fcbca` では、AppKitのフィールドエディターがフォーカスを持つ時のクリックと編集ショートカットを渡した。 `AXTextField Start Bar` をクリックして値を選択し、Tabで拍欄へ移動した。小節3のReturn、Undo／Redo、保存・別起動まで同じ値を確認した。

試作を開始時刻5欄・上下スピン・チェック・共通ラベルに拡張した展開候補は `ae02604b64bb10328a0b85ad5cb1bf1190b04ef4070d87a99c5adfa4039f4a14`。ZIPは `c3e347677f76f71370e693f0daf54db89b61fa91b083da6c1f2add7a32af63f5`。同じ浮動PropertiesでBarのスピンを押して2→3→2、メインの拍子を延長するチェックをオフ→オン→オフにした。埋め込みオーディオパスのチェックは無効表示を確認。小節への入力をEscで2に戻し、Bar→BeatのTabとBeat→BarのShift＋Tab、拍を編集してEscで1へ戻す操作を両方のネイティブ欄で行った。Barを3にしてReturn、Undo／Redo、保存後に別プロセスでBar 3・Beat 1を復元した。実行前後のProjectは別々のディレクトリで検証し、保存したSGPはグループ枠試験と全バイト一致した。段階2の他の入口、一般テキストのIMEとアクセシビリティ、長い文字列と狭い浮動窓の比較は引き継ぐ。

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `start-frame-tests/{baseline,candidate}/{edit,reopened}/`、`start-spins-tests/`、`start-bar-tests/`、`start-bar-shortcut-tests/props-reskia/`、`start-controls-tests/props-reskia/`。候補は `properties-first-frame/`、`properties-start-spins/`、`properties-start-bar/`、`properties-start-bar-ax/`、`properties-start-controls/`。起動は各試験の `run.zsh props reskia edit` と `reopened`。保存値と別起動は対象Projectを別々に複製して検証し、画像・AX・実行ログを各試験に保存する。

Loopタブの追加試験で、旧peerが前面へ移動した後に同じ階層の専用面と数値が隠れる状態を確認した。旧peerのコンテナを分離した展開候補 `58f2d9b7…` で開始時刻の操作を再実行した。日本語900 pt・2×で確定・Undo／Redo後の枠と数字の表示を撮影し、保存SGPと別起動を照合した。証拠は `segment-loop-start-regression/props-reskia/`。[共用表示の修正と候補](macos-juce-retirement-segment-loop-2026-11-30.md)
