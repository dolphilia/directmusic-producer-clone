# ウィンドウ内のメニューと子窓の下地・影

2026-12-03（日本時間）。署名済みZIPから展開したarm64実行ファイルは `b38fd14d239fd3745afcefaa3df8a7fa141aaefb6663f11b806ffe0cc8959361`、ZIPは `d99956602a91246b6532fb4d20c863ab3d2b37c8a1f54e4e5b1b97a70fccf19c`。標準160件と比較159件のCTestを確認し、CT2000X8への転送後に署名とファイルを照合した。[候補とハッシュ](../../local/juce-retirement-dec01/workspace-menus-retirement-signed.lrHLVG/) · [保管台帳](../../local/external-storage/juce-retirement-workspace-menus-2026-12-03.tsv)

## メニュー

Edit、View、Window、Add-Ins、Help、Chordmapと最大化した子窓のメニューをReskiaからAppKitへ提示した。操作は既存のメニューモデルを通り、無効な項目はAXで名前と無効状態を返す。子窓の4つの絵は固定SVGを使う。背の高いサブメニューがメニュー行に重なる場合は、重なった範囲でサブメニューがクリックを受け取る。FileのImportは先行候補と行の左端639 pt、幅250 pt、高さ22 ptが一致した。[組立て](../../apps/desktop/src/Main.cpp) · [メニューの共用面](../../apps/desktop/src/appearance/NativePopupMenuLook.h) · [Importの矩形](../../local/juce-retirement-dec01/workspace-menus-accepted.b38fd14d/operation-values.txt)

`Windows Focus Baseline.pro` の別コピーで、英語1280 pt・2×と日本語900 pt・1×を照合した。ViewからTransport、Wave Variationへ進み、32とAutoの選択とチェックを確認した。EditのInsertからTrackへ進んでEsc、Windowから最大化して子窓メニューで復元、Add-InsのMessage Windowの開閉、HelpのContents、Fileから開くOSパネルのCancelと保存を確認した。AppKit子文書方式でもEditからHelpまでの共通操作を照合した。`Path Study.pro` のChordmapからMap Detailsを開き、編集を加えずChord Path and Signpostsへ戻った。[操作記録](../../local/juce-retirement-dec01/workspace-menus-accepted.b38fd14d/)

英語のEditに初回障害、日本語のViewに倍率変更障害を発生させ、復旧後に操作を続けた。Import、Wave Variationの日英、子窓メニューの診断PNGはそれぞれ実画面と最大1階調差だった。[診断と画面の比較](../../local/juce-retirement-dec01/workspace-menus-accepted.b38fd14d/region-pixels.txt)

## 子窓の下地と影

標準の共有peerでは、子窓の下地をpeerの背後のReskia面に置き、細い枠を前面のキャプション面に加えた。背面文書の本文にかかる影は前後関係から見える範囲を求め、作業領域のReskia面で描く。標準の共有peerでJUCEの `DropShadower` を停止した。診断PNGの採取でpeerが透明にした箇所には、画面表示済みのReskiaバッキングを背面から合成する。[子窓の下地と影](../../apps/desktop/src/appearance/Workspace.cpp) · [診断での合成](../../apps/desktop/src/sequence/SequenceView_mac.mm)

英語2×の子窓の移動・重なり、最小化からの復元、最大化、全閉鎖を比較した。比較した2,727,432画素では、最大化と全閉鎖が先行候補と一致した。重なり変化時の最大差は影の縁の8階調だった。診断PNGの本文領域2,044,720画素は先行候補と全画素一致した。日本語1×で下地の初回障害、英語2×で子窓を表示したまま作業領域の倍率変更障害を起こし、復旧後の操作を確認した。[画素の集計](../../local/juce-retirement-dec01/workspace-menus-accepted.b38fd14d/region-pixels.txt) · [日本語の初回障害](../../local/juce-retirement-dec01/workspace-menus-accepted.b38fd14d/integrated-ja1-body-fault/) · [倍率変更障害](../../local/juce-retirement-dec01/workspace-menus-accepted.b38fd14d/integrated-en2-shadows-resize/)

Velocityの横Sequenceを48 kHzで再生し、ズームとStopを照合した。Stopまでに33,015非ゼロフレームを処理し、コールバック欠落・音声期限超過は0件、停止後のブロックは無音だった。比較したProjectと子文書は試験前後で一致した。[再生と停止](../../local/juce-retirement-dec01/workspace-menus-accepted.b38fd14d/operation-values.txt)
