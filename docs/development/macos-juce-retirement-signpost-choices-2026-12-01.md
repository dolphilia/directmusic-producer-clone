# Signpost GroupとSignpost Trackの候補欄

段階2の1bで、SignpostイベントのGroupと、Signpost TrackのTrack Group・Activity Levelを固定Reskiaの `ClassicComboPaint`、SkParagraph、AppKitの `ClassicChoicePopup` に接続した。Groupは11 ptの行を最大8行表示し、17 ptのスクロールバーで選択済みの行まで移動する。Track Groupは従来の51×17 ptの欄と標準一覧、Activity Levelは97×17 ptの欄と5行のコンパクト一覧を使う。既存フォームが値、配置と編集コマンドを受け持つ。標準Releaseの一覧は専用NSViewをAppKitのパネルに提示する。診断PNGは同じ一覧のサーフェスを読む。[フォーム](../../apps/desktop/src/editors/ProducerProperties.cpp) · [候補の表示とスクロール](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

| 対象 | SHA-256 |
| --- | --- |
| 比較候補のarm64実行ファイル | `2e03caa95c2bc41a27031e8447251437d196a1c0833bbaec5caee4e7fb4a0c85` |
| 同ZIP | `cf277ba0bcbfa669b315f8b8ae12bc7e825165eef43597689a6e22d14ff822a9` |
| 移行候補のarm64実行ファイル | `cfcb8d92fba80c0a1e9bcafd735c239ca3aa4ed5ff3820bd510dc4f8ea9945c3` |
| 同ZIP | `22b9f68a4f16b79a3b38c5c3e03428dbaea08eabd2761176bab4a50fffd4b21f` |
| 固定Reskiaライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `S4 Integration.pro` | `9fbdf50b599b3c1fc1ae89fdd6bc462fbc787495766036e289cef99a181b642a` |
| `Embedded.sgp` | `c7357e51ef503ddf87a02d91e8b89cc9cc846910912abc4232116ac8e741d655` |
| 起動設定の原本 | `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15` |

署名済みZIPを空の場所に展開した。arm64、アドホック署名、標準Releaseの全160 CTest、Reskia無効の比較構成の全159 CTestを確認した。専用描画ターゲットの `ClassicComboPaint.cpp` と `ClassicChoicePopup_mac.mm` のコンパイル依存にJUCEヘッダーは0件で、未stripの `libproducer_sequence_raster.a` にJUCEの未定義シンボルは0件だった。[候補、署名、標準CTest、コンパイル依存とシンボル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/signpost-choices-native-initial/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-signpost-choices-ctest.log>)

## 通常の入口と英語1280 pt・2×の比較

候補ごとに同一素材の全7ファイルを独立した作業コピーに置き、`--open`、`--ui-settings`、`--monitor-probe` で起動した。画面比較では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を `1` にし、音声ハードウェアを開かない試験用ライブラリを使った。Treeで `Embedded.sgp` を開き、Group Fのイベントを選んでF11を押した。続いてSignpost Trackの見出しを選んでF11を押し、Track GroupとAudition Settingsを開いた。各欄をEscで閉じ、値の維持と同じPropertiesへの復帰を確認した。[通常操作の再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-signpost-choices.py>)

| 候補一覧 | 旧・新の矩形（x, y, 幅, 高さ pt） | 候補のクリック領域 | 比較した画素／差分画素 |
| --- | --- | --- | --- |
| Signpost Group | `720,560,72,90` | 一致 | 25,920／551 |
| Track Group | `753,550,51,90` | 一致 | 18,360／610 |
| Activity Level | `705,554,99,57` | 一致 | 22,572／2,596 |

Signpost Groupは開いた時点で選択済みのFが表示された。画素差は主に文字とフォーカス輪郭にあった。Track Groupの右側スクロールバーは2,816画素中66画素に最大RGB差1だった。診断PNGのSignpost Groupと通常表示の差も25,920画素中25画素に最大RGB差1だった。ログでは3欄とも `Classic choice list: dedicated Reskia NSView in AppKit panel` を記録した。[矩形、クリック領域と画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-choices-report-en2.json>) · [通常画面と診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-commit-new-en2/>)

Group FをEに変更した直後にCadenceのチェックが保持され、チェックを明示的に外した。Track Groupを1から2へ、Activity LevelをBypassからMedium Highへ変更した。4編集のUndo／Redoと保存、別プロセスでの再表示を比較した。独立RIFF照合でGroupとCadenceのフラグ `0x8020 → 0x10`、Track Groupのマスク `1 → 2`、Activityの保存値 `1`、イベントのtick 3072と小節値1の維持を確認した。保存済みの `Embedded.sgp` は旧・新で一致し、SHA-256は `08b1d2119fc08368f85f6ab4d581757fb785c1158756342ee863720f5847f8b2`。別起動した作業コピーでは他の6ファイルのSHA-256も一致した。[独立RIFF照合と全ファイルのハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-choices-report-en2.json>)

## 日英900／1280 pt・1×／2×の比較

英語1280 ptと日本語900 ptの1×／2×で、開閉、候補の選択と取消し、保存と別起動を比べた。4条件それぞれで閉じた欄と候補一覧の12矩形、候補のクリック領域、保存ファイル一式が旧・新で一致した。英語2×で通常色の文字を計測した範囲では文字幅が一致し、ActivityのHigh、Medium High、Medium Lowの文字輪郭の上端は新候補が1画素上だった。[英語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-choices-report-en1.json>) · [日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-choices-report-ja1.json>) · [日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-choices-report-ja2.json>) · [輪郭の計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-glyph-geometry-en2.txt>)

## 複数グループと未知のActivity

Signpost Trackのグループマスクを `0x5`、Activityを `99` にした素材を使った。変更した `Embedded.sgp` のSHA-256は `9c59cedf904e7054b2d63ecfc7adaf642e6fb4d6f4d8ae912eaad658643beb6b`。英語2×で両候補とも `Groups 1, 3` と無効な `Unknown Activity` を表示した。無効な欄のクリックで一覧は開かず、Track Groupの一覧をホイールでGroup 32まで移動して確定できた。旧・新の欄と一覧の矩形は一致した。[素材の生成とSHA-256](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-unusual-fixture.7bUSBICw/>) · [旧候補の画像とAX](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-unusual-tab-old-en2/>) · [移行候補の画像とAX](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-unusual-tab-new-en2/>)

保存SGPのSHA-256は両候補で `bf19ea291e95c4286381f175ac34d6fb97cdc1f536dccdc9f702947e6e6b3339`。独立RIFF照合でグループマスクだけが `0x80000000` に変わり、Activityの `99` は維持された。Undo後に保存し、別起動すると両表示が入力時に戻った。別起動後の素材7ファイルのSHA-256は入力と一致した。[保存・再起動と画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-choices-unusual.json>)

## 初回失敗、倍率往復と共用経路

Track GroupとActivity Levelの一覧も `--snapshot-alert-choices` で採取した。通常画面との差はTrack Groupで18,360画素中22画素、Activity Levelで22,572画素中149画素にある最大RGB差1だった。[Track Groupの通常画面と診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-track-group-png-en2/>) · [Activity Levelの通常画面と診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-activity-png-en2/>)

英語2×で `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` に設定した。狭いGroup一覧にAppKitの「!」が表示され、再描画後にFを選んだ状態へ戻った。別の試行ではその2変数を `resize` に設定し、`PRODUCER_APPKIT_WINDOWS` の上書きを外した。同じ画面の2×→1×→2×で前フレームを保持したログがあり、2×に戻した一覧の25,920画素は往復前と一致した。両試行の編集・Undo／Redo・保存・別起動のファイル一式は通常試行と一致した。[初回失敗の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-native-initial-failure-en2/>) · [倍率往復の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-native-resize-failure-en2/>) · [復旧後のファイル照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-choices-resilience.json>)

17 ptのスクロールバーを使う共用一覧では、選択済みの行を開いた直後から表示する。英語2×でScript Routineの空一覧、18候補の上下端、下矢印とホイール、Routine18を選んで開き直したときのRoutine12〜18、Esc後の選択と保存前の素材の一致を確認した。[Script Routineの再試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-script-routine-end-en2/>)

## 範囲WAVとCore Audio

保存済みの別作業コピーから0〜6,144 tickを48 kHz・16 bit・ステレオで書き出した。両候補の192,000フレームのWAVは全バイト一致し、SHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。[範囲WAVと入力ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-choices-audio-natural-end/>)

別起動して通常のPlay From Startを操作した。MacBook Proのスピーカーに出力した48 kHz Core Audioで、両候補ともDLS 384,000フレーム、非ゼロ1,590,287フレーム、ピーク0.141311884を記録した。全長49,152 tickの自然終了後は無音で、外部コールバック欠落、描画締切超過、ルーティング欠落は各0件だった。[Core Audioの照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/signpost-choices-audio-natural-end/report.json>)

## 受入範囲と次の入口

候補 `cfcb8d92…` で3欄の閉じた面と候補一覧を受け入れた。標準Releaseでは `useNativeList()` で3欄を専用経路に固定し、通常・診断・復旧の各試行はReskiaからAppKitへ提示する。旧一覧は比較構成と未移行の欄で使い、アプリ共通のリンクとホストの退役を計画の後続項目で扱う。外部ディスプレイのEV2785一台で試験した。倍率の異なる物理ディスプレイ間の移動では、Group一覧を開いた窓の表示・フォーカスと、移動後の保存・別起動を統合試験で確認する。音響録音と聴取も統合試験に引き継ぐ。

次の台帳行はGroove Level PropertiesのRepeat Pattern。候補 `cfcb8d92…` の英語1280 pt・2×で、同じ `Embedded.sgp` のGroove Level 80を選んでF11を押した。閉じた欄は `1132,331,145,17` pt、6候補は `1132,348,147,68` pt。Escで既定値と欄へのフォーカス復帰を確認し、素材を保持した。次は同じ入口の閉じた欄と一覧をReskia／AppKitへ接続し、既定値からの変更、保存・別起動を比較する。[Repeat Patternの比較基準](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-old-en2/>)
