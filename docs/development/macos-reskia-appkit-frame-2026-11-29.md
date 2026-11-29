# 浮動PropertiesをReskiaからAppKitへ提示

2026-11-29。段階6の試作として、浮動Propertiesの描画をReskiaでAppKitのバッキング画像へ書き込むようにした。固定JUCEのペインの再描画要求、入力、IMEとアクセシビリティを使い、AppKitの表示パスに渡すARGBの画像へ直接ラスタライズする。子ビューと枠は同じキャンバスで描画する。`PRODUCER_APPKIT_WINDOWS=1` に加えて `PRODUCER_APPKIT_RESKIA_FRAME=1` の場合に浮動Propertiesを切り替える。他の窓の提示経路は台帳に沿って移行する。[AppKit窓とARGB選択](../../apps/desktop/src/appearance/AppKitWindow_mac.mm#L147) · [描画コンテキストの切替](../../apps/desktop/src/appearance/ProducerLook.cpp#L1139) · [Reskiaのバッキング](../../apps/desktop/src/appearance/ReskiaRaster.cpp#L457)

通常構成とReskia構成のarm64 Releaseを構築し、CTestは各159件成功。試作の署名済み実行ファイルのSHA-256は `b3addaa9d5714f0909a7567b30058fab4f2f2b7cacbf083261f6aebb42a25426`。ベースは `d9ecc76d24957baf4ba44a608b47870a14746811`。証拠と再現スクリプトは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-appkit-frame.3iSzof/`。比較には同じ候補の日本語UI・Retina 2倍と `PRODUCER_RESKIA_CONTROLS=1` を使い、浮動Properties全体の経路だけを切り替えた。

## ウィンドウ、部分リペイント、IME

- `Start Length Proof.pro` を用いた。浮動窓を410×410 ptから476×483 ptに拡大し、［情報］と［セグメント］を往復し、タイトルバーをドラッグした。両方式でタイトルバーを含む最終位置は `(566,180,476,483)` pt。タブ・グループの罫線、数値欄、無効なチェックボックスと子ビューの重なりを照合した。拡大と移動時の本文比較領域752,640画素のうち746,513画素は各色チャンネルの差が4以内。文字の輪郭に画素差がある。
- キャレットを含む部分リペイントは4×22 pxから、全体の描画面は通常サイズで820×764 px。通常編集時にReskiaラスタのp95は全体10.944 ms（2件）、部分2.315 ms（24件）だった。ウィンドウサイズ変更を含むケースではそれぞれ11.060 ms（3件）、7.315 ms（8件）。計測範囲はCPUラスタまで。画面への提示時間とTimeline再生中の計測は継続項目。`frame-timings.log` と実行ログを参照。
- `Capture Notes.sgp` を別コピーで開き、名前欄の「にほんご」の変換中表示、Escでの取消しとReturnでの「日本語」の確定を照合した。OSの候補位置は両方式とも入力矩形 `(565,226,24,12)` ptに対応し、候補一覧内部255,460画素の最大チャンネル差は2だった。保存SGPは全バイト一致し、入力ソースをABCへ戻した。

## 編集と復旧

数値欄のTab、Esc、Start小節2→3、Undo／Redo、保存と別プロセスでの復元を確認した。両方式の保存SGPは全バイト一致し、SHA-256は `029db4da94e8658a5b53f44826a7c738981433ddfd6ff0d3f40db25955c8fbe3`。切替を有効にした通常試験には `AppKit frame: Reskia CPU raster in AppKit backing image` があり、浮動Propertiesに関するJUCEへの切替は0件だった。

`PRODUCER_RESKIA_TEST_SURFACE_FAILURE=1` でバッキング画像のReskia描画面生成を失敗させた。ログでJUCEへの明示的な切替を確認し、同じ編集と保存を実行して通常試験と全バイト一致した。設定を外して再起動すると、Reskiaに戻り小節3を復元した。その作業コピーを再度開き、小節4へ編集しUndo／Redoの後に保存できた。独立のRIFF解析で9,216 tickを確認した。

初回試作は、既に埋め込んだJUCEビューの不透明属性を変えた際にビューが作り直され、浮動Propertiesの生成時にクラッシュした。埋め込む前にARGBとなる不透明属性を設定し、作成後のビューに描画経路を設定する順に直した。修正後の起動、編集、移動、リサイズと障害時の切替を上記の手順で確認した。初回の候補ハッシュと診断の要約は `pre-peer-fix.sha256` と `early-startup.txt`。

この実機では等倍のディスプレイとバッキング倍率をまたぐ移動は未確認。次はメイン窓と子文書に適用し、重ね順、リサイズ、再生中の更新負荷を比較する。その後に補助窓と一時ビューを含む統合候補を検証する。[台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
