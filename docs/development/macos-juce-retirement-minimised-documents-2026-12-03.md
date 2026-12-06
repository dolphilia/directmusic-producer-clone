# 最小化欄の文書ラベル、閉じるボタンと横スクロール

2026-12-03（日本時間）。最小化欄の復元ラベル、閉じるボタンのアイコンと横スクロールバーをReskiaからAppKitへ直接出す。既存のボタンとViewportが、ラベル、AXでの操作とスクロール位置を扱う。[最小化欄の描画と配置](../../apps/desktop/src/appearance/Workspace.cpp)

比較に使ったarm64実行ファイルは `7c45402600eb1d36f740ea2f984eb45ec997a11d327954c19db786d141c65578`。署名済みZIPから展開した今回の実行ファイルは `031412934932e907192800d9b03f9212ad3ffdaf7a42e7761a02db1e86ca36f9`、ZIPは `010efdb4eb1ff00359806fedfe17a4c176c3a8258e1dd08a6ef64d615ae4bda8`。標準160件と比較159件のCTestを確認した。[候補のハッシュ](../../local/juce-retirement-dec01/minimised-strip-signed.plc66M/sha256) · [標準CTest](../../local/juce-retirement-dec01/minimised-strip-signed.plc66M/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/minimised-strip-signed.plc66M/compat-ctest.log)

`Windows Focus Baseline.pro` を900 ptで開き、DenseStrips、EditPosition、MixedRulers、DockOther、DockTargetを最小化した。DenseStripsの復元ボタンの画面上のX座標は、初期、左端、右端の順に214、508、210 pt。日本語1×／2×と英語2×のAppKit子文書方式が先行と一致した。右端でDockTargetを復元し、DockOtherを閉じた後もTransportはDockTargetを指した。操作前後のProjectと子文書は一致した。[左右端と復元](../../local/juce-retirement-dec01/minimised-strip-proof.MFidIF/final-strip-ja2/) · [AppKit子文書方式](../../local/juce-retirement-dec01/minimised-strip-proof.MFidIF/final-strip-appkit/)

右端の比較では、復元ラベルの文字輪郭で最大128階調、押下時のラベルで最大117階調、閉じるアイコンの領域で最大20階調、左右端のスクロールバーで最大6階調差だった。日本語2×の同じ状態では、診断PNGと実画面の復元欄16,704画素で最大1階調差を確認した。初回障害から再描画し、2×→1×→2×で既存フレームを保持して復旧した。[画素比較](../../local/juce-retirement-dec01/minimised-strip-proof.MFidIF/signed-strip-pixels.txt) · [初回障害と操作復旧](../../local/juce-retirement-dec01/minimised-strip-proof.MFidIF/final-strip-ja1/)

署名済み候補257ファイルと検証資料328ファイルをCT2000X8へ保管し、転送元と各ファイルのハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-minimised-documents-2026-12-03.tsv)
