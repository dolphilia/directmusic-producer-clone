# DLS Collectionの文書内コンボ

2026-11-30（日本時間）。段階2・1b。DLS Instrument、DLS Region、DLS Wave、DLS property pageの4欄をReskiaとAppKitの専用ビューへ移した。22 ptの候補行を使い、選択中の行の上端を閉じた欄の上端に合わせる。現在値には既存のチェック画像をReskiaで描く。キーボードで一覧を開いた直後は、ポインタが動くまで現在値を強調する。候補がないときは欄の下に無効の項目を表示する。DLSの割当、履歴、保存コマンドは既存の文書エディターを使う。[DLS Collectionの実装](../../apps/desktop/src/editors/DlsEditor.cpp) · [一覧の表示と入力](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

## 候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 旧候補の展開済みarm64実行ファイル | `d1e88135b1bc1e31cedb96224e8d3ef1394a66b882ea071d0c39f983436d0d7d` |
| AppKitの埋め込みとキーボードを比較したarm64試作 | `69da71943c1bcfc8004cb4d2504b5aaab5e44933ca055f0506c62f7aac8fc08a` |
| 新候補の展開済みarm64実行ファイル | `2bf38c8458a5cc511b4d096cba4af50cb9195115112b0774827466d45d82cabf` |
| 新候補のアドホック署名済みZIP | `0fa6bda4911ab7c830cf160a6ffc3d4e684b83acebffdfb313b3cbe71b67f648` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `S3 Study.pro` | `9ffee4cff5fbeac5b57e8e60c772f98826a62245b5c5bca040ba017b201b30c3` |
| `Host.sgp` | `b798a033ae77a89b31815e791365bbb8431df757c733ad47bbcda4abd28691bc` |
| 入力の `S3 Collection.dlp` | `25be799dba0eb50203ad2b2ca24da9ce8c5460875665f2d7811905d60373aba7` |
| `Empty Collection.dlp` | `d972ed4306d0cf4792d2c730373905a52c5cad581d91f6d720397a589de5ea75` |

Region Waveで使った同じ2波形の素材から、旧・新に独立した作業コピーを作った。ZIPを空の作業場所に展開し、arm64と `codesign --verify --deep --strict` を確認した。標準Releaseの全160件、Reskia無効の比較構成の全159件のCTestに合格した。画面比較には `--open`、`--ui-settings`、`--monitor-probe` を使い、`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にした。画面比較時は音声機器列挙を省く診断用dylibを使った。[候補・署名・ビルド](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/dls-collection-final/>) · [2波形の素材と生成条件](macos-juce-retirement-dls-region-wave-2026-11-30.md#候補と素材)

## 操作と保存

1. `S3 Study.pro` のTreeで `S3 Collection.dlp` を展開し、内側の `S3 Collection` を開いた。DLS InstrumentでEmpty Instrumentを選ぶと、DLS Regionの候補は `Instrument / Wave defaults` だけになった。Instrument 1へ戻してRegion 1を選ぶとC5〜E5が対象になった。
2. DLS WaveでAlternate 660を選ぶとRegionは `Instrument / Wave defaults` に戻った。各一覧で現在値を開き直し、Escで欄のフォーカスが戻ることを確認した。DLS property pageにはInstrument、Region、Sample / Loop、Envelope、PCM Editが順に並んだ。選択操作だけを行った時点で作業コピーのハッシュは入力と一致した。
3. Sample / LoopでLoop lengthを0から360 framesへ変更した。Returnで確定し、コンボへフォーカスを移したうえで、保存、文書のUndo／Redo、別起動での復元を照合した。Alternate 660を再選択すると別起動でも360を表示した。Undo後のDLPは入力と一致した。旧・新の保存DLPのSHA-256は `783f86b304c0a9f4f438638816ea2da5a23d37a4c8a8d4512f2062326243d6ce`。独立RIFF検査で変更はAlternate 660の `wsmp` に開始0・長さ360のループを追加した部分に限られ、2つのPCMは元の値を保持した。

Returnの直後にテキスト欄がフォーカスを持つと、Cmd+Zはその欄の入力履歴を操作する。文書の履歴は欄を出た状態で比較した。[旧経路の操作・保存値](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-old-en2-final/>) · [新経路の操作・保存値](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-final-en2/>) · [独立RIFF検査](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-riff-release.jsonl>)

Region、Envelope、PCM Edit、Instrumentを実際に切り替え、Key low 60、Sustain 100%、PCM volume 100%、Program 1の各入力欄を旧・新で照合した。空のDLS CollectionではDLS InstrumentとDLS Waveに選択不能の `(no choices)` を表示し、Escで元の欄に戻った。[4ページの切替](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-other-pages-final/>) · [空のCollection](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-empty-final/>)

## 配置と診断PNG

英語1280 pt・2×でDLS property pageの欄は両候補とも `470,168,190,24` pt。Instrument選択時は一覧の最初の候補の上端が168 pt、Sample / Loop選択時は最初の候補が124 ptで、3行目のSample / Loopが168 ptに重なった。DLS RegionのRegion 1は138 pt、DLS WaveのAlternate 660は168 ptに重なった。AXのクリック領域と一覧の画面位置は旧・新で一致し、一覧が欄と背景の文書面より上に重なった。閉じたInstrumentの文字幅は66 pt、一覧のRegionは32 ptで旧・新が一致した。輪郭の差は閉じた欄18,240画素中810画素、Instrument選択中の一覧85,120画素中2,853画素、Sample / Loop選択中の一覧85,120画素中2,852画素だった。[配置と画素の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-en2-release-comparison.txt>)

`--snapshot-dls-collection-choices` で実機画面と同じ専用面のPNGを出した。画面撮影と同じ190×112 ptへ位置を合わせると、85,120画素中241画素でRGB差が最大1だった。実行ログでは一覧がAppKit親窓の専用NSViewに提示された。`ClassicChoicePopup_mac.mm` と `ClassicComboPaint.cpp` のコンパイル依存にJUCEヘッダーは現れなかった。標準構成でこの4欄からJUCEの描画とPopupMenu合成を外した。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-final-en2/diagnostic.png>) · [コンパイル依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/dls-collection-final/control-deps.txt>)

日本語900 pt・1×でも同じ操作を旧・新で照合し、一覧位置、Esc後のフォーカス、Undo／Redo、保存と別起動を確認した。5行のproperty pageは21,280画素中1,246画素に差があった。日本語表示では `音色・ウェーブの既定値` に復帰し、保存物は旧・新で全バイト一致した。新候補の日本語2×でも同じ操作と保存値を再試験した。[日本語1×の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-old-ja1/>) · [日本語1×の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-final-ja1/>) · [日本語2×の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-final-ja2/>)

## 初回失敗と既定ウィンドウでの提示

試作では既定ウィンドウの埋め込み一覧がアクセシビリティツリーに出なかった。新候補ではJUCEピアがウィンドウのコンテンツを直接所有するときは、一覧を独立したAppKitパネルに出す。`PRODUCER_APPKIT_WINDOWS` を設定せず、`PRODUCER_COMBO_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` で英語1280 pt・1×を試験した。初回にAppKitが `Choices unavailable` を表示し、後続のReskia再描画とAXの候補行を確認した。復旧後に360 framesを保存し、履歴と別起動を照合した。[初回の状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-final-initial/first-initial-01.png>) · [独立パネルと復旧後の試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-final-initial/>)

同じ環境変数を `resize` にして同一画面の2×→1×→2×を、property pageとDLS Waveの一覧を開いた状態でそれぞれ行った。欄と一覧で前のReskiaフレームを保持したログを確認した。2×復帰後はproperty pageの85,120画素とDLS Waveの42,320画素が切替前と一致した。最初の試行では2回目の往復後にEscを押し、直後のAXフォーカス取得が失敗した。フォーカスを最大5秒待つ再試験で両欄のフォーカス復帰、履歴、保存と別起動を照合した。倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[倍率往復の再試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-final-resize-retry/>) · [復旧後の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-resize-release-comparison.txt>)

共用一覧の回帰として、既定のウィンドウ構成でDLS InstrumentのRegion WaveとAdd ParameterのEcho Feedbackを開き、取消し、保存・履歴・別起動を再試験した。Sequence Controllerでは独立した133件の一覧からNRPNを選び、保存・履歴・別起動を再試験した。[Region WaveとAdd Parameterの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/>) · [Sequence Controllerの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/collection-sequence-controller-final/>)

## 固定範囲WAVと実機Core Audio

試聴用の別コピーでは入力と保存済みのDLPを作業コピーに入れ、演奏対象のRegionにAlternate 660を割り当ててWaveのサンプル設定を継承させた。`Host.sgp` の0〜3,072 tickを48 kHz、16-bitステレオ、96,000 framesで書き出した。ループなしは旧・新とも `45520a66e4d5a94c7e58eccc701b63711de9fe2ff95eac9939f2060e2a95f94c`、360-frameループありは両候補とも `13f92ca7ada77e50ca7d12d89490c201d98bbf8de2a961e1104e891229427b8a`。同じ設定のWAVが一致し、ループ設定の変更が発音区間に反映された。[生成コードと試験音源](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/prepare-collection-audio.cpp>) · [WAVと集計](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-audio/>)

診断用dylibを外し、MacBook Pro内蔵スピーカーの48 kHz Core Audioで入力と保存済みのDLPを試聴した。`--dls-audition-probe` の試聴・停止・再試聴で、DLS framesはループなし9,600、ループあり58,782。各条件で旧・新が一致した。callbackは254〜255回、停止後のピークは0だった。音響録音と聴取は統合試験に引き継ぐ。[実機結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-audio/report.json>)

## 次のWave Tools

試作 `69da7194…` の英語1280 pt・2×で `Stereo.wvp` を開き、波形を右クリックして `Wave Tools...` を選んだ。旧 `Wave property page` 欄は `236,138,200,24` pt。Sample / LoopとPCM Editの22 ptの候補行を表示し、Esc後に元の選択とフォーカスを保持した。PCM Editを選ぶとPCM volume (%)が100で表示された。操作後のWVPは入力のSHA-256 `f0d2b345ce494f446f9d43657b4a0b6e48a51398aaacbb9967924fc7b01a2e68` と一致した。次はこの入口でPCM範囲と音量の編集、取消し、Undo／Redo・保存・別起動を旧・新で比較する。[Wave Toolsの旧一覧と操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-property-page-baseline/>)
