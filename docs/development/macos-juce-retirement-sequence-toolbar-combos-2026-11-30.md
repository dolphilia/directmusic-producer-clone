# Sequence ToolbarのSequence PartとSnap

2026-11-30。Sequence PartとSnapの閉じた欄を固定Reskiaで描く専用NSViewに載せ、一覧を独立したAppKitのNSPanelに移した。標準Releaseではこの2欄を描く前に旧コンボ描画から戻り、専用パネルだけを開く。従来のTimelineとコンボは入力・AX・編集状態を仲介する。Snapの一覧を閉じた際は欄にフォーカスを返してから選択コマンドを呼ぶ。ノートが選択中なら、そのコマンドがピアノロールへフォーカスを渡す。主窓の診断PNGはSequence Toolbarの専用面もAppKitから採取する。[欄と選択コマンド](../../apps/desktop/src/editors/Timeline.cpp#L695) · [共用パネル](../../apps/desktop/src/appearance/ProducerLook.cpp#L1003) · [診断PNG](../../apps/desktop/src/Main.cpp#L3301)

## 候補、素材、起動条件

| 対象 | SHA-256 |
| --- | --- |
| 旧候補の展開済み実行ファイル | `94d362b7d0bab1118e7ac275d2480ee87a6a7df1f5607ecaf8efa4bb2b68d20c` |
| 新候補の展開済み実行ファイル | `ad865e7d6303234b4f430f36443e892015769b4cd065c21f546ab7bbb5db3858` |
| 新候補のarm64 ZIP | `9425099a637d1c95a1a23f654722015e8eeeb161d70ebe7bdce96a5e74659a18` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Windows Focus Baseline.pro` | `5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e` |
| `DenseStrips.sgp` | `d46c63f98c6f44a86bb980f81c6dcdb5554fce8dc0fdab5eba82e8c1fbe3e7ef` |
| `EditPosition.sgp` | `5e89930a86d29878499001fc5aa84841f235cd88464d9134824db26079d07495` |

標準macOS Releaseの全160 CTestと、Reskiaなしの比較構成の全159 CTestに成功した。アドホック署名した試験用ZIPを空の場所へ展開し、`lipo -archs` のarm64と `codesign --verify --deep --strict` を確認した。各実行でProjectの作業コピーを作り、`--open`、`--ui-settings`、`--monitor-probe` で起動した。設定の `application-enable-sequence-toolbar` と `sequence` を1にした。両候補で `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1とし、Core Audio機器の列挙を省く診断設定を使った。

## 通常操作と保存

英語1280 pt、日本語900 ptを各1×／2×で比較した。Treeから `DenseStrips.sgp` を開き、両一覧をEscで閉じてから開き直した。Part 2 [4]を右端付近で選ぶとPChannel欄が3になった。SnapはGridからNoneを選べた。この操作列の後、Project内のファイルは入力と全バイト一致した。次に `EditPosition.sgp` でノートを選択し、Snapを確定してすぐBackspaceを押した。最終候補では一覧でHomeとReturnを使用した。Undoの保存は入力、Redoの保存はノート削除後のファイルと全バイト一致した。別プロセスでTreeから同じファイルを開き、元のノート位置で削除が反映されていることを確認した。

独立RIFF照合ではノート3件から、PChannel 1の音高62、開始3648 tick、長さ959 tick、Velocity 100の1件だけが削除された。両候補の保存済み `EditPosition.sgp` は `6bf22c6ffdf5cfbccadb51825083cb76675c16f2717b944d585a1ee6c9e45911` に一致し、Projectと他の参照ファイルも入力に一致した。

## 配置と輪郭

閉じた欄はPartが176×19 pt、Snapが88×19 pt。一覧の高さは28／80 pt、行高は13 pt。英語1280 ptのSnap一覧は幅88 pt、日本語900 ptは幅105 ptで次のツールバー行に折り返した。旧候補と新候補のAX矩形、一覧の左と上の位置、選択のクリック位置、親画面の上に来る順序を照合した。日本語のPart欄はグループとPChannelを含むので、短い日本語ラベル向けのサイズから調整した。2×で測った文字のインク幅は、旧候補と新候補で英語のPartが101.5 pt、Snapが45 pt、日本語のPartが95 pt、Snapが64 pt。日本語のPartでは輪郭の幅が一致し、上下の画素位置に差が残る。

| 表示条件 | Part欄 | Snap欄 | Part一覧 | Snap一覧 |
| --- | ---: | ---: | ---: | ---: |
| 英語2× | 931 / 13,376 | 523 / 6,688 | 1,929 / 19,712 | 3,354 / 28,160 |
| 日本語2× | 1,356 / 13,376 | 697 / 6,688 | 2,768 / 19,712 | 4,344 / 33,600 |
| 英語1× | 421 / 3,344 | 227 / 1,672 | 863 / 4,928 | 1,391 / 7,040 |
| 日本語1× | 468 / 3,344 | 234 / 1,672 | 948 / 4,928 | 1,457 / 8,400 |

表は同じ画面座標で採取した範囲のRGBが変わった画素数と、その範囲の全画素数。主窓の `--snapshot` は英語2×で2560×1520 px。クライアントの座標から両欄を切り出し、確定後のPart 2／PChannel 3とSnap Noneの文字およびフォーカス表示を確認した。開いた一覧は独立パネルのウィンドウ座標を採取し、画面PNGに記録した。

## 失敗と復旧

英語2×で欄と一覧の初回作成を強制的に失敗させた。`runtime.log` に両サーフェスの `AppKit status` と、各一覧の `Classic choice list: dedicated Reskia NSView in AppKit panel` を記録した。画面PNGは再描画後の両一覧を採取した。閉じた欄と一覧を開いたまま同じディスプレイの倍率を2×→1×→2×と切り替え、リサイズ時の失敗で前のフレームを保持した記録と、復旧後のパネルのPNGを採取した。試験後は2×へ戻した。両試験でPartとSnapの確定、ノート削除、Undo／Redo、保存、別プロセスでの復元を繰り返し、通常実行と同じ編集結果を得た。

初回失敗を別実行で再現し、欄の `Combo display unavailable` と `!`、Part一覧の `Choices unavailable`、Snap一覧の `!` を `sequence-toolbar-caption-initial-screen/` の `fields-initial-02.png`、`part-initial-02.png`、`snap-initial-02.png` に採取した。後続フレームで両一覧が復旧し、そのまま選択できた。

## 共用経路の回帰

一覧を閉じる際のフォーカス処理を共用しているため、英語2×の同一候補でTransportのPrimary／Default AudioPath、Standardの縦表示方式、Segment／Motif Boundary、Secondary、Bookmarks、DLS Conditions、Transition Options、Metronome、MIDI/Performance、Settingsの選択と復帰を既存の比較手順で再試験した。Transitionはパネルの座標を読む手順で確認した。試験結果は `sequence-toolbar-shared-*.log` と各画面の実行ディレクトリに保存した。

この面の物理ディスプレイ間の倍率移動と通常のCore Audio起動時の状態は統合試験へ引き継ぐ。プラグイン、その他の画面と、移行用ホストのリンク依存は台帳で追う。

## 証拠の場所

`/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/sequence-toolbar-part-snap-caption/` に署名、SHA-256、CTest、Releaseの生成物を保存した。同じ作業ルートの `transport-retirement-tests/` に `sequence-toolbar-*-caption-normal/`、`sequence-toolbar-*-reference*/`、`sequence-toolbar-en2-caption-initial/`、`sequence-toolbar-en2-caption-resize/`、`sequence-toolbar-compare.py`、`sequence-toolbar-caption-pixels.txt`、`sequence-toolbar-caption-riff.jsonl`、`sequence-toolbar-pchannel-compare-en-checked/` を保存した。画面PNG、座標、フォーカス取得、診断PNG、試験前後の素材ハッシュは実行別のディレクトリにある。

## 次の作業

Sequence ToolbarのPChannel欄は、候補 `ad865e7d…` の `EditPosition.sgp` で英語1280 pt・2×の比較を採取した。欄は124×19 pt、候補は124×80 pt。矢印で16件の一覧を開いてEscで閉じ、文字側のダブルクリックで入力を開始した。`23` をReturnで確定すると `PChannel 23` を表示した。`0` の確定と `35` の編集中のEscでは23を保持した。欄の操作後はProjectファイルが入力に一致した。

同じPartでピアノロールをクリックしてOption＋Returnで挿入し、Cmd＋Sで保存した。既存3音に加えてPChannel 23の音高60、開始4032 tick、長さ191 tick、Velocity 100の1件が保存され、別プロセスでPChannel 23のPartを確認した。保存したSGPは `0213b46c1ff6b472a91f61d0bb71de8fc4343191043bbe18ac0e41b46c05c8ea`。照合結果は `sequence-toolbar-pchannel-compare-en-saved-final/riff.jsonl` にある。次の候補はAppKitの入力欄とReskiaの一覧を接続し、この操作列と日本語IMEを比較する。
