# Groove Level PropertiesのEmbellishment一覧

段階2の1bで、Embellishmentの背景、行、文字、選択色、フォーカス枠を固定Reskiaの `ChoiceListPaint` とSkParagraphへ接続した。専用NSViewは一覧の論理矩形とビューポートを使い、末尾の行をクリップする。既存ListBoxが選択、スクロール、キー、AXと編集コマンドを受け持つ。標準Releaseの旧背景・行・前面枠の描画は空にし、比較構成の描画は条件付きで残した。通常表示と `--snapshot-groove-embellishment` は同じサーフェスを使う。[一覧と編集の実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [診断の入口](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `114e0577331b1637af85909b9dbb73797f7f2ce9f417358ef38e1b5466391cda` |
| 同ZIP | `d70d2e25361ce00f27d4aca48b0e4e92421e3a28c71a5981ccb0376018462ce0` |
| 初回移行候補のarm64実行ファイル | `8e6cd4eb39660d7df05c0483ce0fc2472dfe23df0eecdd45121e75bc737e6418` |
| 同ZIP | `0705a7c9222e549ed0ff9c76ed62dd61fa23613d33fa77cf7dbe78c8071e846d` |
| 日本語の文字幅を調整した候補のarm64実行ファイル | `e704b5485e06ed7defbd3056919433f627fe7c071aef89e561c5fadb2946caf8` |
| 同ZIP | `5ae02ed88ddef22e6c8a54eb3ca009f04ccb1fccd032fb156c2d963af023cb49` |
| 固定Reskiaライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `S4 Integration.pro` | `9fbdf50b599b3c1fc1ae89fdd6bc462fbc787495766036e289cef99a181b642a` |
| `Embedded.sgp` | `c7357e51ef503ddf87a02d91e8b89cc9cc846910912abc4232116ac8e741d655` |
| 起動設定の原本 | `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15` |

署名済みZIPを空の場所に展開し、arm64、アドホック署名、標準Releaseの全160 CTest、Reskia無効の比較構成の全159 CTestを確認した。`ChoiceListPaint.cpp` と `SequenceView_mac.mm` のコンパイル依存にJUCEのヘッダーは0件。未stripの `libproducer_sequence_raster.a` にJUCEの未定義シンボルは0件だった。[ZIP・署名・標準CTest・コンパイル依存とシンボル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/groove-embellishment-native/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-groove-embellishment-ctest.log>)

## 英語1280 pt・2×の通常操作

旧・新候補ごとに同じ素材7ファイルの別作業コピーを作り、`--open`、`--ui-settings`、`--monitor-probe` で起動した。画面比較では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を `1` に設定し、音声ハードウェアを開かない試験用ライブラリを使った。Treeで `Embedded.sgp` を開き、Groove Level 80のイベントを選んでF11を押した。[通常操作の再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-groove-embellishment.py>)

一覧の矩形は双方で `943,237,155,70` pt。Intro、Fill、Break、End、Custom、None、End and Introの順序と各11 ptのクリック領域が一致した。下矢印でCustomを飛ばしてNoneへ進み、その次のEnd and Introが見えるまで一覧がスクロールした。初期表示では43,400画素中1,495画素、末尾の選択では1,894画素に差があり、文字とフォーカス輪郭に集中した。通常色の5行の文字幅は23〜67画素で一致し、4行の文字輪郭の上端は移行候補で1画素上だった。診断PNGは通常表示と同じ310×140画素で、129画素に最大RGB差1だった。通常ログで旧候補の `Choice list frames and focus` は1件、移行候補は0件だった。[配置と画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-embellishment-report-en2.json>) · [文字幅の計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/embellishment-glyph-bounds-en2.txt>) · [通常画面、診断PNGと実行ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/embellishment-commit-new-en2/>)

Endを選んだ後のCustomのクリックではEndを保持した。続けてNone、End and Introを選び、UndoでNone、End、初期値のNoneに戻し、Redoと別起動でEnd and Introを確認した。独立RIFF照合で保存SGPの `cmnd` のコマンド値だけが0から5に変わり、tick、小節・拍、Groove Level 80、範囲0、Repeat Patternの既定値を保持した。保存SGPのSHA-256は両候補で `c38a4ed1ea88786a7fdaef7cb6e9f89fdfd8f78d09a8265ea51bdbd9544c554d`。別起動した素材の残り6ファイルも一致した。[独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-groove-embellishment.py>)

## 日本語の文字幅

初回移行候補の日本語900 pt・2×では、通常色の5行の文字幅が旧候補より11〜18画素狭かった。日本語を含む行の組版サイズを11から13に補正した。調整済み候補 `e704b548…` では同じ5行の文字幅の差が最大1画素になり、文字輪郭の上端には最大2画素の差があった。配置と各行のクリック領域、末尾のスクロール、Custom、保存・別起動を同じ候補で再試験した。[調整前の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-embellishment-report-ja2.json>) · [調整後の日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-embellishment-report-aligned-ja2.json>) · [調整後の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/embellishment-glyph-bounds-aligned-ja2.txt>) · [調整後の候補、署名とCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/groove-embellishment-aligned/>)

調整後に日本語900 pt・1×、英語1280 pt・1×／2×も再試験した。4条件のいずれでも、比較候補と一覧の矩形、行のクリック領域、操作後の保存と別起動が一致した。調整前後の英語2×の比較画像6枚には画素差がなかった。調整済み候補で標準Releaseの160 CTestと比較構成の159 CTestが成功した。[英語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-embellishment-report-aligned-en1.json>) · [英語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-embellishment-report-aligned-en2.json>) · [日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-embellishment-report-aligned-ja1.json>) · [調整後の比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-groove-embellishment-aligned-ctest.log>)

## 診断PNGと失敗からの復旧

調整済み候補の英語2×で `PRODUCER_EMBELLISHMENT_SURFACE_FAILURE=initial` を指定した。初回の一覧にAppKitが「!」を表示し、再描画後に元の選択と7行が現れた。別の試行で `resize` を指定し、`PRODUCER_APPKIT_WINDOWS` の上書きを外した。2×→1×→2×の往復中に前フレームを保持し、戻した一覧43,400画素は往復前と一致した。両試行で編集、Undo／Redo、保存、別起動後の全ファイルが通常試行と一致した。同じ候補の診断PNGと通常画面の差は129画素にある最大RGB差1だった。[初回失敗の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/embellishment-aligned-initial-failure-en2/>) · [倍率往復の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/embellishment-aligned-resize-failure-en2/>) · [復旧と保存の照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-embellishment-resilience-aligned.json>)

## 範囲WAVとCore Audio

End and Introを保存した別作業コピーから0〜6,144 tickを48 kHz・16 bit・ステレオで書き出した。両候補の192,000フレームのWAVは全バイト一致し、SHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。[範囲WAVと入力ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-embellishment-audio/>)

別起動して通常のPlay From Startを操作した。MacBook Proのスピーカーに出力した48 kHz Core Audioで、両候補ともDLS 384,000フレーム、非ゼロ1,590,287フレーム、ピーク0.141311884を記録した。49,152 tickの自然終了後は無音で、外部コールバック欠落、描画締切超過とルーティング欠落は各0件だった。[Core Audioの照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-embellishment-audio/report.json>)

## 同じフォームの回帰

英語2×でRepeat Patternを開いてEscで戻り、Shuffleを選択してUndo／Redo、保存・別起動を再試験した。前候補 `114e0577…` と欄と一覧の4画像、候補の矩形、保存ファイル一式が一致した。[Repeat Patternの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-repeat-report-embellishment-regression-en2.json>)

## 未知コマンドと受入範囲

同じイベントのコマンドバイトを99にした素材で、英語2×の旧・新候補とも一覧を末尾までスクロールした状態で `Preserved: 99` を表示した。末尾の行はクリック領域内にあり、画面上端に隠れたIntroはAXの表示行から外れた。Customをクリックした後の保存値は99のままだった。End and Introへの変更・保存、Undoで99に戻した保存、Redoと別起動が一致した。未知値を含む入力SGPのSHA-256は `699456434c4c8aa3cb0126daf4231665f40cce73f173d4c0b5a92135b2fde850`。[素材の生成とハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/embellishment-preserved.lANH5WWh/>) · [保存・AX・画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/groove-embellishment-report-aligned-preserved-en2.json>)

候補 `e704b548…` でEmbellishmentの表示面を受け入れた。既存ListBoxの入力とAXは移行用ホストに残る。物理ディスプレイはEV2785の一台を使用した。異なる倍率の実機間ではフォーカスを持つ一覧の表示と末尾のクリップ、移動後の編集・保存・別起動を統合試験で照合する。音響録音と聴取も統合試験に引き継ぐ。

## 次の入口

候補 `e704b548…` で、`LangTraceTest.pro` のTreeから `Script5.spp` を展開して子の `Script5` を選び、F11でScript Propertiesを開いた。英語1280 pt・2×でLanguageの欄は `896,293,376,22` pt、2行の埋め込み一覧は `896,315,376,28` ptだった。下矢印で一覧を開いたままAudioVBScriptからVBScriptへ反映され、Esc後も欄にフォーカスとVBScriptが残った。保存前の3ファイルのハッシュは一致した。次はこの即時反映とEscを保ってLanguageの欄と埋め込み一覧を移し、SPPの `scla`、保存と別起動を照合する。[Script Languageの基準、設定と素材ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/script-language-baseline-en2/>) · [先行試験の保存前と復帰の確認](ui-fidelity-uif-07-338-2026-11-19.md)
