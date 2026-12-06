# Script PropertiesのLanguage

段階2の1bで、Script PropertiesのLanguageの欄を固定Reskiaの `ClassicComboPaint`、候補一覧をSkParagraphと `ClassicChoicePopup` へ接続した。一覧はPropertiesのAppKit窓内に提示する。Scriptが使う設定では、選択行が変わった時点で既存の編集処理に通知し、開いた一覧と欄に新しい値を表示する。Escで一覧を閉じた後も値を保つ。診断は `--snapshot-alert-choices` で同じ一覧のサーフェスを採取する。[Languageの設定と保存処理](../../apps/desktop/src/editors/ProducerProperties.cpp) · [ネイティブ一覧の入力](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `e704b5485e06ed7defbd3056919433f627fe7c071aef89e561c5fadb2946caf8` |
| 同ZIP | `5ae02ed88ddef22e6c8a54eb3ca009f04ccb1fccd032fb156c2d963af023cb49` |
| 移行候補のarm64実行ファイル | `54b03e8ef2c889e5288bea53efc640e2293d61a37509d9b235098bd8dfcad57e` |
| 同ZIP | `9f28f0a4914b3033e6c7e01f0021556b45cf7141c75492e53ecd3e80b7f682cb` |
| 固定Reskiaライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `LangTraceTest.pro` | `2972f2a59ce016344aa08fcb1acac7630d9ef00df2c7f06e2082967dfbe8a393` |
| `Script5.spp` | `5b05b15e0fe7d0fec21fa7185d4286ead4ed77b3b834c282bb04780a164c2547` |
| `BGPredawn.sgp` | `8807362e5ed351d649a8d287e484fdbc5d8c18ac6c47205240de53a887e2f99e` |
| 起動設定の原本 | `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15` |

署名済みZIPを空の場所に展開し、arm64、アドホック署名、標準Releaseの全160 CTest、Reskia無効の比較構成の全159 CTestを確認した。専用描画ターゲットの `ClassicComboPaint.cpp` と `ClassicChoicePopup_mac.mm` のコンパイル依存にJUCEヘッダーは0件。未stripの `libproducer_sequence_raster.a` にJUCEの未定義シンボルは0件だった。[候補・署名・標準CTest・コンパイル依存とシンボル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/script-language-native/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-script-language-ctest.log>)

## 英語1280 pt・2×の通常操作と保存

候補ごとに素材3ファイルの別作業コピーを作り、`--open`、`--ui-settings`、`--monitor-probe` で起動した。画面比較では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を `1` に設定し、音声ハードウェアを開かない試験用ライブラリを使った。Treeで `Script5.spp` の子を選び、F11でScript Propertiesを開いた。[先行試験の素材と手順](ui-fidelity-uif-07-338-2026-11-19.md) · [通常操作の再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-script-language.py>)

旧・新とも欄は `896,293,376,22` pt、一覧は `896,315,376,28` pt。AudioVBScript、VBScriptの順序と13 ptの行のクリック領域は一致した。閉じた欄の文字幅は127画素で一致し、通常色の候補行の文字幅の差は1画素だった。閉じた欄では33,088画素中775画素、最初の一覧では42,112画素中1,227画素に輪郭の差があった。診断PNGと通常一覧の差は42,112画素中109画素にある最大RGB差1だった。実行ログでPropertiesのAppKit窓内の専用NSViewを確認した。[矩形、保存、画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-report-en2.json>) · [文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-glyph-bounds-en2.txt>) · [通常画面、診断PNGとログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-commit-new-en2/>)

下矢印で一覧を開いたままVBScriptへ切り替わり、Esc後も欄のフォーカスとVBScriptが残った。ファイル行のDesign／Runtimeから子へ戻るとVBScriptを表示した。Save Fileまで素材3ファイルのSHA-256を保持し、保存後は `Script5.spp` の `scla` だけが変わった。UndoでAudioVBScriptに戻し、Redoして保存した値を別起動で復元した。保存したSPPは両候補で全バイト一致し、SHA-256は `cd77c3b4d17de24a9575fdeb499af69e7c3e496a1fd715e8ec2f95a5a002b589`。[独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-script-language.py>)

## 日英900／1280 pt・1×／2×の比較

英語1280 ptと日本語900 ptの1×／2×で、欄と一覧の矩形、2行のクリック領域、開いたままの即時反映、Esc後のフォーカス、履歴、保存と別起動が比較候補に一致した。日本語2×の一覧の矩形は `516,315,376,28` ptで、英語2×と差分画素数は同じだった。[英語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-report-en1.json>) · [日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-report-ja1.json>) · [日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-report-ja2.json>)

## 初回失敗と倍率往復

英語2×で `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` に設定した。埋め込み一覧にAppKitの `Choices unavailable` が表示され、再描画で2候補を復元した。別の試行では両変数を `resize` に設定して `PRODUCER_APPKIT_WINDOWS` の上書きを外した。2×→1×→2×の往復で前フレームの保持をログで確認し、戻した一覧の42,112画素は往復前と一致した。両試行で復旧後の下矢印・Esc、履歴、SPP保存と別起動のファイル一式が通常試行と一致した。[初回失敗の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-native-initial-failure-en2/>) · [倍率往復の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-native-resize-failure-en2/>) · [復旧後の保存照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-resilience.json>)

## 範囲WAVとCore Audio

VBScriptを保存した別作業コピーから、BGPredawnの0〜7,680 tickを48 kHz・16 bit・ステレオで書き出した。両候補の288,000フレームの無音PCMを含むWAVは全バイト一致し、SHA-256は `2af484fce354d1fb7b8c63f29faf3ee48e0ca262d06ae49ba4f21479c0f1864a`。[範囲WAVと入力ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-audio/>)

別起動して通常のPlay From Startを操作した。48 kHzのCore Audioで両候補がTrackTraceを物理3840 tick・論理4608 tickに1回実行し、`SCRIPT TRACK TEST` を記録した。自然終了まで非ゼロ出力、Scriptエラー、配送ドロップ、外部コールバック欠落、描画締切超過とルーティング欠落は各0件だった。[Core AudioとScript配送の照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-audio/report.json>)

## 共用経路の回帰

英語2×でScript Routineの空一覧と18候補を再試験した。末尾のRoutine18を選んで開き直すとRoutine12〜18を表示し、Esc後の値と保存前の素材を保持した。診断の入口を共用するSignpost Group、Track Group、Activity Levelでも配置・選択・履歴・保存・別起動を再試験した。先行候補と12画像は全画素一致し、Signpost Groupの診断PNGと通常表示の差は25,920画素中25画素にある最大RGB差1だった。[Script Routineの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-routine-regression-en2/>) · [Signpostの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-choices-report-en2-script-language-regression.json>)

## マウス確定と受入範囲

英語2×の別作業コピーでVBScriptの行をクリックした。一覧が閉じて欄へフォーカスが戻り、Undo一度でAudioVBScriptへ戻った。Redo・SPP保存・別起動は下矢印を使った試行と全バイト一致し、ファイル行から子への復帰でも値を保持した。[旧候補のマウス操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-pointer-old-en2/>) · [移行候補のマウス操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-pointer-new-en2/>)

候補 `54b03e8e…` でLanguageの閉じた欄と埋め込み一覧を受け入れた。標準Releaseでは専用Reskia／AppKitへの提示で通常表示、診断と復旧を処理する。既存欄が値と入力を保持し、旧一覧は比較構成と移行前の欄で使う。外部ディスプレイのEV2785一台で試験した。異なる倍率の実機間での移動は統合試験に引き継ぎ、一覧が開いているときの位置と選択、Escと保存・別起動を再試験する。

## 次の入口

同じ候補の英語1280 pt・2×で、`Param Proof.pro` のTreeから `Velocity Arrangement.sgp` を開き、Velocityのカーブを選んでF11を押した。Parameter Curve PropertiesのType欄は `899,536,370,24` pt、一覧は `899,512,370,114` pt。Instant、Linear、Exponential、Logarithmic、Sineの5候補と、Esc後のLinear、欄へのフォーカス復帰、開始値0.25000と終了値0.75000、素材の保持を照合した。次は同じType欄と一覧を移し、範囲と端点を維持した図形の変更、Undo／Redo、保存・別起動と固定範囲WAVを照合する。[Type欄の基準画像、AXと入力ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-type-baseline-en2/>) · [先行のParameter Controlの保存試験](macos-juce-retirement-parameter-rows-2026-11-30.md)
