# Echoカーブ専用フォームのType

段階2の1bで、`ProducerProperties::ParameterCurvePanel` のTypeに `ProducerListComboBox::useNativeList` を接続した。標準macOS Releaseの欄は `ClassicComboPaint`、一覧はSkParagraphと `ClassicChoicePopup` を使い、AppKitが専用面を提示する。既存の行順、値ID、使用条件、`param.shape` の更新を引き継ぐ。診断は `--snapshot-alert-choices` で通常の一覧と同じ面を採取する。開始条件のチェック、Flip、時間と値の欄には共用部品の旧描画が残る。[専用フォームと診断入口](../../apps/desktop/src/editors/ProducerProperties.cpp) · [既存の専用一覧](../../apps/desktop/src/appearance/ProducerLook.cpp)

## 候補と素材

| 対象 | SHA-256 |
|---|---|
| 比較実行ファイル | `562e83d11090a76a552d23fb43a76736bbdf8ab289a8cc03c97a9073cba11e50` |
| 比較ZIP | `2ca1c9af06766c1f5e3feae25ffd6e328cef0d7bae67e1d04afb07b22f8e66bc` |
| 新実行ファイル | `23e93cfb174c1c9eb0da422896d344620b19e4e38c206aecc32b1a98ea8f05d8` |
| 新ZIP | `c43f80639ebb948812a2d82527ca2c4aa0b1986eb2158894572ed7e7e0860a24` |
| 固定Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| Case.pro | `8c6a27cef1f122f5672b442a81f74af5d1eca099155666d4676ee1b5bcaf583f` |
| SfxAlarm.sgp | `df142a256145a7e98e9e8d3b6d1608bcabbb0f07cbcb1a5e8c7cd01ba9b1562b` |
| SfxAlarm.wvp | `2ce761c2898831ae0ec26c5d0b314fe18147c04e9342cfaf7d11e0b4317498cf` |
| 比較のUI設定 | `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15` |

素材は横Timelineの比較から引き継いだ。両候補で素材3ファイルの別作業コピーを用意し、`--open`、`--ui-settings`、`--monitor-probe` で起動した。画面試験では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を `1` にし、音声ハードウェアを開かない試験用ライブラリを使った。[横TimelineのEcho試験](macos-juce-retirement-parameter-rows-2026-11-30.md)

アドホック署名済みZIPを空の場所に展開し、arm64と署名、標準Releaseの全160 CTest、Reskia無効の比較構成の全159 CTestを確認した。専用描画ターゲットの `ClassicComboPaint.cpp` と `ClassicChoicePopup_mac.mm` のコンパイル依存にJUCEヘッダーは0件。未stripの `libproducer_sequence_raster.a` にJUCEの未定義シンボルは0件だった。[候補・署名・描画ターゲットの監査](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/echo-parameter-curve-type-native/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-echo-parameter-curve-type-ctest.log>)

## 英語1280 pt・2×の通常入口

`Case.pro` のTreeから `SfxAlarm.sgp` を開き、横TimelineのEcho1:WetDryMix曲線をクリックしてF11を押す。比較候補では時計時刻のStart Time Ms 458、開始値25.000、終了値55.000、Start From Currentがオン、Neutral Valueがオフだった。Typeの閉じた欄は `857,508,114,19` pt、一覧は `857,527,114,57` pt。Sine、Logarithmic、Exponential、Instant、Linearが順に各11 ptで並んだ。EscでLinear、Typeのフォーカス、入力ファイルの全ハッシュを保持した。比較候補ではJUCEの一時窓がリストを所有し、Reskiaへの描画変換を経由するログを得た。[比較候補の画面・ログ・ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-type-baseline-en2/>) · [通常入口の再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/check-echo-parameter-curve-baseline.py>)

新候補では閉じた欄・一覧・候補の矩形と順序、開始条件、Esc後のフォーカスとファイルが一致した。旧・新の比較では欄8,664画素中300画素、一覧25,992画素中2,062画素に差があり、文字と選択表示の範囲に収まった。専用Reskia NSViewのAppKitパネルをログで確認した。`--snapshot-delay-ms 12800` で一覧を開いたまま撮った診断PNGと画面は、25,992画素中165画素に最大RGB差1があった。[新候補の通常画面、診断PNGと実行ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-type-native-diagnostic-en2/>)

同じ通常入口からExponentialを選び、保存、Undo／Redoと別起動を比較した。旧・新の作業コピー、履歴中の値と復元後のファイルは全ハッシュが一致した。独立RIFF照合ではWetDryMixの記録のみ形状値が2→4。Start From Currentのフラグ1、時計時刻の内部表現704〜1720、端点25.0／55.0、Feedbackの記録を保持した。正規化したSGPと比べて変わったのは1バイトで、両候補の保存SGPのSHA-256は `1b0d32e6153ecf2f3199f888303656d93cb7889f2ce061cae4b04a104776ee31`。[編集・履歴と保存の手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-echo-parameter-curve-type.py>) · [矩形・画素と保存の独立照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-type-edit-new-en2/verification.json>)

## 日英900／1280 pt・1×／2×とキー操作

英語1280 ptと日本語900 pt、それぞれ1×／2×で、閉じた欄、5候補のクリック領域と一覧位置、Escとフォーカス復帰が一致した。日本語の欄は `690,435,114,19` pt、一覧は `690,454,114,57` pt。2×で閉じた欄と5候補の文字幅を測った差は日英とも最大1画素だった。旧・新の作業ファイルは4条件とも形状変更・履歴・保存・別起動まで全バイト一致した。英語2×でReturnから一覧を開き、上矢印2回とReturnでExponentialを確定した時も、マウス操作と同じ保存結果だった。[英語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-type-edit-new-en1/verification.json>) · [日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-type-edit-new-ja1/verification.json>) · [日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-type-edit-new-ja2/verification.json>) · [文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-type-glyph-bounds.txt>) · [キー操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-type-keyboard-new-en2/>)

## サーフェス失敗と音声

英語2×でコンボの欄と一覧のサーフェス作成を強制失敗させ、AppKitの状態表示を採取した。標準ホストで2×→1×→2×と往復すると、失敗時に前のReskiaフレームを保持し、再描画後の一覧は通常時の25,992画素と完全一致した。両試験で復旧後にExponentialへ変更し、全段階のファイルハッシュは通常試験と一致した。[初回失敗](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-type-initial-en2/>) · [倍率往復と復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-type-resize-en2/>)

0〜2248 tickの範囲WAVは48 kHz・16-bitステレオ70,237フレーム。編集前とExponential保存後のそれぞれで、旧・新が全バイト一致した。Core Audioの通常再生は両候補でWave 70,235フレーム、非無音96,474フレーム、ピーク0.12800531、コールバック欠落・期限超過・ルーティング欠落が各0件で自然終了した。[範囲WAVとCore Audio](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-type-audio/report.json>)

## Velocityの再試験と受入

診断入口を共用するVelocityのTypeとStart Modeを英語2×で再試験した。通常画像、候補領域、保存、履歴と別起動が前の受入候補と一致し、同候補の診断PNGも取得した。時計時刻で単独選択したEchoのTypeを候補 `23e93cfb…` で受け入れた。音楽時刻と複数選択での有効条件は時刻表・開始条件の試験で照合する。物理画面間の移動と音響録音・聴取は統合試験に引き継ぐ。[VelocityのType](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-type-report-echo-regression-en2.json>) · [VelocityのStart Mode](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-start-mode-report-echo-regression-en2.json>) · [専用フォームの比較](macos-juce-retirement-echo-parameter-curve-frame-2026-12-01.md)
