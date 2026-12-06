# AudioPathのEffect Palette

## 描画経路と候補

Effect Paletteの背景、行、選択と見出しを固定Reskiaで描き、専用AppKit NSViewに提示する。ListBoxは既存の行位置、選択、キー、AXとツールチップの文字列を扱う。FileOutputとWavesReverbだけが挿入できる。ほかの候補は従来どおり選択でき、通常時は灰色、選択時は白で表示する。[行と見出し](../../apps/desktop/src/editors/AudioPathEditor.cpp)

ドラッグ像はToolGraphで受け入れた `NativeDragPreview` のAppKitパネルを使う。画面の行と同じReskiaの組版と矩形を、不透明度0.6で描く。Esc、親窓終了、非アクティブ化で取り消し、120 msのフェードをAppKitが提示する。Effects Listへのドロップでは、同じ文書のセルに限り、従来のセル位置から挿入位置を求め、既存のInsert New Effectを開く。文書リビジョンが変わったドロップは取り消す。[入力とドロップ](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [ドラッグ面と終了処理](../../apps/desktop/src/appearance/NativeDragPreview_mac.mm)

比較候補の実行ファイルは `430b95f865ec7531372cf09283b32fa51a7b26de9a5ca62bdae4b79beed15527`。標準Releaseのad hoc署名済みarm64 ZIPは `add79f77f47ac9c8a5b81097d87c33fff18cc9deba81c84335b180cc53d5782c`、空の場所へ展開した実行ファイルは `ba9a135f63d68aa608f9271560a01e2892c66507c97e3b2b9c19b10e8e2e0658`、同梱の固定Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開後に `codesign --verify --deep --strict` を実行した。全CTestは標準160件、比較構成159件が通過した。Paletteの旧行描画、行の画像化、JUCE画像を別窓へ渡す経路を標準のPalette入口から除き、専用ラスタのコンパイル依存でJUCE参照が0件であることを確認した。[展開候補・署名・静的監査とCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/audiopath-effect-palette-appkit/>) · [比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/audiopath-effect-palette-appkit-compat-ctest.log>)

## 操作と比較素材

`Path Designer Proof.pro`（`6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69`）のTreeから `Path Study.aup`（`8f48daa52030adbe46fecdf7e220e1659a89758fbe5452407f015d99ef4874a7`）を開いた。試行別の作業コピーを `--open`、`--ui-settings`、`--monitor-probe` で起動した。英語1280 ptの設定SHA-256は `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`、日本語900 ptは `2bbb65eb0791a16225ce52971d6db0381974108c84b46e86f5f83fe59186f2ed`。画面比較には両候補で同じ機器照会を省く診断ライブラリを使った。[素材と比較入口の来歴](macos-juce-retirement-toolgraph-palette-2026-12-01.md#audiopath-effect-paletteの比較基準) · [再現スクリプト](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-effect-palette-accept.zsh>)

英語2×のAECは選択表示になり、Effects List上へ運んでもドラッグ窓と挿入ダイアログが出なかった。WavesReverbの像をEffects List上に出してからEscを押す操作と、Tree上へ運んで枠外で放す操作は挿入を行わず、保存前後でProject全ファイルのハッシュが一致した。Effects Listの末尾寄りで放すとWavesReverbと `WavesReverb1` が開き、OKで追加した。FileOutputを選択してReturnでもInsert New Effectが開き、Escでルーティング表にフォーカスが戻った。[先行候補の各操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-palette-acceptance-old-edit-en-audiopath-visual/visual/>) · [FileOutputとフォーカス](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-palette-acceptance-new-fileoutput-en-audiopath/fileoutput/>)

日英各1×／2×で行・見出しとドラッグ窓の位置、無効行・取消し・確定のAXを比較した。ドラッグ窓は英語1280 ptで237×21 pt、日本語900 ptで153×21 ptで、先行候補と一致した。英文2×の見出し156 px、WavesReverb 127 px、FileOutput 101 pxの文字幅は一致し、AECの通常表示は37→38 px、選択時は両候補38 px。英語2×では見出し21,984画素中1,109、WavesReverb行19,908画素中793、ドラッグ窓を含む19,908画素中2,212に差があった。[日英と倍率別のAX・画素・文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-palette-acceptance-pixels-and-ax.json>)

## 診断と復旧

`--snapshot-audiopath-palette-drag` で表示中の専用面を撮影した。474×42 pxでアルファ値は全画素153、SHA-256は `02cd604940593d0d4381c2e1f1446dd4a92df325c5b7937e9454599f861e5168`。初回の試行では9秒の診断タイマーがドラッグ開始より先に発火したため、再試験で18秒に設定し、ドロップ前に書き出しを確認した。親窓は別試行の `--snapshot` で2560×1520 px、SHA-256は `152817a2f299960a61cda5383305bab15fbb55bd452a7b3bfefb447c59d80225`。[ドラッグ診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-palette-acceptance-new-edit-en-audiopath-visual/visual/palette-drag-diagnostic.png>) · [親窓の診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-palette-acceptance-main-diagnostic-en-audiopath-visual/visual/palette-window-diagnostic.png>)

Palette、見出し、ドラッグ面を強制失敗させた。初回はAppKitの状態表示を撮影し、再描画後のドラッグ診断は通常時と同じハッシュになった。倍率往復では3面の前のReskiaフレームを保持した。2×→1×→2×の復旧前後で、ドラッグ窓位置と19,908画素が一致した。両方の復旧後にEsc、枠外リリース、WavesReverb挿入、Undo／Redoと保存を行い、通常試行と同じAUPになった。[初回失敗、回復と編集](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-palette-acceptance-initial-en-audiopath-visual/visual/>) · [倍率往復の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-palette-resize-pixels.json>) · [倍率往復と保存結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-palette-acceptance-resize-en-audiopath-visual/visual/>)

## 保存・別起動と音声

末尾へ挿入したAUPは両候補で全バイト一致し、SHA-256は `f4d4608333b49e16e719117da3d07b7f1499668414b41d9bb21a2292a08885e5`。Undoで入力、Redoで保存後のAUPとそれぞれ全バイトが一致した。別プロセスでは保存済みの一覧を開き、次に追加する名前が `WavesReverb2` になることを確認した。独立RIFF照合では最初のBufferのSendとFirst Takeの後ろにWavesReverb1が追加され、他のEffects Listは一致した。[通常時の編集・保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-palette-acceptance-new-edit-en-audiopath-visual/visual/>) · [別起動と名前の復元](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-palette-acceptance-new-restored-en-audiopath/reopen/>)

先行基準と同じ位置で放す試行も行った。SendとFirst Takeの間にWavesReverb1が入り、保存AUPは先行基準の `b9ec297122870213ea44f2b2274e2618539f0d3e6694727f6a7ab3cf71ab3114` と全バイト一致した。Undo／Redoも照合した。[挿入位置の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-palette-before-file-output-en-audiopath-visual/visual/>)

両候補のAUPをそれぞれ別の `Send Arrangement.sgp` コピーに埋め込み、0〜3,072 tickを48 kHzステレオ・96,000フレームで出力した。編集前は両候補とも `f0eda4955e72fb844544515a9f3304df01bdbcf2d031bed493b29350ba88e1cb`、編集後は両候補とも `47dc0aa8cb6e851211976b54f4734449d0fff7f0915ef8414e3196e08e93cb02`。編集後のCore AudioはMacBook Proのスピーカーの48 kHzで、先行256回・移行255回のコールバックを採取した。両候補で有音53,483フレーム、Stop後のピークは2回とも0だった。物理ディスプレイ間の移動と音響録音は統合試験で追う。[独立RIFF照合・範囲WAV・実機Core Audio](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-palette-acceptance-audio/summary.json>)

## Effects Listセルの比較基準

同じ入力AUPと候補 `ba9a135f…` の英語1280 pt・2×で、Effects Listの先頭にあるSendをダブルクリックした。Send PropertiesのAttenuationは−600。Escで表へ戻り、SendをFirst Takeの後ろへ運んだときの子文書内のドラッグ像を撮影した。Escで取り消したAUPは入力と一致した。同じ位置で放すとFirst Take、Sendの順になり、保存AUPは `dea2478ceb4c0cd35e85f3e4475c04d43cb06739204ca01c001dc4d0a89ab7f9`。Undoで入力、Redoで保存後に全バイト一致した。通常ログにEffects Listセルの画像生成が出る。次はセルの行と区切り線、文字幅とクリック領域、ドラッグ像の提示と終了を移す。[セル操作・子文書内の像・保存の基準](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-effects-cell-restart-en-audiopath-visual/visual/>) · [再現スクリプト](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/audiopath-effects-cell-baseline.zsh>)

## Track Surveyの起動

同じ展開済み候補で `Producer Research.pro` の作業コピーを開いた。セグメント窓とPrimary SegmentにTrack Surveyが表示され、窓が前面であることを確認した。[実行ファイル・素材のSHA-256と起動ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/current-track-survey.RHDuw2v7/>)

## 2026-12-05の独立Effect Palette

独立AudioPathのEffect PaletteをAppKitの子文書へ直接載せた。行の選択とAX、利用可否のツールチップ、キー、ドラッグをAppKitで扱う。Effects Listへのドロップと挿入窓は既存の編集操作へ渡す。初回候補 `5f1a2915…` で挿入後のUndoが作動しなかったため、AppKitのフォーカスをルーティング表へ明示的に戻した。最終候補で確定・取消しの両方から `AXOutline AudioPath signal routing` へ復帰した。[Paletteとフォーカス復帰](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [初回候補](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-palette-preliminary.WZXBhZ/package/>)

ad hoc署名済みarm64 ZIPを新規展開して署名検証した。実行ファイルSHA-256は `f77a4c13c80d402fc4d2fe334e1bb168dd855b58c3148ef9e9add946f7169a69`、ZIPは `7a99df119910017859e9784f1c0e6005d83c1738bab34be300b239b2808ed1ca`、再リンクと一致した `__TEXT,__text` は `3aeeef4eadd37ea84320a567826ab306949fcb592ae4352646502632c519f7d2`。標準CTest 160件と比較構成159件が通過した。直接描画・文字・画像参照は74製品オブジェクトに0件、描画と提示を担う140依存ファイルのJUCE参照と81オブジェクトの旧描画コマンド参照も0件。残るGUIリンクは `juce_graphics` 18、`juce_gui_basics` 5入力。[署名と静的監査・CTest](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-palette-accepted.i4TgTB/package/>)

独立の英語1280 pt・2×、日本語900 pt・1×と、共有の英語2×で `Path Study.aup` を開いた。AECは選択でき、ドラッグとReturnで挿入が起きなかった。枠外とEscで全ファイルのハッシュを保持した。英語の末尾にWavesReverb1を入れた保存AUPは独立・共有とも先行 `2920f5d8…` と一致し、SHA-256は `f4d4608333b49e16e719117da3d07b7f1499668414b41d9bb21a2292a08885e5`。日本語でSendとFirst Takeの間に入れたAUPも同じ位置で比較した先行と一致し、`b9ec297122870213ea44f2b2274e2618539f0d3e6694727f6a7ab3cf71ab3114` だった。Undo／Redoと別起動で復元し、FileOutputのReturnで開いた窓はEscで取り消した。日本語では一覧とドラッグ面の初回失敗から復旧して保存した。[日英、共有、別起動と失敗復旧](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-palette-accepted.i4TgTB/live/>)

英語のAECとWavesReverbの行は、通常時と無効行選択で各19,908画素が先行と一致した。ドラッグ窓は両候補とも1,049、205 pt、237×21 ptで、領域19,908画素が一致した。0〜3,072 tickの48 kHzステレオWAV（96,000フレーム）は編集前 `f0eda4955e72fb844544515a9f3304df01bdbcf2d031bed493b29350ba88e1cb`、編集後 `47dc0aa8cb6e851211976b54f4734449d0fff7f0915ef8414e3196e08e93cb02` で、それぞれ先行と一致した。編集後の48 kHz Core Audioは新候補で275コールバック、初回有音23,688フレーム、Stop後のピークは2回とも0だった。[画素](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-palette-accepted.i4TgTB/live/palette-pixel-comparison.json>) · [音声と独立RIFF照合](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-audiopath-palette-accepted.i4TgTB/live/audio/summary.json>)
