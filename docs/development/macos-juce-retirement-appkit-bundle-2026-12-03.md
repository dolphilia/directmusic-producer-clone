# 標準macOSバンドルのCMake定義

標準のmacOSアプリを製品側の `MACOSX_BUNDLE` と `Info.plist.in` で構成した。既存のRelease／Debugの出力先と実行ファイル名を使い、AppKitメニューで使用しなくなった `RecentFilesMenuTemplate.nib` の同梱を外した。比較構成のバンドル定義はJUCEを使う。[CMakeの構成](../../apps/desktop/CMakeLists.txt) · [バンドルのメタデータ](../../apps/desktop/Info.plist.in)

先行のAppKit起動候補は `86fcda60a655d9ff5d984db18c93990d42ed75f5d810c6a19a6391a3fbd0387c`。標準はRTL9210B-CG上の空のビルド先を `macos-release` プリセットで構成した。署名済みZIPから展開したarm64候補は `9db2d2e86734737684468cd8e2ce7ddf2ca22bd4b4f95729f776937c7a7a7790`、ZIPは `69cfb170bd836359fd3e59e766061f6a4b6df25512e3754173571140b7534cfe`。固定Reskiaのハッシュ、先行と同じバンドル情報、残る119資源のハッシュを照合した。標準160件と比較159件のCTestが通過し、候補257ファイル、証拠54ファイル、保管した候補の署名を確認した。[クリーンビルドと候補](../../local/juce-retirement-dec01/appkit-bundle-build.yQR6gdum/) · [資源の比較](../../local/juce-retirement-dec01/appkit-bundle-build.yQR6gdum/resources.json) · [保管台帳](../../local/external-storage/juce-retirement-appkit-bundle-2026-12-03.tsv)

展開候補で直接起動とLaunchServices、診断PNG、メイン窓の最小化と復元、保存確認をEscで閉じた後の再終了を再試験した。48 kHzの再生で最初は11,404有音フレーム、再演奏後は累計34,584フレーム、停止後のピークは0だった。アプリのGUI依存には既存のJUCE peer、`juce_gui_basics` と `juce_graphics` が残るため、次にOSパネルや既存コントロールの依存を追う。[起動と音声](../../local/juce-retirement-dec01/appkit-bundle-accepted.9db2d2e8.l58hGOXk/bundle-cli/) · [メニューと終了](../../local/juce-retirement-dec01/appkit-bundle-accepted.9db2d2e8.l58hGOXk/bundle-menus/)
