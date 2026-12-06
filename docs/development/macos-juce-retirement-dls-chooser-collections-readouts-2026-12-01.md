# Choose DLS Instrumentのコレクション選択と読取り値

## 移行した面と候補

Choose DLS InstrumentのDLS Collectionsは `ClassicComboPaint` の専用NSViewと、`ClassicChoicePopup` のAppKitパネルで提示する。入力と選択値は既存のコンボが仲介し、同じコレクション変更処理がInstruments、OKの有効状態とBank／Patchを更新する。ダイアログの確定・取消しで候補一覧を閉じる。通常欄とダイアログは所有窓のAppKitコンテンツを撮影し、候補表示中の `--snapshot-alert-choices` は同じ候補のReskia面を撮影する。[ダイアログの実装と診断入口](../../apps/desktop/src/Main.cpp#L1278)

Bank Hi、Bank Lo、Patchのラベルと値は、固定Reskiaの矩形とSkParagraphを使う1枚の専用NSViewに移した。既存の値の保持とAXタイトル、値変更通知を使う。標準Releaseで旧 `DLS instrument readouts` 描画名は消え、専用ラスタ、候補一覧、組版のコンパイル依存でJUCEは0件だった。[読取り値の提示](../../apps/desktop/src/Main.cpp#L1360) · [静的監査と署名](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/dls-chooser-readouts-native/>)

先行候補の実行ファイルは `87e6e710bdd16e139ec622e2793e16d02824feb25872542bf6f4f239227978bd`、コレクションを先に移した試作は `822e9dc641daeb9f802bf9a19edf28fbe80f4bd16bf5870c7e1d086d544b3f30`。両面を含む候補のad hoc署名済みarm64 ZIPは `8f553ea454d3b056f6859f26e3a143b517128cba1a1edef865fefb57217749f4`、空の場所へ展開した実行ファイルは `1a2b60c8518b46aa2bba27d36347f5f4490b4ad50289d0ff308cc93742386fad`、Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。標準Releaseの全160 CTestと比較構成の全159 CTestが通過した。[候補と標準CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/dls-chooser-readouts-native/>) · [比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/dls-chooser-readouts-compat-ctest.log>)

## 素材と操作

`BandProject.pro`（`d881c76ab4d3d9179b90597a573d8a5473884182064de059d79f8928a858108d`）の作業コピーに12件の `Mac Tone.dlp`（`a38f1f45bcc7eb365d129ed25303773bab7f844c1fe7a83fa99fcdb542cf61d3`）と空の `Empty Tone.dlp`（`cbd6137a2b1f9cb60d20e4d4143bc76bf649a882a2198ab5472239fe3a2a2a71`）を登録した。比較の各プロセスで別の作業コピーを使い、`--ui-settings`、`--open`、`--monitor-probe` を指定した。画面操作中はAppKit窓とReskia部品を有効にし、機器照会を省く試験用ライブラリを両候補に適用した。[生成条件と素材の全ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-collections-acceptance/>)

Treeから `Standalone Band.bnp` を開き、PChannel 1のAssign DLSを選んだ。候補の下キー移動をEscで取り消すとMac ToneとInstrument 1に戻った。Returnから再表示し、Empty Toneを確定するとInstrumentsが空になり、OKが無効、読取り値が0／0／54になった。Mac Toneをマウスで選び直すとInstrument 1が選択され、値は0／0／41に戻った。Endで選んだChooser Tone 12の値は2／3／52。確定・保存、Undo／Redoを行い、保存Bandは先行候補と同じ `f156fca1106d7ebfb0f620799d74f9253b4fd2c84e88d60a5525bf3391e20dff` だった。[先行候補の操作と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-collection-old-en2-save/>) · [移行候補の操作と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-readout-verify-en2-save/>)

英語1280 pt、日本語900 ptの各1×／2×で選択と保存を照合した。別プロセスでChooser Tone 12を復元し、PChannel PropertiesのOther DLSからも同じダイアログを開いてEscで復帰した。DLS未登録のプロジェクト（`7d967bba825cf75dedb9f70cdd7a264d680ef0c5cd4a5209c7b582213119b0ce`）では候補が開かず、OKは無効のままだった。[四条件・別起動・未登録・Propertiesの実行ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-collections-acceptance/>)

## 画面、入力領域、画素差

英語2×では閉じた欄は236×19 pt、パネルは238×24 pt、候補2行はそれぞれ236×11 ptで先行候補と一致した。各行の中央をヒットテストし、AXMenuItemからラベルと選択状態が返ることを確認した。読取り値の領域は174×38 ptで、ラベル3件の描画幅は65／68／45 px。数値の差は最大1 pxで、初期状態の差分は26,448画素中1,314、空選択では1,328、Chooser Tone 12を選択した状態では1,304だった。[ヒットテストと通常画面](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-readouts-final-en2-save/>) · [読取り値の比較計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-collections-acceptance/>)

日本語の候補名「鍵盤音色」「空の音色集」も実ファイルの名前から表示した。900 pt・2×で候補の文字幅は70→71 pxと88→88 px。候補面は22,848画素中4,144、閉じた欄は17,936画素中915に差があり、矢印を含む欄末尾では差が0画素だった。[日本語の画像とAX](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-readouts-final-japanese-names-ja2-visual/>) · [日本語に差し替えたDLS素材のSHA-256](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-collections-acceptance/japanese-hashes.json>)

## 診断と強制失敗

候補を開いた状態の診断PNGは476×48 px、SHA-256は `bceef262f944d72198a30beb55cb5c0dd2b00af0ba6c09485d1ecc8eefe9d60a`。閉じた欄を含むダイアログ全体を同じ実行ファイルから再採取したPNGは726×506 px、SHA-256は `45ec8b3ac35a47729e8091634912adc0603a24d964d43b277c163ba704b27b78`。[候補一覧の診断](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-readouts-final-en2-save/diagnostic.png>) · [ダイアログ全体の診断](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-dls-chooser-readouts-native-full-diagnostic-visual/diagnostic.png>)

欄、候補一覧、読取り値の初回失敗ではAppKitの状態表示を撮影し、Reskia再描画後に同じ編集と保存を完了した。2×→1×→2×の往復では失敗中の前フレームを保持し、復旧後に候補を開いて確定した。往復後の読取り値3欄は往復前と画素が一致し、ラベルを含む領域では26,448画素中825に差があり、最大RGB差は10だった。[欄と候補の初回失敗](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-collections-readout-final-initial-en2-save/>) · [欄と候補の倍率往復](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-collections-readout-final-resize-en2-save/>) · [読取り値の初回失敗](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-readouts-final-initial-en2-save/>) · [読取り値の倍率往復](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-readouts-final-resize-en2-save/>)

## 保存値と音声

保存したBandを独立RIFF照合し、PChannel 1のPatchが2／3／52を表す131892（`0x020334`）となり、他のチャンクが保持されることを確認した。同じ音色ペイロードを `Band Host.sgp` のPChannel 33に割り当てた固定素材で、0〜6,144 tick、48 kHz、192,000フレームを書き出した。編集前のWAVは両候補とも `5c4cdbf5b6780b632655117fd00b992ffbe5c948d7f682098d5099151370a399`、編集後は両候補とも `ad8a8287d2b30dba8ca2f7c3a2fde42f3276226fb8582da9d7100f886ac12cea` だった。[保存・WAV・Core Audioの照合JSON](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-collections-acceptance/save-and-audio-dls-chooser-readouts-native.json>)

MacBook ProのスピーカーをCore Audioの出力先とし、48 kHzで256コールバック、131,072フレームを計測した。DLSの有音フレームは先行41,248、移行41,760、ピークはどちらも0.168778、2回のStop後はともに0。これはコールバック出力の計測で、実音の録音・聴取と物理ディスプレイ間移動は統合試験に残る。[実機ログとWAV](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-collections-acceptance/audio-dls-chooser-readouts-native/>)

## 次の配置・ボタンの基準

同じ候補と英語1280 pt・2×の同じ入口で、DLS Collections／Instrumentsの枠とOK／Cancelを撮影した。OKへポインタを置き、押下したままPatchへ移動して枠外で放した。ダイアログとPatch 41が維持され、EscでBandへ復帰した。前後の素材ハッシュは一致した。次はこの操作列と、クリックによる確定・取消し、OK無効とキーボードフォーカスを使って枠とボタンを移す。[枠とOKの通常・ホバー・押下・枠外リリース](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chooser-frames-baseline-en2/>)

## Track Surveyの起動

同じ展開済み候補を `Producer Research.pro` の作業コピーで起動した。Treeの `00 Track Survey.sgp` とセグメント窓のタイトル、Primary SegmentがTrack Surveyを示すことを、AXと起動後のモニターで確認した。[起動記録と実行ファイル・素材のSHA-256](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/current-track-survey.26JeCoeK/>)
