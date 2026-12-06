# ToolGraph Designerの名前と親画面の描画退役

2026-12-02（日本時間）、段階2。独立TGP、Segment内蔵、独立AudioPath内蔵、SegmentのAudioPath内蔵のToolGraphで、名前をAppKit入力へ移した。左右の区切り、Assign to Primary、Assign to AudioPath、下段の操作、未対応Toolと参照欠落の案内はReskiaで描く。既存の部品が幅変更、ボタン操作とAXを仲介し、確定後の編集と履歴は各所有文書のコマンドを使う。標準構成のToolGraphとAudioPathは親画面の入力、描画、フォーカスを共用する。比較構成は旧ToolGraphの部品を使用する。[共用実装](../../apps/desktop/src/appearance/NativeDesignerControls.h) · [ToolGraphの接続](../../apps/desktop/src/editors/ToolGraphEditor.cpp)

## 候補と素材

比較候補はAudioPath Designerを受け入れた `574088ff…`。新候補の署名済みZIPのSHA-256は `36ca2a750bddcf161df4d2714529cc8d86466d28099691e8387343b3ec2da871`。新規展開したarm64実行ファイルは `df5393ce305134f621ed0cde6b1ba8b70b2e744339aa1fba611f5dd7bee8dec2` で、展開先の署名を検証した。標準ReleaseのCTest 160件、比較構成159件が通過した。[候補とハッシュ](../../local/juce-retirement-dec01/toolgraph-designer-candidate.IJ2dLO/sha256) · [標準CTest](../../local/juce-retirement-dec01/toolgraph-designer-candidate.IJ2dLO/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/toolgraph-designer-candidate.IJ2dLO/compat-ctest.log)

| 入力 | SHA-256 |
| --- | --- |
| `Container ToolGraph Proof.pro` | `46fa2ed458280ceca2fe45d6bd8d50aa64f8eb17642db7012c5d92c1b082f76e` |
| `Velocity Order.tgp` | `bcd60d12e9381724973c8d0bf42568cb6f8b73b83a97815902a333f2c45adfe6` |
| `Alias Arrangement.sgp` | `7a7eb221c2b55aae1e1f0305c3a04dc5dc337c3764a4c386d27760fe5e55f5ea` |
| `Velocity Split PCM.dlp` | `dcffa32dcaa5a09fa137a31955a5f0a9d8323fe9b37ef5d71bbcb192bdbf6f36` |

上記はTool Propertiesの受入でVelocity Gainを編集した素材。2種類のAudioPathは既存の割当試験から取得し、それぞれ別の作業コピーで実行した。未対応Toolの素材は第1Toolのクラスを差し替え、割当データを持つ先行の保存版を使用した。[Tool Propertiesの素材](macos-juce-retirement-toolgraph-tool-properties-2026-12-02.md) · [AudioPathの割当素材](macos-juce-retirement-audiopath-assignment-forms-2026-12-02.md)

## 入力、フォーカスと区切り

名前欄からTabでAssign to Primaryへ、Shift＋Tabで名前欄へ移った。日本語IMEの「あこ」、Esc、空の名前の拒否と確定、書込先の違う4つの入口を通常のProject Treeから照合した。PChannel Groupの右端とTool Paletteの左端を別々に35 pt動かし、元の位置へ戻した。Insert PChannel Groupを押したまま外へドラッグして離すと、ダイアログを起動しなかった。同じボタンをクリックし、一覧のダイアログをEscで閉じた。未対応Toolの列を選ぶとデータを保持する案内が出て、無変更保存したTGPは入力と一致した。[操作手順](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/designer.py) · [日本語IME](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-ja/ime-composing.png)

英語1280 ptと日本語900 ptの1×／2×で独立の9ボタンと埋め込みの7ボタンのAX名、矩形と有効状態が一致した。独立の名前欄はAppKitの `AXTextField` になり、先行の `AXTextArea` に対して各辺が1 pt広がった。通常状態の左右区切りは比較領域の全画素が先行と一致した。900 ptではInsert PChannel Groupなどの長いラベルを幅に合わせて描画した。文字輪郭、ボタン色、名前の入力時の装飾は画素差を記録した。[英語の画素とAX](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-english-results.txt) · [日本語の画素とAX](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-japanese-results.txt)

## 保存と音声

独立TGPは `道具経路 Ver.4`、Segment直下の埋め込みは `内蔵道具 Ver.4` に変更した。各文書のUndo／Redo、保存・別起動を照合した。独立AudioPath内の `外部経路 Ver.4` はAUPに、SegmentのAudioPath内の `組み込み先 Ver.4` はSGPに保存し、別起動で読み戻した。先行候補と4つの保存文書が全バイト一致し、独立RIFFで `DMTG` 内の `UNFO/UNAM` だけの変更を確認した。[独立とSegment直下のRIFF](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-english-results.txt) · [AudioPath内のRIFF](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-nested-riff.txt)

Assign to PrimaryでSGPの直下へ、Assign to AudioPathで独立したAUPへ同じTGPを割り当てた。第2ToolをMove Tool Earlierで先頭へ移すと、割当表の列が入れ替わって移動ボタンの有効状態が切り替わった。保存したSGP・AUP・並べ替え後のTGPは先行候補と全バイト一致し、Primary割当と並べ替えはUndoで入力データへ戻った。[割当のログ](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-assign.log) · [並べ替えのログ](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-order.log) · [保存データのハッシュ](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-assign-order-hashes.txt)

`Alias Arrangement` は48 kHzのCore Audio callbackでDLS発音48,000フレーム、ピーク0.009934675879776、2秒で自然終了した。終了後の無音ブロックを確認し、期限超過、外部コールバック欠落、ルーティング欠落は0件だった。0〜3,072 tickの範囲WAVは48 kHz・16-bitステレオ96,000フレームで、両Projectとも先行と全バイト一致した。SHA-256は `Container ToolGraph Proof.pro` が `85b979e1667b23203c6b786fedf072475b96936d34c6f101bdf8a928e37a9215`、`Path Designer Proof.pro` が `df2bfb8f1835b64d0f5be48af7776fbb2f7361b50e4aa833c8e0001fcdec82f8`。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[Core Audioの比較](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-playback.json) · [範囲WAVの比較](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/range-audio.log)

## 診断、復旧と共用経路

両言語の診断PNGに、確定済みの名前、左右の区切り、操作ボタン、グループ・割当表・Paletteを記録した。通常画面のAppKit入力欄が持つキャレットと選択表示は通常画面で採取した。名前欄内の文字がない領域は英語53,088画素、日本語21,168画素で診断と実画面が全画素一致した。比較した4ボタンのRGB差は最大1だった。[英語の診断PNG](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-en/diagnostic.png) · [日本語の診断PNG](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-ja/diagnostic.png) · [実画面との比較](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-english-diagnostic.txt)

`PRODUCER_TOOLGRAPH_DESIGNER_SURFACE_FAILURE=initial` はAppKitの状態表示を経て復旧した。`resize` では2×から1×に移る際に直前のReskiaフレームを保持した。両方で名前、操作、保存・別起動を再試験し、保存物と再演奏の値は通常時と一致した。共用化したAudioPath Designerも、英語1×／2×で独立AUPと内蔵SGPの名前、幅、フォーカス、保存・別起動と48 kHzの実機再演奏を再試験した。[復旧後の比較](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/fit-recovery-results.txt) · [AudioPathの再試験](../../local/juce-retirement-dec01/toolgraph-designer-proof.HDNmRK/shared-audiopath/fit-en.log)

署名候補、素材、画面、保存文書とWAVをCT2000X8へ保管した。コピーの署名、検証資料2,775ファイルと候補132ファイルのSHA-256を確認した。[保管台帳](../../local/external-storage/juce-retirement-toolgraph-designer-2026-12-02.tsv)

## 次の比較基準

同じ候補で `Container ToolGraph Proof.pro` の独立 `Showcase.cop` と `Alias Arrangement` の内蔵 `Embedded Library` をTreeから開いた。英語1280 ptで独立の1×／2×と埋め込みの2×を採取した。名前欄は独立が728×24 pt、埋め込みが988×24 pt。No Loadsは独立でオン、埋め込みでオフだった。独立ではExport RuntimeとAssign to Primaryが表示され、両方でAdd/Remove Filesとオブジェクト一覧を確認した。採取の前後で素材のSHA-256が一致した。[独立Container](../../local/juce-retirement-dec01/container-designer-survey.0UZ0Pa/verified-en/standalone-2x.png) · [埋め込みContainer](../../local/juce-retirement-dec01/container-designer-survey.0UZ0Pa/verified-en/embedded-2x.png) · [入力のハッシュ](../../local/juce-retirement-dec01/container-designer-survey.0UZ0Pa/verified-en/input.sha256)

## 2026-12-05の独立ToolGraphのAppKit文書枠

独立TGPの名前欄・操作ボタン、グループ・Palette、割当表の列・セル・スクロールバー、区切り線をAppKitの文書枠へ直接接続した。英語2×と日本語1×でJUCEの埋め込みpeerが外れたことを `activeDocumentHasPeer` で確認した。共有方式の同じ文書は引き続き共用の入力peerを使う。直結では名前欄のAX矩形が各辺1 pt内側に移った。[実装](../../apps/desktop/src/editors/ToolGraphEditor.cpp) · [共用コントロール](../../apps/desktop/src/appearance/NativeDesignerControls.h)

ad hoc署名済みarm64実行ファイルのSHA-256は `3fb00f560dbab30fcfa97914af1854a0555a352ef7f65428349a3a236703f794`、ZIPは `cc0c03e998cf1ed84061f413708dc6ab9aa14d881b7f776ef61e0367b66dfe4d`。新規展開時の署名と監査用再リンクの実行コードを照合した。標準160件・比較159件のCTestを通過した。74製品オブジェクトの直接描画参照、142描画オブジェクトのJUCEヘッダー、81製品オブジェクトの旧コマンド型は各0件。残るGUIリンクは `juce_graphics` 18、`juce_gui_basics` 5入力。候補269ファイルと試験資料943ファイルのハッシュを照合してCT2000X8へ保管した。[候補とリンク監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-toolgraph-accepted.CAPlcB/package/>) · [保管台帳](../../local/external-storage/juce-retirement-direct-toolgraph-2026-12-05.tsv)

英語2×でグループ→割当セルのTabと逆順、PChannel一覧とTool PropertiesをEscで閉じたときのフォーカス復帰、名前のEsc・確定・Undo／Redo、Helpの開閉と保存を確認した。48グループの縦位置連動と編集、列の枠外ドロップとEsc、並べ替えと履歴、空表のUndo、幅変更を確認した。先行の見出しと先頭セルに対して10状態で各41,536画素、列幅変更後は47,696画素が一致した。縦・横バーは各5状態の41,112画素・53,352画素が一致した。英語2×と日本語1×のPaletteドロップで `4252000392d348f332979db1654b9b8d055d41c43a47ce40bbe98f9a9f2d2030`、英語／日本語と共有方式の列操作で `d7639b61b65bc2b4fa55aa590bd5653759d0b59d0e39dfd2b2cd276509059814` のTGPを保存した。列順は別起動で照合した。[操作・保存・画素の証拠](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-toolgraph-accepted.CAPlcB/live/>)

列並べ替えの範囲WAVは先行と同じ48 kHz・96,000フレームで、SHA-256は `12ad8f006c36f7022b2f629fa9354696828a592d22ed2a31bb9777617093bf6e`。48 kHzのCore Audioでは276コールバック、初回DLS出力19,968フレーム、2回のStop後のピーク0を確認した。同候補で英語2×の共有・独立のSequenceとMuteを再試験した。Sequenceは矢印で57→58→57、つまみで57→87.495、Muteは0→1→0。両方式で両端の矢印とつまみの表示と、操作前後のProject全バイト一致を確認した。埋め込み3入口は次の候補で照合する。[音声](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-toolgraph-accepted.CAPlcB/live/audio/report.json>) · [SequenceとMute](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-toolgraph-accepted.CAPlcB/live/sequence/>)

## 2026-12-05の埋め込みToolGraphと文書履歴

Segment直下、独立AudioPath内、SegmentのAudioPath内のToolGraphをAppKit文書枠に直結し、独立TGPを含む4入口で `activeDocumentHasPeer` が `false` になることを確認した。独立TGPとSegment直下を英語・日本語で編集し、日本語IMEの変換とEsc、Undo／Redo、保存・別起動、Core Audioの自然終了と停止後の無音を照合した。二つのAudioPath内のToolGraph名は各所有ファイルへ保存し、別プロセスで読み戻した。Assign to PrimaryとAssign to AudioPath、未対応Toolの案内を通常のボタンから試験し、保存先と未対応のRIFFデータの保持を確認した。[4入口・履歴・保存と再演奏](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-toolgraph-audiopath-focus-accepted.Gn3vXV/live/designer/>)

先行直結試作 `84e20882…` では、Move Tool Earlierで先頭へ移動するとボタンが無効になり、フォーカスが名前欄へ移った。名前欄がCmd＋Zを受け取るため、保存した並べ替えを取り消せなかった。修正候補 `51d94b2c…` で前後の移動ボタンが無効になったとき列見出しへフォーカスを戻した。移動、保存、Undoで入力TGPと全バイト一致、Redoで並べ替えを復元し、逆方向のボタンでもUndo後の保存を照合した。[初回のフォーカス観測](../../local/juce-retirement-dec01/appkit-direct-toolgraph-all-locations-proof.XfpldG/designer/diagnose-order-focus/) · [両方向の再試験](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-toolgraph-audiopath-focus-accepted.Gn3vXV/live/designer/order-focus/>)

ad hoc署名済みarm64実行ファイルSHA-256は `51d94b2c744e80f0775ac3e6523d809b55b095889aeb32d91a5fd1a74efed3f1`、ZIPは `4e4cb11d6b7e900507be873b47f3d5258b7a92ca053b1d0b3ecb86537ed9b022`。新規展開の署名、標準160件・比較159件のCTest、候補と監査用再リンクの実行コード一致を確認した。74製品オブジェクトの直接描画参照、142描画オブジェクトのJUCEヘッダー、81製品オブジェクトの旧コマンド型は各0件で、リンクには `juce_graphics` 18、`juce_gui_basics` 5入力が残る。候補268ファイルと試験資料650ファイルのハッシュを照合してCT2000X8へ保管した。[署名と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-toolgraph-audiopath-focus-accepted.Gn3vXV/package/>) · [保管台帳](../../local/external-storage/juce-retirement-toolgraph-audiopath-focus-2026-12-05.tsv)
