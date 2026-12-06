# 子窓のキャプション、枠とボタン

2026-12-03（日本時間）。子窓の活性・非活性のキャプション、枠とリサイズの濃淡、最小化・最大化・閉じるボタンをReskiaからAppKitへ提示する。最大化時に親のメニュー行へ出るボタンも同じ描画を使う。通常方式では前面の窓の影を背後のキャプションとボタンに重ねる。子窓本文の下地と、本文に重なる共有peer側の影は引き継ぐ。[子窓と重ね順](../../apps/desktop/src/appearance/Workspace.cpp) · [ボタン描画](../../apps/desktop/src/appearance/ProducerLook.cpp)

先行arm64実行ファイルは `7c45402600eb1d36f740ea2f984eb45ec997a11d327954c19db786d141c65578`。署名済みZIPから展開した今回の実行ファイルは `2ad170656cb0d89483441d71ef48d43cc69879c92784b19d07f6972e6ce02288`、ZIPは `2e050806e19538fcf411d1bb65b26df65ce7072db42f5c38b7fbead6ec3033df`。標準160件と比較159件のCTestを確認した。[候補のハッシュ](../../local/juce-retirement-dec01/child-window-chrome-signed.dB1KDg/sha256) · [標準CTest](../../local/juce-retirement-dec01/child-window-chrome-signed.dB1KDg/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/child-window-chrome-signed.dB1KDg/compat-ctest.log)

`Windows Focus Baseline.pro` でDenseStripsとVelocityを重ね、通常方式とAppKit子文書方式で前面切替、最小化のホバー・押下、復元、最大化・復元、全閉鎖を照合した。先行との英語2×の比較では、編集面の1,309,440画素、最小化ボタンのホバーと押下は一致した。活性のグラデーションと左側の影は最大3階調差、下端と下側の影は最大2階調差だった。キャプション文字の輪郭、外枠の隅、ボタンの一部には差を記録した。日本語900 pt・1×では診断PNGと実画面のキャプション領域4,200画素で最大1階調差。初回障害からの再描画、1×→2×→1×での既存フレーム保持と表示の復旧を確認した。[通常方式](../../local/juce-retirement-dec01/child-chrome-proof.gBgdEd/final-chrome-standard/) · [AppKit子文書方式](../../local/juce-retirement-dec01/child-chrome-proof.gBgdEd/final-chrome-appkit/) · [日本語と倍率変更](../../local/juce-retirement-dec01/child-chrome-proof.gBgdEd/final-chrome-ja1/) · [画素比較](../../local/juce-retirement-dec01/child-chrome-proof.gBgdEd/signed-child-chrome-pixels.txt)

DenseStripsの右下を掴んで幅を53 pt縮め、Velocityを子窓の閉じるボタンで閉鎖した。Velocityを戻した後、横SequenceでズームとStopを確認した。48 kHzのCore AudioコールバックでStopまでに30,142の非ゼロフレームを処理し、外部コールバック欠落と音声期限超過は0件、Stop後のブロックは無音だった。Projectと子文書は試験前後で一致した。[リサイズと個別閉鎖](../../local/juce-retirement-dec01/child-chrome-proof.gBgdEd/final-chrome-resize-replay/) · [Stopの記録](../../local/juce-retirement-dec01/child-chrome-proof.gBgdEd/final-chrome-resize-replay/stopped.json)

署名済み候補257ファイルと検証資料642ファイルをCT2000X8へ保管し、転送元と各ファイルのハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-child-window-chrome-2026-12-03.tsv)
