# メイン窓をAppKitが所有する標準起動

2026-12-03（日本時間）。標準macOSでAppKitがメイン窓の生成、フレーム、移動、全画面、最小化を扱う。入力のpeerはAppKit窓内に置く。最小化・全画面の遷移後はAppKitのビューを再描画し、最小化中に外れたReskia面を再接続する。作業領域の独立したAppKit子文書方式は試験設定で選ぶ。[標準起動](../../apps/desktop/src/Main.cpp) · [AppKit窓の所有と復元](../../apps/desktop/src/appearance/AppKitWindow_mac.mm)

先行arm64実行ファイルは `031412934932e907192800d9b03f9212ad3ffdaf7a42e7761a02db1e86ca36f9`。署名済みZIPから展開した今回の実行ファイルは `9212e82b1a8595e875fef2161f5df8f4f44468813830861b3f95218ca8257faa`、ZIPは `951ef4b5b6281bfe0228554a79ca7f0d83c7a3ca9183dc78062372fa40f92e88`。標準160件と比較159件のCTestを確認した。[候補のハッシュ](../../local/juce-retirement-dec01/appkit-main-window-restore-signed.HmDFeY/sha256) · [標準CTest](../../local/juce-retirement-dec01/appkit-main-window-restore-signed.HmDFeY/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/appkit-main-window-restore-signed.HmDFeY/compat-ctest.log)

英語2×では、保存済みのフレーム `(300, 87, 1100, 718)` ptを復元し、移動とリサイズ後は `(362, 112, 1020, 680)` ptで先行と一致した。OpenパネルのCancel、最小化・復元、全画面と通常サイズの往復、通常サイズの別起動復元を両候補で照合した。今回の候補で全画面のまま終了した設定は `fs 362 140 1020 652`。別起動で全画面になり、Ctrl＋Cmd＋Fで同じ通常サイズへ戻った。日本語900 pt・1×でも同じ一連の操作と別起動を確認した。[先行と今回のフレーム](../../local/juce-retirement-dec01/appkit-main-window-proof.jTxtjA/prior-main-settings-en2/) · [英語2×と全画面の別起動](../../local/juce-retirement-dec01/appkit-main-window-proof.jTxtjA/restore-main-en2/) · [日本語1×](../../local/juce-retirement-dec01/appkit-main-window-proof.jTxtjA/restore-main-ja1/)

最小化・復元後は、子窓を含む作業領域1,630,000画素が先行と一致した。通常状態と復元後のツールバーの最大差は4階調だった。通常の別起動直後は作業領域で452画素の差があり、全子窓閉鎖後の診断PNGと実画面は比較領域900,000画素で一致した。[画素比較](../../local/juce-retirement-dec01/appkit-main-window-proof.jTxtjA/signed-main-shell-pixels.txt) · [診断](../../local/juce-retirement-dec01/appkit-main-window-proof.jTxtjA/restore-main-workspace/)

横Sequenceの再生とズーム、Stopでは、48 kHzのCore Audioコールバックで35,298の非ゼロフレームを処理し、外部コールバック欠落と音声期限超過は0件、停止後は無音だった。WAV／MIDI収録先の決定と両ボタンの有効化を確認した。Project TreeではF2、日本語IMEの候補・取消し・確定、コピーと貼り付け、Undo／Redo、保存と別起動を照合した。改名後のSGPは先行試験と全バイト一致し、SHA-256は `57b2439758c581053b821598d6191959e0f0d5f26c1b5d010bd19c479dfeb823`。入力ソースを試験前に戻した。[再生とStop](../../local/juce-retirement-dec01/appkit-main-window-proof.jTxtjA/restore-main-workspace/stopped.json) · [収録先](../../local/juce-retirement-dec01/appkit-main-window-proof.jTxtjA/restore-main-readouts/midi-destination.ax) · [IMEと別起動](../../local/juce-retirement-dec01/appkit-main-window-proof.jTxtjA/ime/main-appkit-native/)

署名済み候補257ファイルと検証資料768ファイルをCT2000X8へ保管し、転送元と各ファイルのハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-appkit-main-window-2026-12-03.tsv)
