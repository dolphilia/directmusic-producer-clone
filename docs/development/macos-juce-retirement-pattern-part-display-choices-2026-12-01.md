# Pattern Part Displayの候補一覧の比較基準

段階2の1bで、既存の `PatternPartChoiceDialog` の2つの入口を英語1280 pt・2×で採取した。比較に使用した署名済みarm64実行ファイルのSHA-256は `b579ad517d122999632fde8dd03febf75f1941b427e4096748813d2df4ea7b69`、ZIPは `1e55063b858715cd87fce5563b2299eb67bab54900c578645654c9a6f259671e`。 `--open`、`--ui-settings`、`--monitor-probe` と画面比較用のAppKit・Reskia設定を使った。 `S4 Integration.pro` は `9fbdf50b599b3c1fc1ae89fdd6bc462fbc787495766036e289cef99a181b642a`、`Embedded.sgp` は `c7357e51ef503ddf87a02d91e8b89cc9cc846910912abc4232116ac8e741d655`。[起動設定と通常操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-choice-baseline-confirmed/>) · [候補と署名](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/container-file-lists-final/>) · [素材一式](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/harmony-row-tests/materials/s4/>)

1. Treeで `Embedded.sgp` を開き、Pattern Trackを展開する。レーンの名前がある上端を選択し、Shift＋Option＋ReturnでAdd New Part Displayを開く。
2. PChannelを1にしてLink To Existing Partを押す。候補は `Pattern: Pattern Part(1)` で、行は207×13 pt。最初に一覧のAXOutlineにフォーカスがあり、Esc後は親のLink To Existing Partボタンに戻った。再度開いてReturnでリンクした。
3. PChannelをもう一度1にするとChoose Existing PartRefが有効になる。 `Pattern Part` と `Pattern` は各198×13 pt。初期フォーカスはOKで、Tabを2回押すと一覧に移る。下矢印を2回押した後、Escで親のChoose Existing PartRefに戻った。再度開いて2番目の行をクリックしReturnを押すと、親のPChannel欄にフォーカスが戻り値は2になった。
4. Closeで閉じてSave Fileを押した。保存SGPのSHA-256は `b64d8995ad6873ea7876dcdc7edc0fcdd070c66e900ac3f0dd7234d69e064954`。RIFFで元の28バイトの `prfc` 1件から、保存後に同サイズ2件と72バイトの `pprc` 3件になったことを確認した。[再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/probe-pattern-part-display-choice-rows.py>) · [保存素材と通常画面](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-choice-baseline-confirmed/>)

比較候補の両一覧では、`Pattern part choice rows` と `Choice list frames and focus` が、描画命令と文字計算をJUCEから親ウィンドウのReskiaバッキングに送った。[比較候補の描画ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-choice-baseline-confirmed/runtime.log>) · [計画の再開地点](../plans/macos-juce-rendering-retirement-plan.md#現在の再開地点)

## 2一覧の移行とビルド

Link To Existing PartとChoose Existing PartRefの背景・行・選択・点線枠を `ChoiceListPaint` とSkParagraphで描き、専用AppKitビューに提示した。長い候補名は同じ行幅でSkParagraphが省略し、スクロールバーは `NativeScrollbar` が描く。行の矩形、入力、スクロール、アクセシビリティ、親へのフォーカス復帰と既存コマンドは移行用のホストが受け持つ。比較構成は既存の描画を使う。説明ラベル、ボタンと親フォームには別の描画経路が残る。[一覧ホスト](../../apps/desktop/src/editors/Timeline.cpp#L118) · [描画と組版](../../apps/desktop/src/appearance/ChoiceListPaint.cpp)

| 対象 | SHA-256 |
|---|---|
| 作業候補のarm64実行ファイル | `587ffebb567dc5b6767352e6f4da42e01d64ffda3d7581cfbd0a1c1436dbc64f` |
| 作業候補ZIP | `d0028e71fedecabcaccbbc85ee9fda540c2f8d331458008a476a0d37620e9f9f` |
| 固定Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

署名済みZIPを空の場所に展開し、arm64とアドホック署名を確認した。標準Releaseの全160 CTest、比較構成の全159 CTestが成功した。描画アーカイブの未解決シンボルと描画・組版オブジェクトのコンパイル依存にJUCE参照は0件だった。展開済みバイナリの背景・枠・行の旧コールバックはいずれも即座に戻り、英語2×の通常表示のログで旧描画2件が0回だった。[候補、署名とCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pattern-part-display-native/>) · [比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-pattern-part-display-native-ctest.log>) · [旧描画の逆アセンブル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pattern-part-display-native/old-paint-callbacks.txt>)

## 英語1280 pt・2×の通常表示と保存

同じ素材の別作業コピーでリンク、Esc、Return、Tab・下矢印、2行目のクリックを比較した。行の外形とクリック領域、選択行と点線枠の重なり、子窓から親へのフォーカス復帰が一致した。Linkの初期画面は94,468画素中1,109画素、Choose Existing PartRefの初期画面は71,200画素中957画素に差があった。差は文字の範囲に集中し、英語のサンプル2行は幅が各1画素広く、左端が1画素左へ寄った。両行とも文字上端と高さは一致した。[比較候補と画面](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-ref-matrix-en2/>) · [作業候補と画面](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-native-matrix-en2/>) · [字形境界](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-glyphs-en2.txt>)

選んだ2番目のPartRefにDisplayを追加し、Undoを2回、Redoを2回、保存と別起動を照合した。各操作のSGPは旧・新候補で全バイト一致し、変更SGPのSHA-256は `b64d8995ad6873ea7876dcdc7edc0fcdd070c66e900ac3f0dd7234d69e064954`。独立RIFF読み取りで両RefがPChannel 1と同じPart GUIDを持ち、2番目のRefの表示が1件から2件へ増えたことを確認した。別起動ではChoose Existing PartRefから同じ2候補を表示した。[通常操作と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-native-matrix-en2/>) · [比較手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-pattern-part-display-ui.py>)

`--snapshot-pattern-part-display-choices` でLinkのAppKit内容を656×284画素、Choose Existing PartRefを656×242画素で撮影した。通常の一覧との共通領域で、Linkの94,468画素中160画素、Choose Existing PartRefの71,200画素中46画素に最大RGB差1があった。[Linkの診断と通常表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-native-matrix-en2/>) · [Choose Existing PartRefの診断と通常表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-native-diagnostic-display-en2/>) · [画素、矩形、RIFFの照合結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-verification.json>)

英語1280 ptと日本語900 ptの1×／2×で同じ操作を行った。全4条件で行・窓の矩形、フォーカス、AXと保存の全段階が一致した。1×の初期画像はLinkの23,617画素中470画素、Choose Existing PartRefの17,800画素中401画素に差があった。日本語2×の一覧画像の差分は英語2×と同じだった。[英語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-native-matrix-en1/>) · [日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-native-matrix-ja1/>) · [日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-native-matrix-retry-ja2/>)

## 強制失敗と再描画

`PRODUCER_PATTERN_PART_LIST_SURFACE_FAILURE=initial` で、最初に開いたLinkの一覧にAppKitの状態表示が出た。再描画すると元の選択・点線枠を復元した。別試行で `resize` を指定し、Linkを開いたまま同一画面で2×→1×→2×と切り替えた。前のReskiaフレームを保持したログを採取し、2×に戻した一覧は往復前の94,468画素と完全に一致した。両試験でリンク・表示追加、Undo／Redo、保存と別起動のハッシュが通常試行と全段階で一致した。[AppKitの状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-native-fault-initial/initial-status.png>) · [倍率往復、ログと復旧後の保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-native-fault-resize/>)

## 長い候補一覧と共用部品

元のPatternに18件のPartRefを複製し、長い日英混在名を設定した。生成した `Embedded.sgp` のSHA-256は `a244cc8d1bb7a8e6c5211b8575954eddd4c74aa1767ad9ab2ddc209c79a78fee`。別作業コピーでLinkの19候補を開き、ホイール、EndとHomeで上下端、スクロール中の選択、Esc後のフォーカスを照合した。行の位置・重ね順・AXの全文と取消し後の7素材のバイトが一致した。初期一覧で94,468画素中24,179画素に差があり、選択色・罫線とスクロールバーは一致した。長い名前の省略記号は両候補にあり、英語2×の先頭行では比較候補が「Harmony a…」、作業候補が「Harmony and…」まで表示した。[素材生成と確認手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-pattern-part-display-long-list.py>) · [比較候補の画面とハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-ref-long-retry-en2/>) · [作業候補の上下端と画面](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-native-long-retry-en2/>)

省略を指定しない共用経路の回帰としてContainer Filesを英語2×で比較した。3一覧の初期・キー選択・複数選択・所属・並べ替え・復元の18画像が全画素一致し、保存、履歴と別起動した一式のハッシュを保持した。[Containerの画像と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-common-container/>) · [18画像の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-common-container-pixels.txt>)

## WAVとCore Audio

保存した両作業コピーを別起動し、0〜6,144 tickを48 kHz・16 bit・ステレオで書き出した。WAVは両方192,000フレームで、SHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb` で一致した。Core Audioの実機再生は両方48 kHz、DLS 384,000 frame、非無音1,590,287 frame、ピーク0.14131。外部コールバック欠落、締切超過、配送欠落は各0件で自然停止した。コールバック全体の件数は再生前後の待ち時間により異なった。[範囲WAV・実機再生・入力ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-audio/report.json>)

候補 `587ffebb…` でこの2一覧の描画を受け入れた。物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[計画の再開地点](../plans/macos-juce-rendering-retirement-plan.md#現在の再開地点)
