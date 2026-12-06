# Pattern／MotifのPartフォームの候補欄をReskia／AppKitへ移行

1b・段階2で、PartフォームのLock ID、Play、Inversion Boundariesの欄と一覧を移した。既存の `StyleForm::addChoice` から `ClassicComboPaint` の欄と `ClassicChoicePopup` の専用NSViewを使う。行高16 ptと最大8行、候補ID、Applyの処理は従来どおり。内蔵Pattern TrackのVariation LockとVariation Modeは数値欄で、この3一覧を生成しない。[Partフォーム](../../apps/desktop/src/editors/StyleEditor.cpp) · [台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

## 候補と素材

| 対象 | SHA-256 |
|---|---|
| 旧arm64実行ファイル | `879158920771ab53e059caa9255148bd49b815c03f3c6147ef24a5a996c96181` |
| 旧ZIP | `dd52005a405eb746eb29fa1d750cb11099e40e1c92c18cfebfb5db36990c7446` |
| 新arm64実行ファイル | `e2929bd12d38185043d542d08aeaaad4b9e89f688e30c631b0426fd53922d094` |
| 新ZIP | `b6468d658a76691dfd7f521ebc40fafd98968af22ccd3cc659bd2c364919a2a9` |
| 固定Reskia動的ライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Style Designer Study.pro` | `7f7735bb09569e1bf9aec6b373c615599fc91c233fd85a81f7b741f5d74dad4b` |
| `Heartland Study.stp` | `2d1c4368c5be835773bffe3cd9fdb11c01f381c40a8a4c5dbc76a1a68313c685` |
| `Bandless Study.stp` | `4491de5bbd997d5a8ae768e610390977d9e9181341997887b076e10eb52d3f08` |
| `Style1.stp` | `75f9a58169fb5bde9a17917918b47a804e798572a8a27afc92c8850ccaedf5a4` |

アドホック署名済みZIPを空の場所に展開してから実行した。arm64と `codesign --verify --deep --strict` を確認し、標準Releaseの全160件とReskia無効の比較構成の全159件のCTestに合格した。旧・新それぞれの作業コピーを `--open`、`--ui-settings`、`--monitor-probe` で起動した。通常の画面比較は `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にし、オーディオ機器の照会を省く診断用dylibを指定した。[候補・署名・標準Release](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pattern-part-form-native/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-part-form-ctest.log>)

## 画面と保存

`Style Designer Study.pro` のTreeで `Heartland Study.stp` とPattern Aを開き、Pattern property pageでPartに切り替えた。Lock IDの一覧で `1-create` にポインターを移動し、Escで値Noneと欄のフォーカスを確認した。次に `1-create` をクリックし、Playを下キー2回とReturnで `with no repeats` に、Inversion BoundariesをクリックでAutomaticにした。Apply前に保存するとファイルは入力と一致し、フォームも元の値へ戻った。同じ選択を行ってApplyするとLock IDは `1` になり、再度開いた一覧に `2-create` が現れた。Undoで入力の全バイトへ戻り、Redo・保存・別プロセスで3欄の値を復元した。[英語2×の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-baseline-en2/>) · [英語2×の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-native-en2/>)

Motifのaccordionを開き、Expand Pattern Partから同じ3欄の選択、確定、履歴、保存と別起動を照合した。英文の欄・一覧は旧・新で座標と行高が一致した。独立したRIFF読み取りで、両文書とも `prfc` のLock IDが1、Play modeが3になり、`pptd` の自動反転フラグが1になった。Motifは自動反転により `prth` の境界もMIDI 0〜127から66〜78になった。保存STPはケースごとに旧・新で全バイト一致し、SHA-256はPattern Aが `d930c225b2070779a344042e4e86b879e6023edc251847d7dadac5f2ede715f1`、accordionが `1993e4bff601777ac0000dd99a4662597e4f136f92dc6e0e47bc59f0843fc259`。比較に使った他の素材のハッシュは変化しなかった。[RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-riff.json>) · [Motifの復元と画像](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-motif-native/>)

英語1280 pt・2×では3欄の寸法が530×24 pt、一覧の寸法が530×34、530×82、530×34 ptだった。旧・新で位置、各行のAX矩形とクリック領域が一致した。通常の欄と一覧を切り出した画素差は文字に集まり、表の値は異なるRGB画素数。行の文字幅は英語2×の `1-create` が37 pt、`with no repeats` が69.5 pt、Automaticが46 ptで一致した。 `by shuffling` は51.5 ptから52 ptになった。[画素数と文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-visual-en2.txt>)

| 欄 | 閉じた欄 | 一覧 |
|---|---:|---:|
| Lock ID | 277／50,880 | 660／72,080 |
| Play | 808／50,880 | 3,954／173,840 |
| Inversion Boundaries | 387／50,880 | 909／72,080 |

画面の幅900 ptの日本語では3欄とも幅340 ptになった。日本語1×／2×と英語1×でも、旧・新で欄と一覧の位置、行高、クリック領域が一致した。候補名は両言語で同じ文字列を使う。[日本語1×の計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-visual-ja1.txt>) · [日本語2×の計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-visual-ja2.txt>) · [英語1×の計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-visual-en1.txt>)

長い一覧の試験では、入力STPを複製して末尾10件の `prfc` にLock ID 1〜10を一つずつ設定した。入力のSHA-256は `90d041e0252cce51540f68ca9b628588a05cba62b26f632cca10be51e43e65ff`。12候補を開いたときは両候補とも530×130 ptで8行を表示した。ホイールで `11-create` を表示し、EscでNoneを保持した。再度スクロールしてクリックし、Applyで11を確定して保存・別起動で確認した。対象列のAX矩形は一致した。英語2×の画素差は最初が874画素、スクロール後が1,005画素で、各画像は275,600画素。保存STPは全バイト一致し、SHA-256は `1ef84e543f7bb001e72903275f118b51bab1aa4280016580b2269c1a793e3d18`。[長い一覧の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-lock-scroll-baseline/>) · [長い一覧の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-lock-scroll-native/>)

`--snapshot-pattern-choices` と `--snapshot-delay-ms 13500` で表示中のLock ID一覧を専用バッキングからPNGにした。1060×68画素で実画面と異なる25画素のRGB差の最大値は1、SHA-256は `b0373800393994afb4f84daf299cac06a3f9212cf5eb0d1e3f046d390d2e39da`。Traceと画面のウィンドウ一覧で独立AppKitパネルへの提示を確認した。 `ClassicComboPaint.cpp` と `ClassicChoicePopup_mac.mm` のコンパイル依存にJUCEヘッダーはなかった。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-native-en2/diagnostic.png>) · [実行ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-native-en2/runtime.log>) · [コンパイル依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pattern-part-form-native/control-deps.txt>)

## サーフェス作成の失敗と復旧

英語1280 pt・1×では `PRODUCER_APPKIT_WINDOWS` を外し、`PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` にした。欄と一覧で失敗を注入し、Lock ID一覧のAppKit状態表示 `Choices unavailable` とReskiaによる再描画を撮影した。復旧後のApply・保存・Undo／Redo・別起動を通常時と同じ手順で確認した。[AppKitの状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-native-initial/initial-lock-initial-01.png>) · [再描画](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-native-initial/initial-lock-initial-04.png>) · [初回失敗と復旧後の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-native-initial/>)

英語1280 pt・2×では両変数を `resize` にし、Lock IDの一覧を開いたまま同じディスプレイで2×→1×→2×と切り替えた。ログで欄と一覧が前のReskiaフレームを保持したことを確認した。復旧した2×画像は往復前と72,080画素すべてで一致した。倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[倍率変更ログと画像](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-native-resize/>) · [画素照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-resize-pixels.txt>)

## Core Audio

保存したaccordionを別プロセスで開き、Piano RollでAudition VariationをVariation 1、Audition BandをDefault、Motif start boundaryをNowにしてPlay Motifを実行した。診断用dylibを外し、MacBook Pro内蔵スピーカーの48 kHz Core Audioで再生・終了を確認した。両候補ともサンプルフレーム61,393、非無音64,302、ピーク0.02420076169、停止後のピーク0。期限超過、外部コールバック欠落とルーティングの欠落は0件だった。音響録音と聴取は統合試験に引き継ぐ。[旧候補の実測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-motif-baseline/settled.json>) · [新候補の実測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-motif-native/settled.json>)

別のS4回帰素材で外部Style Trackと内蔵Patternの固定範囲0〜6,144 tickを、48 kHz・ステレオの192,000 framesのWAVに書き出した。各WAVは旧・新・先行候補で全バイト一致した。SHA-256は外部Style Trackが `21a94216256a156275d5ced48c3c4959327af71bff68b49523d2967b264cacdc`、内蔵Patternが `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。[WAVと素材ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/part-form-fixed-wav/report.json>)

## 次のAudioPathの比較基準

候補 `e2929bd1…` の英語1280 pt・2×で、`Path Designer Proof.pro` のTreeから `Path Study.aup` を開いた。Add Bufferの欄は `637,489,280,22` pt、一覧は `637,487,280,104` ptで、Stereo Inputを初期値とする5件が表示された。Insert Effectの欄と12 ptの行で初期値AEC、無効なOK、FileOutputとWavesReverbの候補を確認した。Insert SendのDestinationには既存のStereo Mix-inが2件並び、減衰は0だった。すべての一覧をEscで閉じて元の欄へ焦点を戻し、ダイアログを取り消して素材のハッシュが一致することを確認した。`Path Designer Proof.pro` は `6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69`、`Path Study.aup` は `8f48daa52030adbe46fecdf7e220e1659a89758fbe5452407f015d99ef4874a7`。次はAdd Bufferの候補を確定してAUPを保存し、別起動で確認する。[旧欄と一覧・全入力ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-choice-reference/>)

作業中の展開候補の実行ファイルは `0eb117116e101c92121e348201e0e90117dcea7ea3e47010bd1b86747b0b4de2`、ZIPは `1c9b0ea7de9d692adef9d9f624849225211923907a88cc18278f1e5d3d5fb858`。arm64の署名と標準Releaseの160 CTestを確認した。同じ英語2×の操作で3欄と一覧が旧候補と同じ位置・寸法で開き、独立AppKitパネルのReskia提示をログで確認した。Buffer TypeにAXの欄名が付いた。Insert EffectのAECなどはAXでも無効になり、FileOutputは有効だった。3欄ともEscで欄に戻り、各ダイアログを取り消した後の保存は無変更。Add Buffer一覧の `--snapshot-audiopath-choices` は560×208画素、SHA-256は `0da477a3c724bd34d6e5882ba11317c00f87e86d42fd3f69a14f00205075708a`。実画面と異なる372画素のRGB差の最大値は1だった。[作業中候補と署名](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/audiopath-choice-start/>) · [通常の3欄・フォーカス・診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-choice-native-en2/>)

英語1280 pt・2×の別々の作業コピーで、Add BufferからMono Mix-inを追加し、Undoで入力AUP、Redoで追加時のAUPを復元した。Insert Effectでは無効なChorusのクリック後も一覧が開いており、スクロールしてWavesReverbを選ぶとOKが使えるようになった。挿入結果は `WavesReverb1`。Insert Sendで `4  Stereo Mix-in` と減衰−450を選択し、保存・Undo／Redo・別プロセス復元を確認した。新規Mono Mix-inのGUIDは候補ごとに生成され、属性と記述子の2箇所に保存された。独立RIFF読み取りで2箇所を照合し、同じGUIDに揃えると旧・新AUPのバイト列が一致した。効果のクラスGUIDと名前、Sendの既存割当先GUIDと減衰を個別に照合した。[旧候補の操作と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-edit-baseline-en2-toolbar/>) · [新候補の操作と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-edit-native-en2-toolbar/>) · [RIFF照合と全ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-choices-riff-en2.json>)

別起動後にEffects Listの最初のSendを選び、Effect Propertiesで既存の `4  Stereo Mix-in` と−600を確認した。`3  Stereo Mix-in` と−700に変更し、保存後の別起動で割当を復元した。新規バッファのGUIDを揃えたAUPは一致し、独立RIFF読み取りで既存の割当先 `4491af38-3a53-40da-a9eb-f05e73e2a8f4` と減衰−700を確認した。Reskia無効の比較構成では159件のCTestに合格した。残りの日英・倍率、文字幅と輪郭、初回失敗・倍率往復、範囲WAVとCore AudioをAudioPathの受入で確認する。[Send Propertiesの新候補と復元](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-edit-native-en2-send-properties/>) · [RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-send-properties-riff-en2.json>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-audiopath-choice-start-ctest.log>)
