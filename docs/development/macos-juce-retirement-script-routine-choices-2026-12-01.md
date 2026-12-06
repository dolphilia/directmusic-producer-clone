# Script RoutineのScript・Routine欄

段階2の1bで、浮動PropertiesとモーダルのScript・Routineを固定Reskiaの `ClassicComboPaint` とSkParagraph、AppKitの `ClassicChoicePopup` へ接続した。モーダルの一覧では選択済みの行を欄に揃える。浮動の一覧は15 ptの行、最大7行、空の一覧の高さ167 pt、長い一覧の17 ptのスクロールバーを使う。Scriptを選び直すと開いているRoutine一覧を閉じ、既存の編集コマンドと保存処理へ選択値を渡す。通常の候補と同じ面を `--snapshot-alert-choices` で採取する。[実装](../../apps/desktop/src/editors/TimedEventDialogs.cpp) · [Script行の比較素材](macos-juce-retirement-trigger-script-rows-2026-11-30.md)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `249b5558d1828856f1cda9dbe9a7ede9e9650dde6f7f6fe2be8c8f5fdeb602e7` |
| 比較用ZIP | `51af7afa6e5813ede1b3cd86c2dc10d6b2e871785a53e8355efc6bfb9f93cacc` |
| 初回移行候補のarm64実行ファイル | `2d0f06e286e4c5bb0afef44220b103c2d1e0e6595f7dbad8de4dc853d8ac4e15` |
| 初回移行候補のZIP | `551840343aff2a445fb94b8cc7221312eb10eae17a35aebf266eb8ca98d4eb86` |
| スクロールバー調整後のarm64実行ファイル | `2e03caa95c2bc41a27031e8447251437d196a1c0833bbaec5caee4e7fb4a0c85` |
| 同ZIP | `cf277ba0bcbfa669b315f8b8ae12bc7e825165eef43597689a6e22d14ff822a9` |
| 固定Reskiaライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Timed Event Proof.pro` | `1f9fc20149560abb8563d9fcd02f5291c316c143789b0848ef8a901bafd281fa` |
| `Trigger Score.sgp` | `e2f2724e0698949d4d6176e31061df712c9fc744778624d07c014daefa2970f3` |
| `Cue Script.spp` | `c1785bcf5492c606a46a006e31c7788f3955d0e3015b6dcc35e798c1a609cf81` |
| `Other Script.spp` | `cf92c2d5d462fd50302966b08caad5a02987c55cc1d04f9b29361797a5bcb709` |

署名済みZIPを空の場所に展開し、arm64・アドホック署名、標準Release全160 CTestとReskia無効の比較構成全159 CTestを確認した。専用描画ターゲットの `ClassicComboPaint` と `ClassicChoicePopup_mac` のコンパイル依存にJUCEヘッダーは0件。候補ごとにProjectの全7ファイルを別の作業コピーに置き、`--open`、`--ui-settings`、`--monitor-probe` で起動した。画面比較は `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を `1` に設定し、音声ハードウェアを開かない試験用ライブラリを使った。[候補、署名、ReleaseのCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/script-routine-choices-native/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-script-routine-choices-native-ctest.log>) · [通常操作の再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-script-routine-choices.py>)

## 英語1280 pt・2×の初回比較

Treeから `Trigger Score.sgp` を開き、Script行のCue Script／SoundをF11とダブルクリックから開いた。浮動PropertiesのScript一覧は `693,434,296,32` pt、モーダルは `570,297,324,70` pt。全候補のクリック領域と一覧の矩形がそれぞれ旧・新候補で一致した。旧・新のScript一覧の画素差は、浮動37,888画素中2,825画素、モーダル90,720画素中3,416画素で、差は文字とチェックの輪郭に集中した。Script、RoutineをEscで閉じ、ScriptをOther Scriptへ替えると候補はOtherに更新された。[浮動の配置と画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-routine-choices-report-floating-en2-initial.json>) · [モーダルの配置と画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-routine-choices-report-modal-en2-initial.json>)

Otherを確定して保存し、UndoでCue Script／Sound、Redoと別起動でOther Script／Otherを確認した。両候補・両入口の保存SGPは全バイト一致し、SHA-256は `9409ae989f2c254c286baf15e54c4dfb1bdcdcb63ed8accb48ae8ceb2a82943c`。独立RIFF照合で `scrh` の配送4（At Time Stamp）・論理3840・物理4704 tickを維持し、対象イベントの参照ファイル名とGUID、Routineだけが変わった。後続の未割当イベントを含む残りの文書は全バイト一致した。[独立RIFFの検証](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-script-routine-choices.py>)

## 日英1×／2×の照合

スクロールバー調整済み候補 `2e03caa9…` で英語1280 ptと日本語900 ptの1×／2×を両入口から再試験した。8試行すべてで閉じた欄と一覧の矩形、候補行のクリック領域、入力・正規化・保存・Undo／Redo・別起動が旧候補に一致した。輪郭の画素差は状態ごとに記録した。調整済みの `libproducer_sequence_raster.a` の未stripシンボルを照合し、JUCEの参照が0件であることを確認した。[8試行の画像比較、保存、実行ファイルの照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-routine-choices-matrix.json>) · [専用描画の静的ライブラリのシンボルとSHA-256](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/script-routine-choices-native/>)

## 空の一覧と18件の候補

`Routine List.spp` と `Empty Script.spp` を追加した素材のProjectのSHA-256は `3a497147484b4fd7bde13610458f56d6614b491e06c8a29554e5da866a05739e`。Routine Listは `ed7e0bbefc7be577be0074a668f82e41915bc116e2e64b0ec4ca77f1a95408af`、Empty Scriptは `66bb82d6bfb4c068558e540ee261ffb4a0b04e8414ce7f2a419b350a518ead15`。

英語2×の浮動PropertiesでEmpty Scriptを選ぶと、Routineは高さ167 ptの空一覧を開いた。旧・新の197,728画素は全画素一致した。Routine Listのスクロールバー領域7,140画素は一覧上端、下矢印のホバー、一覧下端の各状態で全画素一致した。下矢印で先頭がRoutine02へ進み、ホイールで末尾のRoutine18を選択できた。モーダルではEmpty Scriptを選ぶとRoutineとOKが無効になった。Routine Listは全18候補と矩形が旧・新で一致した。両入口で閉じた後のファイルを保持した。[追加素材と生成手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-routine-extended-fixture.JNL4ygsU/>) · [浮動一覧の画面、矢印と末尾](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-routine-extended-native-floating-en2/>) · [モーダルの空と18候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-routine-extended-native-modal-en2/>)

英語2×で両作業コピーの `Cue Script.spp` を退避して別起動した。両入口で `Saved: Cue Script` と `Sound` を表示し、Routineは浮動で無効、モーダルで有効だった。旧・新の表示値、有効状態と矩形は一致した。Cue Scriptを戻して別起動すると、両入口は通常の参照とSoundに戻った。退避した素材を含めて入力ファイルのSHA-256を保持した。[欠落と復帰の画面・状態・保存値](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-routine-missing-new-en2/>)

## 診断PNGと故障復旧

調整済み候補の英語2×で `--snapshot-alert-choices` によりScript一覧を採取した。通常画面との差は浮動で37,888画素中245画素、モーダルで90,720画素中263画素にある最大RGB差1だった。実行ログでは浮動がAppKitの親窓、モーダルが専用AppKit面へ提示された。

Empty Scriptの浮動Routineの空一覧も同じ診断から採取した。通常画面との比較で197,728画素が一致した。[空一覧の通常画面と診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-routine-extended-native-empty-png/>)

両入口で `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` に設定し、初回のAppKit状態表示「Choices unavailable」と再描画を記録した。別の試行では `resize` で2×→1×→2×に往復させた。前フレームの保持をログで確認し、倍率を戻したScript一覧の浮動37,888画素とモーダル90,720画素は各往復前と一致した。復旧後の選択、Undo／Redo、保存、別起動のファイル一式も通常試行と一致した。[診断・故障復旧・保存の照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-routine-resilience.json>)

## 範囲WAVとCore Audio

Other Script／Otherを保存した旧・新の作業コピーから、0〜6,144 tickを48 kHz・16 bit・ステレオで書き出した。192,000フレームのWAVは全バイト一致し、SHA-256は `beb8c1811dae1cc30fa3b244cb547e2d4d1baadf2f3a04c510dcaf1843dace4f`。

通常のPlay From Startを別起動で操作した。MacBook Pro内蔵スピーカーの48 kHzのCore Audioでは両候補とも非ゼロ119,710フレーム、ピーク0.070442013を記録した。Otherを論理3840・物理4704 tickで1回呼び出し、Scriptエラー0件、自然終了後のブロックは無音だった。外部コールバック欠落、音声描画の締切超過、ルーティング欠落は各0件だった。[WAV、実機再生とScript配送の照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-routine-audio-transport/report.json>)

## 共用経路と残るホスト

共用一覧を使うContainer FilesのSort Byを英語2×で再試験し、Name・Type・Sizeと全22候補の順序、EscとCancel、素材の保持を照合した。Segment Triggerの浮動参照欄もAccentを確定し、履歴・保存・別起動を再試験した。Metronomeの128音一覧ではBeat OneとOther Beatsをスクロールし、Escと確定のフォーカス、B 2とC 3への切替、Cancelと素材の保持を確認した。標準ReleaseはScript・Routineの欄と候補を専用AppKit面に提示し、フォームとモーダルの入力・寿命管理は既存のホストが担う。親フォームの描画と物理画面間の移動は計画の後続項目で扱う。[Containerの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-sort-regression-after-script-routine-en2/>) · [Segment Triggerの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-regression-rolling-en2/>) · [Metronomeの長い一覧の回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/script-routine-metronome-regression-en2/edit/>)
