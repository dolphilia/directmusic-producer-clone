# Segment Triggerの参照欄

段階2の1bで、浮動PropertiesとモーダルのSegment、Style、Motifの6欄を `ClassicComboPaint` と `ClassicChoicePopup` に接続した。ModelessのStyleとMotifはコンパクト一覧を引き継ぐ。Segmentとモーダルの3一覧は、アンカーの下に開く配置と右端の余白を保持する。Style未選択のMotifに出る「Select Style Above」は、既存のアクセシビリティ記述をReskiaで組版して表示する。Style変更時は開いているMotif一覧を閉じ、既存の参照IDと編集コマンドで候補を更新する。[実装](../../apps/desktop/src/editors/TimedEventDialogs.cpp) · [同じフォームの境界欄](macos-juce-retirement-trigger-boundary-choices-2026-12-01.md)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `dd98d81d4de5fdc7006aac1d43804ce003fadab307f4da0603925bb0cf4af3d5` |
| 比較用ZIP | `e1e3800ea95289957d86568c0f9cc25a5e8c6149bdb0af636f2aa7fc724b8df6` |
| 作業候補のarm64実行ファイル | `356595743656746b583b14b28f1a5f291f0b7a34488dccb8b01ef436c1126285` |
| 作業候補のZIP | `8cb8529aa5ab0c6d96b4b9064e9ce095b0605578ae8ed87e3f3549589a265d` |
| Motifの点線枠と余白を調整したarm64実行ファイル | `b078b2cff3ae6c65309d55286dd7830a85edc4f7cb0b750f8d2a010c216d2b0d` |
| 同ZIP | `8b790aa596226899a9b795c97240ba27af05ab06e71af7b566c6ca50f735a2ab` |
| 固定Reskia動的ライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Timed Event Proof.pro` | `1f9fc20149560abb8563d9fcd02f5291c316c143789b0848ef8a901bafd281fa` |
| `Trigger Score.sgp` | `e2f2724e0698949d4d6176e31061df712c9fc744778624d07c014daefa2970f3` |
| `Trigger Style.stp` | `f5720eaed6f0d4e084c053c5f9f5cbb95fc9ddc1ccd919a912c2f94224c63f84` |

標準ReleaseからZIPを作成して空のディレクトリへ展開し、arm64とアドホック署名を検証した。標準Releaseの全160 CTestとReskia無効の比較構成の全159 CTestが成功した。`ClassicComboPaint` と `ClassicChoicePopup_mac` のオブジェクトのコンパイル依存にJUCEヘッダーは0件だった。[展開候補とビルド](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/trigger-reference-choices-native/>) · [比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-trigger-reference-choices-native-ctest.log>)

## 通常入口と浮動Propertiesの保存

候補ごとに `Timed Event Proof.pro` を別の作業コピーに置き、`--open`、`--ui-settings`、`--monitor-probe` で起動した。`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` は `1`。画面試験は音声機器を開かない試験用ライブラリを使った。Treeから `Trigger Score.sgp` を開き、Child Pulseのイベントを選択してF11から浮動Propertiesを、EditのInsert / Assign Segment Triggerからモーダルを開いた。[比較手順と素材のコピー](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-trigger-reference-choices.py>)

英語1280 pt・2×の浮動PropertiesでSegmentの2候補を開いてEscでChild Pulseを保持した。Motifに切り替えると、Styleを選ぶまでMotif欄が無効で「Select Style Above」と表示した。Trigger Styleを選ぶと `<None>` とAccentが出た。Segment、Style、Motifの一覧の矩形は両候補でそれぞれ `745,464,239,24` pt、`746,464,238,13` pt、`746,486,238,24` ptで、採取した候補行とクリック領域が一致した。`--snapshot-trigger-choices` で採取したStyleの診断PNGは、画面と同じ12,376画素中113画素に最大RGB差1があった。[比較用候補の通常画面](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-commit-old-floating-en2/>) · [新候補の画面と診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-commit-new-floating-en2/>)

Accentを確定して保存した。UndoでStyleの参照を保持したままMotif名が空に戻り、RedoでAccentを復元した。別プロセスで同じProjectを開いて、浮動PropertiesにAccentが出ることを確認した。独立RIFF照合でChild Pulseの対象イベントの論理768 tick・物理960 tick・再生フラグ `0x1080` を保持し、種別をMotifに変更した。参照のクラス、GUID、相対ファイル名は `Trigger Style.stp` のものに変わり、`snam` にAccentが入った。後続の既存Accentイベントも保持した。変更したSGPは旧・新候補で全バイト一致し、SHA-256は `513cf3af909969704a6f31ec93b6efb6aa3d8f889a5fec2ea951ac99066753af`。[独立RIFFと画面の照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-comparison-floating-en2.json>)

浮動Motifのコンパクト一覧では、初回候補の点線が行全体を囲み、文字が旧候補より左へ2 pt寄っていた。`b078b2cf…` ではMotif専用に点線と文字の余白を指定した。英語2×のAccentの輪郭矩形は両候補とも `9,29–67,41` px、選択行の白い文字と点線の外接矩形は `8,4–467,21` px。候補行の矩形と順序は一致し、差の残った721画素は一覧左端の文字の範囲に集中した。調整後に標準Releaseの全160 CTest、Reskia無効の全159 CTestと署名済みZIPの展開を再確認した。[調整後の英語2×比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-comparison-floating-en2-inset.json>) · [調整後の展開候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/trigger-reference-focus-inset/>)

## モーダルの比較と再開手順

英語1280 pt・2×のモーダルで、Segment、Style、Motifの一覧の矩形は両候補でそれぞれ `572,344,315,13` pt、`572,375,153,13` pt、`731,375,156,13` ptだった。全候補行とクリック領域が一致した。選択をEscで取り消し、Styleの選択後にAccentを確定した。UndoでChild Pulseに戻り、Redoと別プロセスでAccentを復元した。入力、正規化、確定、Undo、Redo、別起動後の各保存値が旧・新候補で一致した。Style一覧では旧・新候補間で7,956画素中2,917画素が変化し、最大RGB差は183だった。新候補の診断PNGと通常画面では同じ7,956画素中69画素に最大RGB差1があった。[モーダルの矩形・画素差・独立RIFFの照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-comparison-modal-en2-final.json>) · [通常表示と診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-missing-new-modal-en2/>)

Style欠落試験では両作業コピーの `Trigger Style.stp` を退避して別起動した。警告 `SegmentRef: No such file or directory` をReturnで閉じ、浮動Propertiesで保存済み参照の `Saved: Trigger Style` と有効な `Accent` が両候補で一致した。元のStyleを戻した次のプロセスでは利用可能なStyleとAccentが復元し、SGPを含む全ファイルのハッシュを保持した。起動時に開いた警告はアプリの既定メッセージ窓の台帳行で追跡する。[欠落時の画面、警告、参照欄と復帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-missing-new-en2-dismiss/>)

Styleの切替には、同じProjectに `Alternate Style.stp` と `Empty Style.stp` を加えた。Project、Alternate、EmptyのSHA-256はそれぞれ `b9e558dc7fde167b6ee824f646f485ab140b96e36a8ab9820799740ae450dbe5`、`b476ca6eeefb76bfa6270c0d81d0aaa3eb5b57bd2fba6b5e0e0da8edbd26d740`、`2061aa5cf13de949b1decef12aa2731b73d4465085b6c256c2b45bd0805b2850`。浮動PropertiesのMotif一覧はAlternateで `<None>`、Answer、Echo、元のTrigger Styleで `<None>` とAccent、Emptyで `<None>` になった。両候補の行名と矩形が一致し、閉じた後も全ファイルのハッシュを保持した。[追加素材と生成手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-multi-style-input.BV6EhG94/>) · [候補更新と画面](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-multi-style-report.json>)

## 表示条件とサーフェス故障

調整済み候補の浮動Propertiesで英語1280 ptと日本語900 ptの1×／2×を照合した。各条件でSegment、Style、Motifの一覧の矩形、全候補行、確定・Esc、保存・履歴・別起動が比較候補と一致した。モーダルも日英1×／2×で一覧の矩形と行、同じ保存一式が一致した。英語1×／2×と日本語2×は `35659574…` でEditのInsert / Assign Segment Triggerから開いた。日本語1×はイベントをダブルクリックし、調整済み候補で照合した。調整後の浮動Motifの診断PNGと通常画面では22,848画素中56画素に最大RGB差1があった。[調整後の浮動Properties全4条件](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-floating-inset-matrix.json>) · [日本語1×モーダル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-comparison-modal-ja1-direct.json>) · [浮動Motifの診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-motif-png-en2-inset/>)

調整済み候補の英語1280 pt・2×で両入口の初回サーフェス作成に失敗させ、AppKitの「Choices unavailable」を採取した。次の描画で候補が現れ、Accentを確定して保存・Undo／Redo・別起動まで進めた。リサイズ試験では同じ画面を2×→1×→2×に変更したときに前フレームを保持し、往復後のSegment一覧は浮動22,944画素・モーダル16,380画素が各往復前と一致した。4試行の入力と保存一式は通常試行と一致した。[失敗注入、倍率往復、保存の照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-fault-verification.json>)

共用一覧の回帰では、調整済み候補の両入口を開き、先行受入のPerformance／Start Boundary、Valid Start、Invalidation、AudioPathを確認した。Align、Primary Queue、終了時のEscと保存物の保持を照合した。標準Releaseでは旧Motifの `paintValue` をコンパイル対象から外し、6欄の一覧を専用AppKitビューに提示する。互換ビルドの表示経路、親フォームのJUCEホスト、物理ディスプレイ間の移動は計画の後続項目で扱う。[BoundaryとAudioPathの実機回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-boundary-regression-en2-track/>)

## 固定範囲WAVとCore Audio

Accentを保存した両候補の作業コピーから、0〜6,144 tickを48 kHz・16 bit・ステレオで書き出した。両WAVは192,000フレームで、全バイトが一致した。SHA-256は `2205b04482504c238d2ec8b9b8eb14aa9f76d20087f4def0339707b448789da0`。別起動で通常のPlay From Startを操作し、MacBook Pro内蔵スピーカーの48 kHzのCore Audioで両候補とも非ゼロ182,950フレーム、ピーク0.07046279を記録した。自然終了し、最終ブロックは無音だった。外部コールバック欠落、音声レンダーの締切超過、ルーティング欠落は各0件だった。両作業コピーの全素材ハッシュを再生後も確認した。[調整後のWAVとCore Audioの照合結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-reference-audio-transport-inset/report.json>)
