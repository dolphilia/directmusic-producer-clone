# メイン窓と子文書をReskiaからAppKitへ提示

2026-11-29。浮動Propertiesで試作した経路を、AppKitのメイン窓と作業領域の子文書に適用した。`PRODUCER_APPKIT_WINDOWS=1` と `PRODUCER_APPKIT_RESKIA_FRAME=1` を指定すると、Reskiaが各ビューのARGBバッキングに描画し、AppKitが提示する。クリップと前後関係は既存のAppKitビューを使う。すでにReskiaキャンバスに描いている場合は、Sequenceや共通部品のための中間描画面を省く。[メイン窓](../../apps/desktop/src/Main.cpp#L12825) · [子文書](../../apps/desktop/src/appearance/Workspace.cpp#L56) · [Sequenceの描画範囲](../../apps/desktop/src/editors/Timeline.cpp#L3966)

[診断用PNGの回帰](#診断用pngの回帰)は、後続のHelp修正を含む展開候補で確認した。

通常構成とReskia構成のarm64 Releaseを構築し、CTestは各159件成功した。メイン窓と子文書の比較候補のSHA-256は `3e006264dff5cf71b656f3466998a1acde2f7c63de596933b14a6200a81e4e96`。描画ログで実際の出力先を識別する修正を加えた計測候補は `d5474cf6c0be7f74e819a0762de06b74f1f37ebe77c428fd5fd3452a98189ff3`。ベースは `d9ecc76d24957baf4ba44a608b47870a14746811`。証拠、入力と候補のハッシュ、設定と操作スクリプトは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-appkit-workspace.pxONjn/` にある。

## ウィンドウと編集の照合

`Windows Focus Baseline.pro` の別コピーを日本語900 pt・Retina 2倍の同じAppKit窓で開いた。VelocityとEditPositionを重ねて表示し、背面のVelocityのタイトルをクリックして前面とTransport対象を切り替えた。EditPositionを手前に戻して子窓を移動・リサイズし、最小化すると対象がVelocityへ戻った。最小化欄から復元して最大化した。重なっている画面の本文675,120画素中673,492画素はRGB各成分の差が4以内。文字の輪郭に画素差があった。

EditPositionの音符を削除して保存し、Undoで入力SGP、Redoで編集後SGPに全バイト一致することを確認した。別起動で保存結果を復元し、旧経路と同じSHA-256 `2f0937e9e4d6f6d4264bf36f45c96de3b845e35a0fe873d6973d91ac390a3351` になった。独立のRIFF解析で、変更は音符を含む `seqt` の84→24 bytesに限られた。他のSGP 6本は入力と一致した。メイン窓は両方式とも1920×1080 ptの全画面から900×623 ptへ戻り、通常の境界リサイズで968×685 ptになった。この全画面の往復とリサイズでEditPositionの選択を保持した。

描画面を強制的に失敗させた候補でも同じ窓操作、削除・Undo／Redo、保存を確認した。実行ログにJUCEへの明示的な切替があり、保存SGPは通常試験と全バイト一致した。強制失敗を解除して別プロセスで開くと、ReskiaによるAppKitバッキング描画へ戻り、保存状態を復元した。`tree-reskia-{frame,framework,frame-failure}/` と各実行ログを参照。

## 再生中の描画と音声

`Event Track Study.pro` を同じ候補と英語1280 pt・Retina 2倍で開き、再生中に水平ズームを5往復した。旧経路でCanvas描画のp95は10.534 ms（139件）、バッキングへ直接描画する経路では7.631 ms（145件）。後者のメインと子文書を含むCPUラスタ区間のp95は10.263 ms（299件）。画面に提示するまでの時間は計測に含まない。`profile.json` と診断ログを参照。

両方式とも内蔵出力の48 kHz Core Audio callbackに非ゼロ出力があり、ルーティング、Script、レンダー期限超過と外部コールバック欠落は0件。停止後のpeakは0。別にVelocityを0〜12,288 tick、48 kHz・16-bitステレオ384,000フレームで書き出し、WAVが全バイト一致した。SHA-256は `64be34cfa63cc94588dc840f474ece69c66dc54dec33a6f1fc8c81670d9243e6`。

同じ計測候補のEditPositionを開き、ピアノロール上で7,520 tickを選んでから白鍵と黒鍵をクリックした。両方式で時刻を保持し、試聴回数が0→1→2と進み、半透明の位置矩形は横位置を保って音高方向へ移動した。入力SGPは全バイト一致。証拠は `position-reskia-{framework,frame}/`。

## 表示メニューの重なりと展開候補

ウィンドウ内の［表示］メニューが子文書の背後に隠れる場合があった。AppKitの子文書がある窓では、メニューバーのドロップダウンを独立ポップアップとして表示するようにした。クラシックの枠線をポップアップ自身で描き、子文書より上へ配置する。[メニューの配置](../../apps/desktop/src/appearance/ProducerLook.cpp#L1385)

修正後のarm64 ReleaseをZIPにし、空のディレクトリに展開してコード署名とReskia同梱を確認した。ZIPのSHA-256は `91b974ad274d8410a7d178e5bc37224e9d27b5291cfe12307ab6ddc52994ea00`、実行ファイルは `a875ac0c6aa6d330518e8035f32ef9b5029afff9dff5b3ead931f3a730edd1a6`。展開した同一バンドルで［表示］メニューの矩形 `(145,73,294,469)` ptを確認し、子文書の上に全幅が表示された。旧経路とReskiaのバッキング経路で比較した493,920画素が完全一致。Escで何も変わらず、再度開いて［拡大］をクリックすると倍率0.375→0.46875、時刻0 tickと対象Velocityを保持した。Project一式も変化しなかった。画像は `tree-reskia-{frame,framework}-menu/` と `menu-pixels.log` を参照。

同じ展開候補のバッキング経路で、2文書の編集・保存・別起動、子窓とメイン窓の操作を再試験した。保存SGPと位置は上記の比較に一致した。通常ログでメイン窓と子文書のバッキング利用を確認した。独立したメニューの最終出力は既存の一時窓の経路を使う。補助窓・ダイアログ、一時ビューの最終提示、等倍とバッキング倍率の切替、および統合候補全体の暗黙のフォールバック検査を残す。今回の候補の既定切替は保留する。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

## 診断用PNGの回帰

候補 `f18a7de931b3653691aae9d05e14d7a4c116e18f4c254c9405a135c986c10d66` に `--snapshot`、`--snapshot-reskia` と6秒の待ち時間を指定し、別コピーの `Windows Focus Baseline.pro` を開いた。TreeからEditPositionを開き、整列ボタンでVelocityの手前に重ねた。保存された900×595 pxのPNGで両文書のキャプション、手前のEditPositionの罫線と音符を確認した。通常ウィンドウがCoreGraphicsとReskiaの場合でPNGは全バイト一致し、SHA-256は `c2b28b2d1e96841663a7ad29e44b9a1767db17c017f76ea5b9215faa526d4c93`。Projectのファイルも入力と一致した。証拠は外部ディスクの `scratch/reskia-help-scroll.Cu4laC/live/diagnostic-snapshot/`。PNGを書くためのJUCEのオフスクリーン合成と、実機のAppKitバッキングはソースと実行ログで識別した。[診断PNGの実装](../../apps/desktop/src/Main.cpp#L3239) · [子文書の診断合成](../../apps/desktop/src/appearance/Workspace.cpp#L346)
