# ウィンドウ全体の旧描画切替の削除

JUCEのウィンドウ用ARGBバッキング全体をReskiaで描き直す試験経路を削除した。アプリのLookAndFeelから独自のコンテキスト生成とポップアップの描画エンジン選択を外し、メイン・浮動・文書の窓作成から専用の切替を外した。既存のAppKitウィンドウと各専用Reskia面を使用する。標準の実行ファイルから旧 `FrameContext` の入口と、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_APPKIT_RESKIA_PROFILE`、`PRODUCER_RESKIA_TEST_FRAME_FAILURE_ONCE` の文字列が消えたことを確認した。段階6の残件には部分画像の `RasterContext` とウィンドウ内のJUCE peerがある。[AppKitの窓](../../apps/desktop/src/appearance/AppKitWindow_mac.mm) · [LookAndFeel](../../apps/desktop/src/appearance/ProducerLook.cpp)

先行の実行ファイルは `2883b659…`。展開した署名済み候補は `f8a55e5dfdd159cadd871a7c5de5d5d372a8cbd3991663f750f172da3cae98bd`、ZIPは `4d1641ae4209022a2e5d16ba730c08add32dad4e05a3435c67d638884ee0516b`。標準160件と比較159件のCTestが通過した。候補253ファイルと証拠81ファイルを保管先と照合した。[保管台帳](../../local/external-storage/juce-retirement-whole-frame-2026-12-03.tsv)

- 両候補で空白・引用符・日本語を含む作業パスから `Meter Study.pro` を直接起動し、入力のハッシュが一致した。実際の全窓診断PNGは全バイト一致し、SHA-256は `6642eac2c1a34232556e0b91b46490c0548b5902a4fb2c48bd974c6f61856bf6`。LaunchServicesからも起動し、診断PNGを出力した。
- 両候補でメイン窓の最小化・復元と閉じる操作を確認した。新候補でメニューのVariation切替、Settings、参照Projectパネルを通し、編集後の終了確認を取り消してから終了時に変更を破棄した。
- 両候補の48 kHz Core Audio callbackで再生・停止・再演奏を確認した。新候補の発音フレームは初回12,428、合計35,096で、2回の停止ピークは0だった。音響録音と聴取は最終候補に引き継ぐ。
