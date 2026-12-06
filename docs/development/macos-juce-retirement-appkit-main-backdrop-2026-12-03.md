# AppKitメイン窓の背景

2026-12-03（日本時間）。標準起動では、AppKitメイン窓の背面に独立したReskia面を置き、親窓の地色を描く。入力peerを透過にし、AppKitのサイズ変更通知で背景の範囲を更新する。子文書や各ツールバーの固有面は対応する台帳行で扱う。[AppKitの背面](../../apps/desktop/src/appearance/AppKitWindow_mac.mm) · [メイン窓の組立て](../../apps/desktop/src/Main.cpp)

先行arm64実行ファイルは `9212e82b1a8595e875fef2161f5df8f4f44468813830861b3f95218ca8257faa`。署名済みZIPから展開した今回の実行ファイルは `ee1c56745f6be8b9063d995a5676821660d7631cca1fe02086fd782cd541253a`、ZIPは `3d0e2329bc6e94d27c1c457dad369e5541a064b8811a451c17c7512a1b5b0ec7`。標準160件と比較159件のCTestを確認した。[候補のハッシュ](../../local/juce-retirement-dec01/appkit-main-backdrop-signed.5gjFXX/sha256) · [標準CTest](../../local/juce-retirement-dec01/appkit-main-backdrop-signed.5gjFXX/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/appkit-main-backdrop-signed.5gjFXX/compat-ctest.log)

英語2×では、ツールバー右側40,480画素とステータス行横8,060画素が先行候補と一致した。復元後の作業領域は比較した1,630,000画素で最大3階調差、ツールバー右側の診断PNGと実画面は40,480画素で最大2階調差だった。移動・リサイズ、最小化と復元、通常・全画面の別起動、OSのOpenパネルからの復帰を確認した。日本語900 pt・1×で初回障害後の再描画、英語2×でリサイズ障害時の前フレーム保持を照合した。[画素比較](../../local/juce-retirement-dec01/appkit-main-backdrop-proof.t9cvzW/signed-backdrop-pixels.txt) · [英語2×と診断](../../local/juce-retirement-dec01/appkit-main-backdrop-proof.t9cvzW/final-backdrop-en2/) · [日本語1×と初回障害](../../local/juce-retirement-dec01/appkit-main-backdrop-proof.t9cvzW/final-backdrop-ja1/) · [リサイズ障害](../../local/juce-retirement-dec01/appkit-main-backdrop-proof.t9cvzW/final-backdrop-resize/)

`Windows Focus Baseline.pro` の作業コピーでAppKit子文書方式も開き、移動・最小化と最大化の往復、横Sequenceの再生とズーム、Stopを照合した。48 kHzのCore AudioコールバックでStopまでに43,902の非ゼロフレームを処理し、外部コールバック欠落と音声期限超過は0件、停止後のブロックは無音だった。試験前後でProjectと子文書は一致した。[AppKit子文書と再生](../../local/juce-retirement-dec01/appkit-main-backdrop-proof.t9cvzW/final-backdrop-workspace/)

署名済み候補257ファイルと検証資料277ファイルをCT2000X8へ保管し、転送元と各ファイルのハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-appkit-main-backdrop-2026-12-03.tsv)
