# 横TimelineのVar Switch PointとPattern CC

展開した内蔵PatternのVar Switch PointとPattern CCを横Timelineの専用Reskia面に移した。見出し、Enter／Exitの矩形と反復、選択と和音フラグ、開いたCCの曲線とハンドル、閉じたCCの要約・開閉と位置線を同じ面で描く。切替点と曲線の出現位置は比較構成と共通の計算を使う。

先行の実行ファイルは `0c4aa3f3d1126198e10e6cfc5ff0ddb04ef90dbe5ffc994a910422d43d29e713`。署名済みZIPから展開した候補は `1769ae66cf26f5a56a1bdc42d2b6d6bdccda602efdd3177a412690c70a3a7b17`、ZIPは `882b6d07b910b44ba2698b7e3bad93086ef8e7adbeb503b609165a1892a9f827`。標準160件と比較159件のCTestが成功した。保管先と作業先で候補257ファイルと証拠278ファイルを照合した。[候補](../../local/juce-retirement-dec01/horizontal-expanded-pattern-events-signed.CJ12vO/) · [保管台帳](../../local/external-storage/juce-retirement-horizontal-expanded-pattern-events-2026-12-03.tsv)

英語1280 pt・2×で `Embedded.sgp` のEnter and ExitとVariation 1の無効化、`Single.sgp` のPitch BendにDraw Curveを実行した。3操作の保存SGPはUndo／Redo後に先行候補と全バイト一致した。閉じたCCの開閉ボタンは1,088画素が一致し、Var Switch PointのGridと反復部分は40,000画素で各RGB成分の最大差が16だった。見出しは試作で末尾が隠れたため、既存のラベルと同じ余白を使い、幅に収めた。[表示・保存・比較](../../local/juce-retirement-dec01/horizontal-expanded-pattern-events-accepted.1769ae66/signed/values.txt)

`Single.sgp` は別プロセスで開き、48 kHzのCore Audio再生と即時停止を照合した。519 tickで5,055の非ゼロフレームを処理し、停止後は無音だった。音声処理の期限超過、外部コールバックと経路の欠落は0件だった。両素材の0〜6,144 tickの48 kHz WAVは先行と全バイト一致した。日本語1×では初回のサーフェス作成障害から復旧し、Var Switch PointとVariationのメニューを開いてEscで戻った。[再生・停止と履歴](../../local/juce-retirement-dec01/horizontal-expanded-pattern-events-accepted.1769ae66/signed/) · [範囲WAV](../../local/juce-retirement-dec01/horizontal-expanded-pattern-events-accepted.1769ae66/signed/pcm.json)

展開した見出し、Variationの部品、楽器欄、鍵盤ズームと共通位置線を継続する。
