# Parameter Curve PropertiesのType

段階2の1bで、VelocityカーブのType欄を固定Reskiaの `ClassicComboPaint`、候補一覧をSkParagraphと `ClassicChoicePopup` に接続した。開いた一覧では選択済みの行を閉じた欄に重ねる。行モデル、値の識別子と `param.shape` の編集・履歴は既存のものを使う。ほかのプロパティを表示するために行を再利用したときは、開いているType一覧を閉じる。標準ReleaseでTypeは専用AppKit面に提示し、`--snapshot-alert-choices` は開いている一覧の同じサーフェスを採取する。[欄と診断の実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [専用ポップアップ](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `54b03e8ef2c889e5288bea53efc640e2293d61a37509d9b235098bd8dfcad57e` |
| 同ZIP | `9f28f0a4914b3033e6c7e01f0021556b45cf7141c75492e53ecd3e80b7f682cb` |
| 移行候補のarm64実行ファイル | `f93b3cfaa7f254673181c07310db3492ae6b5d305da067a93270d7c8518d91b5` |
| 同ZIP | `b5dd5543c15cf68813d15719572f42d689f82abe6edc3420a5b0b0b902a51784` |
| 固定Reskiaライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Param Proof.pro` | `5e1823df85497975f85a51761dbbc87e9db2594fa1d7eb47a01dc880f03e9fe4` |
| `Velocity Arrangement.sgp` | `474a7a7009da1a41210759ba3c9e5707fc7f949e8ad32d447f3dcdfe7834f8c0` |
| `Velocity PCM.dlp` | `b0e6fcc0d01496a2adf6b53429d4bd17c4ffcbb8151450bfecf6622d8d68e89d` |
| 今回使用した起動設定の原本 | `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15` |

署名済みZIPを空の場所に展開し、arm64、アドホック署名、標準Releaseの全160 CTest、Reskia無効の比較構成の全159 CTestを確認した。専用描画ターゲットの `ClassicComboPaint.cpp` と `ClassicChoicePopup_mac.mm` のコンパイル依存にJUCEヘッダーは0件。未stripの `libproducer_sequence_raster.a` にJUCEの未定義シンボルは0件だった。[候補・署名・標準CTest・コンパイル依存とシンボル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/parameter-curve-type-native/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-parameter-curve-type-ctest.log>)

## 英語1280 pt・2×の通常操作と保存

候補ごとに素材3ファイルの別作業コピーを作り、`--open`、`--ui-settings`、`--monitor-probe` で起動した。画面比較では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を `1` に設定し、音声ハードウェアを開かない試験用ライブラリを使った。Treeで `Velocity Arrangement.sgp` を開き、Velocityのカーブを選んでF11を押した。[通常操作の再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-parameter-curve-type.py>) · [先行の保存試験](macos-juce-retirement-parameter-rows-2026-11-30.md)

旧・新とも閉じた欄は `899,536,370,24` pt、一覧は `899,512,370,114` pt。Instant、Linear、Exponential、Logarithmic、Sineの順序と各22 ptのクリック領域が一致した。チェック付きのLinearが閉じた欄の位置に重なる。通常色で計測した3候補と閉じた欄の文字幅は一致した。閉じた欄では35,520画素中509画素、一覧では168,720画素中2,365画素に差があった。診断PNGと通常一覧の差は168,720画素中192画素にある最大RGB差1だった。実行ログで専用NSViewを持つAppKitパネルを確認した。[矩形と画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-type-report-en2.json>) · [文字幅の計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-type-glyph-bounds-en2.txt>) · [通常画面、診断PNGと実行ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-type-edit-new-en2/>)

Esc後にLinearとフォーカスを保持し、Exponentialを選んで保存した。UndoでLinearに戻し、Redoして保存した値を別起動で復元した。独立RIFF照合で `prcc` の形状値だけが2から4に変わり、tick 0〜1536、開始値0.25、終了値0.75、Start Modeの値0を保った。旧・新の保存SGPのSHA-256は `de3037edaaf41b6705f19cfdf106473784bbeaf8b5aed8020bcccf696afbf3c4` で、他の2ファイルを保持した。[保存値の独立照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-parameter-curve-type.py>)

## 日英900／1280 pt・1×／2×の比較

英語1280 ptと日本語900 ptの1×／2×で、比較候補と欄・一覧の矩形、5行の順序とクリック領域、Esc後と確定後のフォーカスが一致した。4条件で保存・Undo／Redo・別起動の3ファイルがすべて一致した。日本語2×の欄は `519,536,370,24` pt、一覧は `519,512,370,114` pt。閉じた欄と通常色の3候補を計測したところ、文字幅の差は最大1画素だった。[英語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-type-report-en1.json>) · [日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-type-report-ja1.json>) · [日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-type-report-ja2.json>) · [日本語の文字幅の計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-type-glyph-bounds-ja2.txt>)

## 未知値・サーフェス復旧・音声

`prcc` の形状だけを99にしたSGP（SHA-256 `7193a0fc4c9e654f839c2f6b652a23ab0999ccca88bc0320ed2565a60563ee8a`）を英語2×で開いた。比較候補と同じ未知値表示と一覧配置を確認し、変更と保存、Undoでの99の保持、Redo、別起動の一致を確認した。[未知値の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-type-report-preserved-en2.json>)

英語2×で初回サーフェス作成を失敗させ、AppKitの状態表示を撮影した。既存サーフェスでは2×→1×→2×の倍率往復で失敗させ、前のReskiaフレームを保持したログと復旧後の画像を得た。両方で復旧後に編集し、通常試験と全工程のファイルハッシュおよび別起動後の作業コピーが一致した。倍率往復後は一覧と候補の矩形が一致した。168,720画素中の差99画素は各行の文字の輪郭にあり、最大RGB差2だった。枠とチェック位置の画素は一致した。[初回の状態表示とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-type-native-initial-failure-en2/>) · [倍率往復の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-type-native-resize-failure-en2/>) · [行内の差分位置](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-type-resize-pixel-regions.txt>)

0〜6144 tickの48 kHzステレオWAVは各384,000フレームで、旧・新のSHA-256が編集前どうしと編集後どうしで一致した。保存したExponentialを通常のPlay From Startで再生したCore Audio実機試験では、両候補とも自然終了し、DLS 384,000フレーム、非無音372,000フレーム、コールバック欠落・期限超過・ルーティング欠落各0件だった。[範囲WAVとCore Audio](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-type-audio/report.json>)

## キーボード操作と受入

英語2×でTypeへフォーカスを戻し、Returnで一覧を開いて下矢印でExponentialを強調し、Returnで確定した。候補間とマウス操作の全ファイルハッシュが、編集前から保存・履歴・別起動まで一致した。診断入口を共用するScript PropertiesのLanguageも英語2×で再試験し、Esc、保存・別起動と診断PNGを確認した。[旧候補のキー操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-type-key-confirm-reference/>) · [新候補のキー操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-type-key-retry-new/>) · [Languageの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-report-regression-en2.json>)

標準Releaseの対象欄と一覧を受け入れた。倍率の異なる物理画面間の移動と音響録音・聴取は統合試験に引き継ぐ。同じPropertiesを下にスクロールして開くStart Modeは、次の候補で移行しTypeも再試験する。[Start Modeの移行前操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-start-mode-baseline-en2/>)
