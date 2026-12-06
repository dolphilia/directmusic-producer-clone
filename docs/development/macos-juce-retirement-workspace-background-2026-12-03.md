# 作業領域の背景と露出部の影

2026-12-03（日本時間）。子窓の外に見える作業領域の背景とそこに落ちる影をReskiaで描き、AppKitに提示する。前回と現在の露出領域、移動した影の範囲を使って更新を絞る。通常の共有peerでは、子窓の上に重なる既存の影を子窓枠の移行へ引き継ぐ。[作業領域の更新](../../apps/desktop/src/appearance/Workspace.cpp) · [矩形影の描画](../../apps/desktop/src/sequence/SequenceRaster.cpp)

先行arm64実行ファイルは `70a5f79dfeb80df7974bc81141aff1b0047b0d910791b227b462ba47c0ed66cd`。署名済みZIPから展開した今回の実行ファイルは `7c45402600eb1d36f740ea2f984eb45ec997a11d327954c19db786d141c65578`、ZIPは `8ab0291cf7740172896fef63ef3bda35a6452c921025b48a3994631b7d877e01`。標準160件と比較159件のCTestを確認した。[候補のハッシュ](../../local/juce-retirement-dec01/workspace-background-signed.qGpU6J/sha256) · [標準CTest](../../local/juce-retirement-dec01/workspace-background-signed.qGpU6J/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/workspace-background-signed.qGpU6J/compat-ctest.log)

`Windows Focus Baseline.pro` でDenseStripsを開いて移動し、Velocityを前面にして最小化・復元、最大化・復元、全閉鎖を照合した。英語1280 pt・2×の比較領域は各状態2,899,520画素。通常方式では最大2階調差、全閉鎖後は一致した。AppKit子文書方式では比較した6状態が画素一致した。試作で子窓周囲に生じた明るい帯は、露出する影を背景と同じ面へ描くことで解消した。[通常方式の比較](../../local/juce-retirement-dec01/workspace-background-proof.JByJ4U/final-workspace-initial/) · [AppKit子文書方式](../../local/juce-retirement-dec01/workspace-background-proof.JByJ4U/final-workspace-appkit/) · [画素比較](../../local/juce-retirement-dec01/workspace-background-proof.JByJ4U/signed-workspace-pixels.txt)

日本語900 pt・1×の全閉鎖後は、実画面と診断PNGの背景162,600画素が一致した。初回障害からの再描画と、1×→2×→1×の倍率変更での既存フレーム保持を確認した。Velocityを復元した後に横Sequenceを再生してズームし、Stopまでを照合した。48 kHzのCore AudioコールバックでStopまでに30,626の非ゼロフレームを処理し、外部コールバック欠落と音声期限超過は0件、Stop後の測定ブロックは無音だった。作業コピーのProjectと子文書は操作前後で一致した。[日本語の診断と倍率変更](../../local/juce-retirement-dec01/workspace-background-proof.JByJ4U/final-workspace-ja1/) · [再生中のズーム](../../local/juce-retirement-dec01/workspace-background-proof.JByJ4U/final-workspace-replay-en2/playing-zoom.png) · [Stopの記録](../../local/juce-retirement-dec01/workspace-background-proof.JByJ4U/final-workspace-replay-en2/stopped.json)

署名済み候補257ファイルと検証資料641ファイルをCT2000X8へ保管し、転送元と各ファイルのハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-workspace-background-2026-12-03.tsv)
