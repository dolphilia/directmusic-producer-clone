# Pattern／Motif文書のページと候補欄をReskia／AppKitへ移行

1b・段階2で `PatternEditor` のPattern property page、Pattern Part Reference、Style Note／Variation Choice、Visible Note Variation、Audition Variation、Audition Band、Motif start boundaryを移した。22 ptの候補行、選択行を欄に重ねる位置計算、空一覧の状態表示は既存の固定Reskia描画と `ClassicChoicePopup` を使う。Pattern／Motif文書と内蔵Pattern Trackの選択を既存の編集・試聴処理へ渡す。[退役計画](../plans/macos-juce-rendering-retirement-plan.md#1bの残りを外す順番) · [Pattern A・accordionの旧一覧](macos-juce-retirement-style-bands-2026-11-30.md#次のpatternmotif文書)

## 候補と素材

| 対象 | SHA-256 |
|---|---|
| 旧arm64実行ファイル | `1d122e8a817d5cf6585623aceb0706c0d7c90a135addfe4ecc819326fec6fb9f` |
| 旧ZIP | `867b8dd17798dd5a1b2c57efa65d9855a25d89b1937f69e28eb54ace5111de1a` |
| 新arm64実行ファイル | `879158920771ab53e059caa9255148bd49b815c03f3c6147ef24a5a996c96181` |
| 新ZIP | `dd52005a405eb746eb29fa1d750cb11099e40e1c92c18cfebfb5db36990c7446` |
| 固定Reskia動的ライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Style Designer Study.pro` | `7f7735bb09569e1bf9aec6b373c615599fc91c233fd85a81f7b741f5d74dad4b` |
| `Heartland Study.stp` | `2d1c4368c5be835773bffe3cd9fdb11c01f381c40a8a4c5dbc76a1a68313c685` |
| `Project2.pro` | `7cce85469055fe1a36c6d233a3cf18a63a8b43845b84a0f2981f06f23ebdb64f` |
| `Segment1.sgp` | `2e4874ca51ffd66eda1c831e20cdb235e5f023979c7f6a5c62d77d211e39bb43` |
| `FarmGameProject.pro` | `b0350cf70313be38fbdcb55856aabb71fbbf0dbfe68d79ff36eb395d26ddb88b` |
| `Heartlnd.stp` | `00600efd7ce8cb7133b327115fe961f4ff825d2d1f56840b2c86206eea17b0a5` |

アドホック署名済みZIPから空の場所に展開し、arm64と `codesign --verify --deep --strict` で確認した。標準Releaseの全160件とReskia無効の比較構成の全159件のCTestに合格した。旧・新を独立した作業コピーから `--open`、`--ui-settings`、`--monitor-probe` で起動した。通常の画面比較では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にし、音声機器の列挙を省く診断用dylibを指定した。[候補と署名・ビルド・CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pattern-choices-release/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-pattern-release-ctest.log>)

## 編集・保存・別起動

`Style Designer Study.pro` のTreeから `Heartland Study.stp` とPattern Aを開いた。Pattern property pageでPiano Rollを保ったままEscで欄に戻り、Part Referenceと空のNote一覧も開閉した。新候補のAXに、Patternページ一覧のMotif BandとNote一覧の `(no choices)` が選択不能な行として現れた。Variationページでは下キーとReturnでVariation 2を選択した。Patternページで名前の仮入力をEscで取り消し、`A Native Page` をReturnで確定した。保存とUndo／Redo、別プロセスでのPattern名を比較した。保存STPは旧・新で全バイト一致し、SHA-256は `1b9683bebd2167177b3367e40e29a1448f7fae6b1ae8eba89a54d48ed7e2ff90`。Undoは入力と一致した。独立RIFF読み取りで、Pattern Aの `DMST/pttn/UNFO/UNAM` が変更箇所だったことを確認した。[旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-editor-old-en2-verified/>) · [新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-aligned-en2/>) · [RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-editor-riff-final.json>)

`FarmGameProject.pro` のTreeにある `Heartlnd.stp` のPattern AはPart参照が5件ある。下キーとReturnでPart 2を選び、NoteページでNote 2／Grid 1へ入力対象を切り替えた。Part 1へ戻すと、そのPartのNote一覧に復帰した。旧・新の作業コピーはすべての素材ハッシュが操作前後で一致した。[複数Partの旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-multipart-old/>) · [複数Partの新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-multipart-aligned/>) · [素材の来歴](wgui-16-01-2026-11-21.md)

`Project2.pro` のTreeから `Segment1.sgp` を開き、横TimelineのPattern Track見出しをダブルクリックして内蔵Patternの文書に入った。Piano RollでVisible Note Variation一覧を取り消し、下キーとReturnでShow Variation 2を選んだ。Track Group Assignmentでグループ欄を確認し、FlagsでEnable Playをオフにして保存した。Undoでオン、Redoと別プロセスでオフを確認した。保存SGPのSHA-256は旧・新とも `4bf8e4366461ba586d6f792732c7fdd300065719ae8354f4053f88d39d9f0f42`。独立RIFF読み取りでは、対象の `DMSG/trkl/DMTK/trkx` のフラグが `0x32` から `0x22` になった。[内蔵Patternの旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/embedded-pattern-old-en2/>) · [内蔵Patternの新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/embedded-aligned-en2/>)

## 配置・文字と診断PNG

英語1280 pt・2×のPattern Aで欄は `236,138,120,24` pt、ページ一覧は `236,26,120,136` ptで旧・新が一致した。Piano Rollの選択行が欄に重なり、行高は22 ptだった。空のNote一覧は `236,192,1082,26` pt、32行のVariation Choiceは `236,166,1082,708` ptで一致した。Patternの一覧内の文字幅は33 pt、欄のPiano Rollは58.5 ptで一致した。画素差は欄11,520画素中859画素、一覧65,280画素中2,595画素、空一覧112,528画素中626画素だった。[Pattern Aの画素計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-editor-en2-pixels.txt>)

内蔵Patternでは最初のページ一覧と33件のVisible Note Variationで旧・新の位置、行高とクリック領域が一致した。Track Group Assignmentを選んだ後で再度開くページ一覧は、旧候補では上端が画面メニューのy=4 ptに入り、先頭の候補が見えなかった。新候補は上端を画面の表示可能領域内のy=25 ptへ置き、全候補を表示した。この状態の一覧は新旧とも180 pt高だった。[内蔵Patternの計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/embedded-pattern-en2-pixels.txt>)

`--snapshot-pattern-choices` と `--snapshot-delay-ms 13000` で、表示中のPattern property page一覧のバッキングを直接PNGにした。英語2×の診断PNGと画面は240×272画素で、差が出た147画素のRGB差の最大値は1だった。PNGのSHA-256は `218c2f6cf64491b05ad76afbee5aef63ecad68795d4340658181d61f18b970c5`。一覧は位置に応じて親AppKit窓の専用NSViewか独立NSPanelに出た。標準Releaseでは欄の描画と一覧の提示に直接Reskia／AppKit経路を使う。共有の描画ターゲットから `ClassicComboPaint.cpp` と `ClassicChoicePopup_mac.mm` のコンパイル依存を抽出し、JUCEのヘッダーがないことを照合した。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-aligned-en2/diagnostic.png>) · [コンパイル依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pattern-choices-release/control-deps.txt>)

accordionを開き、Expand Pattern Partで欄を表示した。初回のReskia候補 `6918fb20…` では、Motifの33件のAudition Variation一覧が `392,278,128,730` ptに広がった。旧候補の `392,723,128,285` ptと同じ位置・大きさになるよう、その欄の選択行の位置から画面下端までに一覧を収めた。上下端の矢印とホバーによるスクロールもReskia／AppKitへ接続した。旧・新とも下端へのホバーでVariation 32へ到達し、クリックで確定した。最終行の上端は旧982 pt、新984 ptだった。最初の一覧は145,920画素中29,550画素に差があり、文字や下端のグラデーションを照合した。新候補の診断PNGは256×570画素で、同じ一覧の実画面と異なる328画素のRGB差の最大値は1だった。SHA-256は `af8c772fefb5c6fb49cea8ac0e39efec52517d9d7a805908433ea1e56c3e4c1e`。[長い一覧の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-variation-scroll-old/>) · [新候補の診断PNGとスクロール](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-variation-scrolled-aligned/>)

日本語900 pt・1×／2×でPattern Aのページ切替、名前の確定・取消し、履歴と別起動を照合した。空のNote一覧は両候補で `236,192,702,26` pt、1×の画素差は18,252画素中276画素だった。[日本語1×の画像計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-aligned-ja1-pixels.txt>) · [日本語2×の画像計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-aligned-ja2-pixels.txt>)

日本語2×の試聴一覧は、修正前の `ba01531d…` で128 ptだった。日本語の見出しに必要な幅を確保した候補 `87915892…` では、旧候補と同じ `392,528,138,480` ptとなり、Band・開始方式を含めて再試験した。内蔵TrackのVisible Note Variationは旧192 pt、新193 pt、ページ一覧は旧181 pt、新176 ptだった。Flags選択時は画面の表示可能領域内で新候補が8行を表示した。共用のスクロール処理ではWave Track文書の保存・復元とStyle Bandsの通常一覧・コンテキストメニューを再試験した。[日本語Motifの比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/motif-release-ja2-pixels.txt>) · [日本語内蔵Patternの比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/embedded-release-ja2-pixels.txt>) · [Wave Trackの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-aligned-wave-regression/>) · [Style Bandsの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-aligned-style-bands-regression/>)

## サーフェス作成の失敗と復旧

英語1280 pt・1×で `PRODUCER_APPKIT_WINDOWS` を設定せず、`PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` にした。欄と独立AppKitパネルの一覧で初回失敗を確認した。AppKitの状態表示に続いて再描画し、ページ切替、名前入力・保存と別起動を照合した。[状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-aligned-initial/first-failure-02.png>) · [復旧後の操作とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-aligned-initial/>)

両変数を `resize` にして、ページ一覧を開いたまま同じ画面で2×→1×→2×と切り替えた。欄と一覧は失敗時に前のReskiaフレームを保持し、復旧後の65,280画素は往復前と一致した。Esc、編集・保存・別起動まで照合した。統合候補で倍率の異なる物理ディスプレイ間の移動を再試験する。[倍率往復と復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-aligned-resize/>)

## Motifの試聴と実機Core Audio

accordionでAudition VariationをVariation 1、Audition BandをDefault、Motif start boundaryをNext BeatからNowへ切り替えた。Motif Bandページで既存のBand操作を確認し、Play Motifを実行した。診断用dylibを外したMacBook Pro内蔵スピーカーの48 kHz Core Audioで、旧・新とも二次再生の起動・終了、サンプルフレーム61,393、非無音64,302、ピーク0.02420076169、停止後のピーク0を確認した。期限超過、外部コールバックとルーティングの欠落は0件だった。試聴の前後で素材ハッシュが一致した。音響録音・聴取は統合試験に引き継ぐ。[旧候補の試聴と実機結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/motif-editor-old-audio/>) · [新候補の試聴と実機結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/motif-release-audio/>)

先行S4の外部Style Trackと内蔵Patternを0〜6,144 tickで書き出した。48 kHz・ステレオの192,000 framesのWAVがケースごとに旧・新および先行候補で一致した。外部StyleのSHA-256は `21a94216256a156275d5ced48c3c4959327af71bff68b49523d2967b264cacdc`、内蔵Patternは `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb` だった。[WAV・入力ハッシュ・実行時ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-release-fixed-wav/>)

## 次のPartフォームの候補欄

`Heartland Study.stp` のPattern Aで、Pattern property pageからPartへ切り替えた。Lock ID、Play、Inversion Boundariesの旧一覧を英語1280 pt・2×で開き、Esc後のフォーカスと素材のSHA-256を確認した。Lock IDの初期値はNone、Playは `in order from first`、Inversion BoundariesはManual。旧一覧は行高16 ptで、順に2件・5件・2件だった。次はLock IDの `1-create` を選んでApplyの前後、Undo／Redoと別起動を比較する。続けてPlay、Inversion Boundaries、AudioPathの候補欄へ進む。[Partフォームの旧一覧と入力](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-form-reference/>)
