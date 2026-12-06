# SegmentとMotifのBoundary部品

2026-11-30。標準Reskia Releaseで、Segment PropertiesのBoundaryにある文書名、グループ枠、説明、2チェックと3組のラジオを専用 `NSView` に移した。円、内点、ベベル、フォーカス点線の座標と文字組版をReskiaへ渡す。Motifは同じラジオを使う。クリック、キー入力、アクセシビリティ、既存の文書編集コマンドは移行用のJUCEホストを通る。Boundary方式のコンボとポップアップ、Properties外枠、Motifの親枠とチェックは台帳の後続範囲に残る。[Boundaryのホスト](../../apps/desktop/src/editors/ProducerProperties.cpp) · [固定版Reskiaの描画](../../apps/desktop/src/appearance/PropertyFrame.cpp)

## 候補と入力

先行候補の実行ファイルは `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。最初の試作 `4266f889c48e9ee102da40132ead597806d71e175362747cbd760609b12ac6cc` で編集と保存を確認した後、日本語ラベルの文字幅と説明のベースラインを調整した。照合候補は `d245cae7e2341df35f35c78b24dce726005b5239abaf2a0f6b55c00ee6771754`。ad hoc署名済みarm64 ZIP `b421a81e11f6910dc8926e70f11ca9ec0b871bd915a11605c11769a504e41cfc` を空の場所に展開し、署名と固定Reskiaライブラリ `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` を照合した。標準Release は160 CTest、Reskiaなしの比較構成は159 CTestが成功した。描画を実装する `PropertyFrame.cpp.o` と共用の `SequenceRaster.cpp.o` のコンパイル依存・未stripシンボルにJUCE参照は0件。ホストのリンクと入力依存は段階4・6の対象。

| 素材・設定 | SHA-256 |
| --- | --- |
| `Start Length Proof.pro` | `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204` |
| `Segment1.sgp` | `65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32` |
| `Segment2.sgp` | `a522e62606c0e1ca05ad8a83111280f8af532c5199ad383575ff630581e3f73e` |
| `Motif Workflows.pro` | `8475c2a9ed401bb46f7d69527601d530b3f9641391dc46c6917741ff60cb8378` |
| `Motif Study.stp` | `e41fe81fa875394697bd58e1b059ea1b900304c61c805239a4afd92e508b4fab` |
| 英語1280 pt | `392c993607ce41fa92bd6143e517144c077777987e886e4b46cda648fe05251a` |
| 日本語900 pt | `2bbb65eb0791a16225ce52971d6db0381974108c84b46e86f5f83fe59186f2ed` |

候補・条件ごとに別の作業コピーを用意した。AppKit窓・外枠とReskia部品・エディターを有効にし、`--ui-settings` と `--open` で起動した。Core Audioの機器列挙で応答が戻らないため、先行と試作の両方に機器照会を省く外部の診断ライブラリを適用した。操作は実機の同じ物理ディスプレイで行った。証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。候補は `boundary-native-calibrated/`、Segmentは `boundary-retirement-tests/`、Motifは `boundary-motif-tests/`。操作は各 `run.zsh` と `actions.zsh`、表示状態と実行結果は各 `edit/` と `reopened/` のAX、PNG、起動ログ、入力と保存のハッシュに記録した。

## 通常操作と保存

1. `Start Length Proof.pro` を開き、Segmentの子文書を閉じてTreeのSegment1を選ぶ。F11 → Boundaryを開き、ImmediateでAlignの4択が無効、Quick Responseが選択中、開始マーカーがオフで操作できることを確認する。
2. 開始マーカーをクリックしてオン、Spaceでオフに戻す。Tabで再生境界へ進み、↓を4回押してAlign to Beatを選ぶ。開始マーカーが無効になり、Alignでキーを押してBarlineを選べることを確認する。
3. Cut Offの先頭をクリックし、↓でDon't Cut Off Secondary Segsを選ぶ。After Prepare Timeはマウスの押下と解放を別々に撮影し、AXでフォーカスを読む。TreeのSegment1に戻ってUndo／Redoし、子文書を開いてCommand＋S。別プロセスに同じ作業コピーを開き、3組の選択状態を確認する。

日英2×と英語1×の先行・試作、および初回作成失敗後の保存SGPが全バイト一致した。SHA-256は `5a3dfbf4943338465406d3203746d4cc626b2799fb3b7753c1551b967224572c`。RIFFの `segh` を独立に読み、変更が位置20の4バイトに収まり、`0x00000020` → `0x18011420` になったことを確認した。別起動でその選択が復元され、再起動操作の前後でProject一式が一致した。同じ画面で2× → 1× → 2×に戻した記録は `one-x-display.log`。試作の1×の初期PNGは410×410 px、`d7ca478e56e3bcb6999e9d178a535530980f6a861ffe208ee0481b6d2ea91e2f`。

### 共用するMotif

英語1280 pt・2×で `Motif Workflows.pro` のStyleからMotifs → `accordion` を選び、浮動Propertiesの境界設定を開いた。Immediate側で無効なAlignとQuick Responseを確認し、Cut Offをクリックと↓で変更、After Prepare Timeをクリックした。フォーカス、Undo／Redo、Styleの保存と別起動を先行・試作で照合した。保存したSTPは両候補で `be0009191f12a514c9513b39bb9e849e97cbe25d2d79e02b5d2ab679e9773ec4`。

組版を共用する横Sequenceは同じ試作の日本語900 pt・2×で再試験した。`Windows Focus Baseline.pro` のTreeから `EditPosition` を開き、音符・鍵盤・ルーラーがある面の専用PNGと全窓PNG、Part 1の押下・折りたたみ・再展開を照合した。専用PNGは `643dbc88e3aee3392e14081505688ef43b7e3d5b54e13f217b7543a343f11fcd`、全窓PNGは `129971d07cbe6847d16f9f2e98a73ebaecc804e0e13a93609cf3c58b9750806b`。操作前後のProject一式は一致した。証拠は `boundary-reskia-layout-sequence-ja-checked/`。

## 配置・文字幅と画素

日英2×でBoundaryの初期AX出力が先行と一致し、チェック・コンボ・ラジオのクリック領域と有効状態が揃った。フォーカスしたチェックとラジオの点線を照合した。先行と試作の初期画面を同じ領域で比較した。文字幅はRGB 3チャンネルが180未満の画素の外接幅、差の画素数はRGBのいずれかが変わった画素を数えた。

| 2×の表示状態 | 字形幅 先行 → 試作 | 差の画素数／測定範囲 |
| --- | --- | --- |
| 英語の開始マーカー | 182 → 182 px | 948 / 6,300 |
| 英語のCut Off | 299 → 299 px | 1,722 / 8,600 |
| 英語のTiming | 167 → 167 px | 885 / 5,180 |
| 日本語の開始マーカー | 216 → 214 px | 1,698 / 6,300 |
| 日本語のCut Off | 314 → 315 px | 2,834 / 8,600 |
| 日本語のTiming | 129 → 130 px | 1,781 / 5,180 |

押下・解放とフォーカスの比較は `calibrated-{en,ja}-{initial-screen,timing-pressed,timing-set-screen}-pixels.json` と各 `edit/` の画面に記録した。通常の日本語2×の試作PNGは `2338e8175752fe875223a24305e586f497e4759d86ffcc41a6879bdab03fc1e3`、英語2×は `936cf521a0afeb0a392117d3615797a516f5cfb48c8b0c64a285ffc676557170`。

## 診断、初回失敗と音声

- 英語2×の `--snapshot-properties` で、専用ビューを含むAppKit提示を820×764 pxのPNGに採取した。SHA-256は `5014fd5ebf86bec08f69629ed73ee9f29b67e9f9ebf695f3602345f778e35b36`。証拠は `candidate-en-diagnostic/diagnostic/`。
- `PRODUCER_BOUNDARY_SURFACE_FAILURE=initial` で4ビューのサーフェス作成が一度ずつ失敗した。AppKitの状態表示のPNGは `fcc7b4d3bf716f52a4f024c13586c792a1a126d23c1e9c3ab6dc5822e6bf9646`。表示が戻った後に通常操作を最後まで実行し、モードと各選択を編集・保存した。証拠は `candidate-en-failure/edit/`。
- `Start Length Proof.pro` の3072〜6144 tickの範囲を書き出した。4本とも48 kHz、192,000フレームで非無音、SHA-256は `fecfba923b4750cbfc5f18eb95de9bbd1f6d3dd7b1153b8d6dfba0502e202f31`。先行と試作の入力・編集後が一致した。実機のBoundary遷移と音は、Core Audioが応答する環境で同じProjectを別起動し、保持音と次の開始位置を比較する。今回のWAVは固定範囲のオフライン照合。証拠は `wav/comparison.json`。

先行候補の起動ログには `Boundary property radio buttons` の共通ラスタ経路があり、試作の通常・診断・失敗試験のログでは同じ経路が0件だった。新しい面の通常・診断・失敗の画像にはそれぞれ専用ビューの描画・提示が出ている。標準ビルドの対象部品では共通ラスタを呼ぶ旧コードを外し、Reskiaを含まない比較ビルド側に残した。倍率の異なる物理画面間の移動、日本語1×、ドック時の境界設定、持ち込んだ境界値の読み取り専用状態は再試験範囲に残る。

### 再生境界メニューの重ね順

候補 `d245cae7…` を追加試験し、再生境界のコンボをクリックした。先行候補ではコンボの下に出るメニューがCut Offの上に表示される。試作の浮動Propertiesではメニューが旧peerの内部に出たため、別ビューになったCut Offの文字がメニューに重なった。発見時のPNGは `6ef8bf7d5019b86161b141caca92afd9f1aa53e852f59c02cc206af779ddcd34`。このコンボのメニューを同じ項目と描画で独立したポップアップ窓へ出す修正を入れた。
候補 `21ec673d2452fc6acd687a3db78a45584157d7404c005d85da708d2582d77fb0` の英語1280 pt・2×で、メニューが独立した166×101 ptの窓となり、Cut Offの上に表示されることを確認した。修正後のPNGは `6a5b0f68da5a3182c6b9c3a0edc3d49b35598550ad8b1cf95e8ffdd0553b4825`。EscでImmediateを維持し、再表示したメニューのAlign to Beatをクリックするとチェックが無効になり、Alignの先頭が選択された。両操作のあとにBoundaryコンボへフォーカスが戻った。証拠は `boundary-retirement-tests/candidate-en-popup-fixed/` と `candidate-en-popup-mouse/`。メニューの生成・描画は共通ポップアップの段階へ引き継ぐ。[ポップアップ窓の選択](../../apps/desktop/src/appearance/ProducerLook.cpp) · [修正候補とZIP](macos-juce-retirement-track-choices-2026-11-30.md)

### コンボ退役の再開用比較

スクロールバー移行後の展開arm64 `9725f33fc038703a546faab8502bb117f5abba095f506485fbeab1360edb0753` で、同じ `Start Length Proof.pro` の `Segment1.sgp` を選び、英語1280 pt・日本語900 ptの2×で浮動PropertiesのBoundaryを開いた。別アプリのOSダイアログと重なるため、試験用Propertiesだけを移動して採取した。同じ位置の閉じた欄は166×16 pt。英語では開閉、Esc後のImmediate、Align to Beatのクリック確定、関連ラジオとフォーカス復帰まで照合した。日本語は開いた画像とEsc後の「即時」を採取した。以後は試験ドライバーの前面確認で止まり、選択確定とフォーカス復帰は再試験する。

閉じた欄の英語PNGは `f0916b31f48fd7a897045942fbf4a8758e9768a925d72605f38b089e1e8fa603`、日本語は `fbdfb1ac455f90e7219a84fbcb4b1606271cd55ab947d8bd1d5f493ae1f9e76a`。証拠は外部作業ルートの `boundary-retirement-tests/candidate-{en,ja}-combo-side-baseline/popup-select/`、再現手順は `boundary-retirement-tests/run-combo-baseline.zsh`。

### 閉じたコンボの描画試作

標準ReleaseのSegment Boundaryでは `ClassicComboPaint` のベベル・矢印・フォーカスとSkParagraphの文字を専用NSViewへ提示する。`ClassicComboLook::drawComboBox` はこの欄で従来の塗りを呼ぶ前に戻る。入力・AXは移行中のホストが供給し、開いた候補一覧はJUCEの独立ポップアップ、Motif側のコンボは従来の部品を使用する。[描画実装](../../apps/desktop/src/appearance/ClassicComboPaint.cpp) · [共用コンボと旧経路](../../apps/desktop/src/appearance/ProducerLook.cpp) · [Segmentの接続](../../apps/desktop/src/editors/ProducerProperties.cpp#L560)

展開arm64の実行ファイルは `976a38234bf453f898cf81938c7079d25a35ceeeca362ccc44779f519698e474`。ZIPは `6ae9607e98fc124d712746680d35b3887bec8616c9b4ba2e99d29a851544b116`、固定Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開先でad hoc署名を照合し、標準Releaseの160 CTestとReskiaなしの比較構成の159 CTestが成功した。候補、`sha256.txt`、`signature.txt`、`ctest.log`、`compat-ctest.log` は外部作業ルートの `boundary-combo-face-native/` にある。

先行候補 `9725f33f…` と試作を同じ素材から作った別のコピーで、英語1280 pt・日本語900 ptの2×で比較した。起動時は `--ui-settings` と `--open` を渡し、双方で機器列挙を省く診断条件を使った。Treeから `Segment1.sgp` を選び、浮動PropertiesのBoundaryタブでコンボを開く。Escで即時を維持し、再度開いて「拍に合わせる」をクリックした。英語と日本語の両方でAlignの選択とコンボへのフォーカス復帰を確認した。先行候補の日本語は試験スクリプトの英語値判定を日本語に合わせて採り直した。通常の閉じた欄は166×16 ptで、10,624 pxの初期比較中、文字輪郭の差は英語531 px、日本語457 pxだった。文字幅・押下時の輪郭と1×は追試する。

英語では競合する持ち込みフラグを含む作業コピーで `Preserved: 6144` の無効表示、クリックで一覧が開かないこと、操作前後のファイルの一致を確認した。`PRODUCER_COMBO_SURFACE_FAILURE=initial` では初回失敗時のAppKit状態表示、復旧後のProperties診断PNGを採取した。通常試行における編集・保存と別起動では、先行試験と同じSGP `5a3dfbf4943338465406d3203746d4cc626b2799fb3b7753c1551b967224572c` を確認した。

証拠は外部作業ルートの `boundary-retirement-tests/`。手順は `run-combo-face.zsh` と `actions-combo-face.zsh`、通常操作は `candidate-{en,ja}-closed-final/popup-select/`、先行候補の日本語再試験は `candidate-ja-ncf-ref/popup-select/`。保存と別起動は `candidate-en-closed-final/{edit,reopened}/`、無効は `candidate-en-closed-disabled{,-ref}/disabled/`、強制失敗は `candidate-en-closed-failure/diagnostic/` の `runtime.log`、`initial-surface-failure.png`、`properties.png`。次は同じ欄の候補一覧を `ClassicChoicePopup` へ移し、Cut Offとの重ね順、キーによる確定とEsc、一覧の失敗と復旧、保存と別起動を照合する。閉じた面のリサイズと通常のCore Audio遷移も引き継ぐ。[現在の再開地点](../plans/macos-juce-rendering-retirement-plan.md#現在の再開地点)

### Segment Boundaryの候補一覧を退役

Segmentの `Performance Boundary` を、標準Releaseで `ClassicChoicePopup` のAppKitパネルへ接続した。メニューの寸法は固定ReskiaのSkParagraphで測り、項目の文字・選択・枠を専用NSViewで描く。既存の選択IDを引き渡し、同じ編集処理へ値を返す。無効・未表示・開けない状態もこの入口から旧JUCEメニューを呼ばない。候補一覧の項目はAppKitのメニュー項目として公開し、移行中のコンボホストは開閉状態と値をアクセシビリティに返す。閉じた欄と一覧の日本語は、比較画像の字幅に合わせてSkParagraphのサイズを調整した。[専用パネル](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm) · [接続と入力](../../apps/desktop/src/appearance/ProducerLook.cpp) · [Segmentの入口](../../apps/desktop/src/editors/ProducerProperties.cpp#L559)

展開arm64の実行ファイルは `cc1873fdd827e3aefd0200a11c315b070c3d25698ff1979c40e5f91d484be87a`、ad hoc署名済みZIPは `80187fe0df5469c8068499dcccc65bf0b173a8854846f88b7e6f3bf3eb3b316a`、同梱Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。外部作業ルートの `boundary-combo-popup-native-calibrated/` に、署名、全160 Release CTestと比較構成の159 CTest、`ClassicChoicePopup_mac.mm.o` のコンパイル依存と未stripシンボルを保存した。このオブジェクトにJUCE参照は0件だった。実行ログは先行候補 `976a3823…` で `Combo popup frame` と `Combo popup items`、試作の日英で `Classic combo menu: dedicated Reskia NSView in AppKit panel` を記録した。製品全体のJUCE GUIリンクは段階6で照合する。

`Start Length Proof.pro` と `Segment1.sgp` は上記と同じハッシュの別コピーを用いた。`--ui-settings` と `--open` で起動し、音声デバイスの列挙を省く診断条件は両候補で揃えた。TreeでSegment1を選び、浮動PropertiesのBoundaryから一覧を開いた。英語1280 pt／日本語900 pt・2×で、同じ位置の166×101 ptの独立一覧と11 ptの行を確認した。初期値を先頭で強調し、一覧はCut Offの前に出る。日英でEscの取消し、再表示後のマウス確定、Alignの反映、元の欄へのフォーカス復帰を照合した。AXExpandedは開いたとき `true`、Escの後は `false`。一覧内の文字の左端と幅は9項目とも先行候補から各1 px以内。行内の文字上端の差も各1 px以内だった。67,064 pxの一覧領域で、差のある画素は英語5,551、日本語7,786。差は文字の輪郭付近に収まった。

日英2×でReturn／Spaceで開き、上下キー、Esc、ReturnとSpaceによる確定も確認した。同じ物理画面の1×へ切り替えた別起動でも、日英のマウス確定・取消し・AXとフォーカス復帰を確認し、試験後に2×へ戻した。通常の英語試行では開始マーカー、再生境界、Align、Cut Off、Timingを変更し、Undo／Redoの後に保存した。SGPは先行と同じ `5a3dfbf4943338465406d3203746d4cc626b2799fb3b7753c1551b967224572c` で、別起動で各値を復元した。持ち込んだ `Preserved: 6144` の無効状態では一覧が出ず、ファイルは入力と全バイト一致した。

`PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` で、開いた一覧のAppKit状態表示 `Choices unavailable` と同じパネルのReskia再描画を採取した。その場で拍への整列を確定して保存し、別起動で確認した。SGPは `4bc14322622eaa3a8a97f55e3e06ead806cb5464b8d79037a0f27330f43bf2f9`。別の試行の `--snapshot-properties` は閉じた欄を含む親窓PNGを採取した。独立一覧と初回失敗は実画面のPNGに採取した。共用経路の回帰では、SecondaryのCue Bのキー確定・フォーカス復帰と、Metronomeのスクロール、Esc、B 1への変更と保存・別起動を確認した。閉じた欄の強制リサイズ、物理ディスプレイ間の移動、通常起動のCore Audio遷移を引き継ぐ。

通常と入力の証拠は外部作業ルートの `boundary-retirement-tests/candidate-{en,ja}-popup-calibrated/{popup-select,popup-key}/`、英語の保存と復元は `candidate-en-popup-calibrated/{edit,reopened}/`、無効・初回失敗・診断は `candidate-en-popup-calibrated-{disabled,failure,diagnostic}/` にある。1×は `candidate-{en,ja}-popup-calibrated-one-x/popup-select/`。段階を再現する `run-combo-popup.zsh` と `actions-combo-popup.zsh` は同じ `boundary-retirement-tests/` にあり、倍率ログ、文字の計測と共用経路の記録は `boundary-combo-popup-native-calibrated/` にある。

### Motif Boundaryのコンボと候補一覧

Motifも `ClassicComboPaint` と `ClassicChoicePopup` を使う。境界タブを離れる、Propertiesが非表示になる、対象のMotifを変える場合は一覧を閉じる。`Motif Workflows.pro` のSHA-256は `8475c2a9ed401bb46f7d69527601d530b3f9641391dc46c6917741ff60cb8378`、`Motif Study.stp` は `e41fe81fa875394697bd58e1b059ea1b900304c61c805239a4afd92e508b4fab`。展開arm64の候補は `a18abf7154112a373f9aeab20ed4d79371be09d3257fb64bc5cab36e3dbdd803`、ad hoc署名ZIPは `d535b744d6d5501dca89a3de9725fcc03a5ebde6e59855c97c1caf182e3f1d5a`。外部作業ルートの `motif-boundary-combo-native/` に署名、標準Releaseの全160 CTestと比較構成の159 CTest、実行ログを保存した。[Motifの接続](../../apps/desktop/src/editors/ProducerProperties.cpp#L3055)

同じ素材から作った別コピーを `--ui-settings` と `--open` で起動した。先行と試作とも音声デバイスの列挙を省く診断条件を使用した。TreeからMotifs → `accordion` を選び、浮動PropertiesのBoundaryを開く。Use Segment's Defaultをオンにして無効時に一覧が出ないことを確認し、解除してBeatのまま開き、Escで閉じる。再度開き、下矢印3回とReturnでAlign to Beatを確定する。Alignの各行は有効になり、保存済みの開始方式を保持した。

英語1280 pt／日本語900 pt・2×の試作で、コンボのヒット領域167×18 ptと独立一覧167×90 ptを先行と照合した。候補名は両UIで既存の英語表示を引き継ぐ。撮影した一覧の60,120 px中、差のある画素は各4,441 pxで、文字の輪郭付近に収まった。英語では一覧の右端近くのクリックで確定でき、`--snapshot-properties` で親窓の閉じた欄も採取した。初回失敗を強制した試行も、一覧の再描画、確定後のフォーカス、Undo／Redo、保存と別起動が成功した。STPのSHA-256は `f7191defdbf64b2a6d3ac86c22261b00742d6a2868ad9f74570fbbc11b893c88` で、日英とも先行候補での同操作の保存値と一致した。同じ候補でSegmentの英語1280 pt・2×の開閉とAXを再試験した。

再現手順と起動設定は外部作業ルートの `boundary-motif-tests/{run-combo-motif.zsh,actions-combo-motif.zsh,combo-settings/}`。英語の設定は `3300bf1eea9a3b0856a25febf32fb60cab5d4d0e482a13f2e76eaf13342e02f6`、日本語は `1fe9de1c1ef28f3e8f6527d54facc02dc306ebd109504796b64eabf403f3bdf3`。日英の通常操作と素材の `input.sha256` は `candidate-{en,ja}-{combo,native}-matched/`、右端の確定と親窓PNGは `candidate-en-native-aux/{popup-mouse,diagnostic}/`。初回失敗と復元は `candidate-en-native-recovery/{edit,reopened}/`、同候補のSegment回帰は `boundary-retirement-tests/candidate-en-motif-regression/popup-select/`。Motifの親枠とチェックは共通部品の段階で扱う。

## 次のAdd New Tracks

英語1280 pt・2×の先行候補で `UIF-07-01` の `Project2.pro` を開き、Segment1の文書からCommand＋Shift＋TでAdd New Tracksを表示した。ハッシュはProjectが `873610bd2142c54799a8091c1280c5160813966f3d82e42d3bde91ccc7034d09`、Segment1が `be3c48c29a043cc543223753883bddd99d9ae33ad85b20d73511d80c03cb8468`、Segment2が `45490cfd4bcb677a4efafc65e85ccec47e4414af90dae0118a5406a1a5c6727a`。初期PNGは `52e4322f414ab96487e1e2bddc3bd4f287c9f0beaaf8abd25402431a53f08805`。310×294 ptの窓で17行の高さは各12 pt。証拠は `track-choices-retirement-tests/reference-en-baseline/`。次はGrooveのクリックとShift＋↓、選択範囲の伸縮、Tab、Escと取消し後の復帰を照合する。[Add New Tracksの既存記録](ui-fidelity-uif-07-01-2026-11-16.md) · [現在の一覧と入力](../../apps/desktop/src/editors/SegmentCreation.cpp)
