# 横Timeline下端の時間ズーム

横Segment下端の拡大・縮小ボタンを専用Reskia面で描く。既存ボタンから有効・ホバー・押下の状態を受け取り、スクロールバーと共用のベベルとアイコンを表示する。縦へ切り替えると横の面を隠し、横へ戻したときに元の時間倍率と操作を利用できる。標準構成で横SegmentのCanvasからJUCEによる下端の塗りを外した。ボタンの操作とAXは既存のホストが扱う。

比較は `6c06888682aa74034e4463f72bef5499061182c0edd178d4419afadaa585cf24`。署名ZIPから展開した候補は `045e40273fc687f0c5301c2ff20368eedd73810d540e6e005aa9a16533d626a2`、ZIPは `445adfe54b14d30ff0f7d89057f4c56cf27603d7ab5109952c39f0f18a4da036`。標準160件と比較159件のCTestが通過した。保管先と作業先で候補257ファイル、証拠77ファイルおよび署名を照合した。[候補](../../local/juce-retirement-dec01/horizontal-time-zoom-signed.HuZo5t/) · [保管台帳](../../local/external-storage/juce-retirement-horizontal-time-zoom-2026-12-03.tsv)

英語2×の1280 pt窓で `Meter Study.pro` を開いた。ポインターを押した状態と放した後の1.25倍、縮小で元の倍率、縦・横の往復と再度の拡大、上限での拡大無効と縮小での再有効化を確認した。AXの座標は先行と一致した。押下と上限時の各2,312画素中、4階調を超えた差は175画素と146画素、最大成分差は共に43だった。実画面と全窓の診断PNGを採取した。[英語2×の画面と操作](../../local/juce-retirement-dec01/horizontal-time-zoom-accepted.045e4027.9x5n2Ulj/signed-en2/) · [画素差と抜粋](../../local/juce-retirement-dec01/horizontal-time-zoom-accepted.045e4027.9x5n2Ulj/zoom-difference.txt)

日本語1×では初回サーフェス障害を注入し、AppKitの状態表示後に専用面が復旧した。縦から横へ戻って拡大でき、試験終了時にディスプレイを元の2×へ戻した。次はmacOSメニューバーのコマンドをAppKitに接続する。[日本語1×の復旧](../../local/juce-retirement-dec01/horizontal-time-zoom-accepted.045e4027.9x5n2Ulj/signed-ja1-fault/)
