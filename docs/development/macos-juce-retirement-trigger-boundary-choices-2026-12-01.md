# Segment Triggerの境界とAudioPathの候補欄

段階2の1bで、浮動PropertiesのPerformance BoundaryとAudioPath、モーダルのStart Boundary、Valid Start、Invalidation、AudioPathをReskia／AppKitへ接続した。固定Reskiaの図形とSkParagraphの組版を専用NSViewに提示し、既存のフォームが候補、ロールとAlignによる有効化、文書編集を処理する。浮動のPerformance Boundaryは11 ptの行、青い選択面と点線枠を維持する。SegmentタブのSegment、Style、Motifの参照欄は後続項目で追う。[実装](../../apps/desktop/src/editors/TimedEventDialogs.cpp) · [Trigger行の先行比較](macos-juce-retirement-trigger-script-rows-2026-11-30.md)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `e019f2b52ce1628d741af5f4047ecb9314113e2b19def59d6edb6ca50d89bc4d` |
| 比較用ZIP | `d99969b021aae32ffb1b933af742c67bf26ddea538496984c90fe144ad7b83c1` |
| 初回実装のarm64実行ファイル | `bbf42045d3ae505390bf1f39873ef42216450f43240ad51cfc7ce0b6998cd471` |
| 初回実装のZIP | `ae4e27c13294c9b9a43318fbe26dcd30d5ecb0f16a0445cc89f0ffb1886557ff` |
| 浮動AudioPathの一覧幅を調整したarm64実行ファイル | `dd98d81d4de5fdc7006aac1d43804ce003fadab307f4da0603925bb0cf4af3d5` |
| 浮動AudioPathの一覧幅を調整したZIP | `e1e3800ea95289957d86568c0f9cc25a5e8c6149bdb0af636f2aa7fc724b8df6` |
| 固定Reskia動的ライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Timed Event Proof.pro` | `1f9fc20149560abb8563d9fcd02f5291c316c143789b0848ef8a901bafd281fa` |
| `Trigger Score.sgp` | `e2f2724e0698949d4d6176e31061df712c9fc744778624d07c014daefa2970f3` |

標準ReleaseのZIPを新規ディレクトリに展開し、arm64とアドホック署名を検証した。全160 CTestが成功した。`ClassicComboPaint` と `ClassicChoicePopup_mac` のオブジェクトのコンパイル依存にJUCEヘッダーは0件だった。[展開候補、ビルド、CTest、署名と依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/segment-trigger-boundary-native/>)

候補ごとに `Timed Event Proof.pro` を別の作業コピーから起動し、`--open`、`--ui-settings`、`--monitor-probe` を使用する。`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_TRACE` を `1` にしてフォームを比較する。画面試験は音声機器を開かない試験用ライブラリを使い、保存後の音声試験は実機Core Audioから採取する。[通常と故障復旧の操作スクリプト](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-trigger-boundary-choices.py>)

英語1280 pt・2×の初回実装では、`Trigger Score.sgp` のChild PulseからF11で浮動Propertiesを開き、Boundaryの候補を確認した。EditのInsert / Assign Segment TriggerではAlign to BeatからValid Startを有効にし、PrimaryでQueueとInvalidationに進んだ。親のEscで入力一式を保持した。Performance Boundaryは両候補で `634,533,168,112` pt、モーダルで開く4一覧も同じ矩形だった。浮動AudioPathの候補一覧は旧146 pt、新139 ptで、長い候補を出したときの幅を調整する。[比較候補の画面とAX](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-choice-baseline-en2-states/>) · [初回実装の画面とAX](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-pilot-en2/>)

日本語900 pt・2×で、Performance Boundaryは両候補とも `467,457,168,112` pt、浮動AudioPathの候補一覧は旧181 pt、新173 ptだった。AudioPathは旧候補に合わせて最低幅を英語146 ptと日本語181 ptに設定した。長い項目の文字幅に応じて必要な幅を確保する動作を引き継ぐ。変更範囲は浮動AudioPathの候補一覧で、調整後の候補 `dd98d81d…` の全160 CTestが成功した。[旧候補の日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-appearance2-old-ja2/>) · [初回実装の日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-appearance2-new-ja2/>) · [調整後の展開候補とビルド](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/segment-trigger-boundary-localised/>)

## 調整後の通常操作・保存・診断PNG

英語1280 pt・2×の浮動PropertiesでBeatをEscで保持し、↓とReturnでBarline、AudioPathをUse Target AudioPathに変更した。Undo 2回で編集前、Redo 2回で確定後の保存内容に戻った。モーダルではSecondaryのValid StartとInvalidationが無効であること、Align to BeatでValid Startが有効になること、PrimaryでQueueとInvalidationが選べることを比較した。親のEscで浮動Propertiesからの保存値を保持した。再度モーダルを開き、Align to Beat・Valid StartのBeat・AudioPathのInheritを選択して確定し、Undo／Redoと保存を行った。別プロセスの浮動PropertiesでAlign to Beat、on any Beat、Inheritを確認した。[旧候補の編集と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-old-en2-full/>) · [新候補の編集と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-new-en2-full/>) · [旧候補の別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-restore-old-en2/>) · [新候補の別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-restore-new-en2/>)

独立RIFF読取でChild Pulseの論理768 tickと物理960 tickを保持し、対象の `sgih` の `playFlags` だけが `0x1080` から浮動の `0x04002080`、モーダルの `0x00031080` に変わることを確認した。保存したファイル一式は旧・新候補で一致した。浮動の変更済みSGPは `65795a02ab788b955706b86767e826d0dd99d564b978260c8b15f765357620b4`、モーダルの変更済みSGPは `86d367a529e270a93abdd1f1676bff87986d484bae6c07abaf99ac6d19f9da32`。[独立RIFFと画面の照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-comparison-en2-full.json>)

英語2×で、開き直しを含む13一覧の画面矩形とクリック領域が一致した。Performance Boundaryは75,264画素中6,524画素に差があり、`--snapshot-trigger-choices` の診断PNGは通常画面と同じ75,264画素中252画素の最大RGB差が1だった。PNGのSHA-256は `8f2ad016ffae78f5eed85f2b93ac189778a579e384694a37b0f07b80cbe70316`。日本語900 pt・2×でも、調整後の浮動AudioPathの一覧は旧候補と同じ `721,480,181,22` ptで、取消し後に値とファイル一式を保持した。[Performance Boundaryの診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-new-en2-full/diagnostic.png>) · [調整後の日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-final-appearance-ja2/>)

浮動AudioPathの長い候補の文字幅は、2×の英語で旧・新とも210 px、日本語で旧280 px、新279 pxだった。英語の一覧全体は12,848画素中1,513画素に差があった。[文字幅の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-text-widths.json>)

浮動Propertiesは英語1280 pt・1×と日本語900 pt・1×／2×でも候補ごとに通常入口から開いた。Performance BoundaryとAudioPathの一覧矩形・行のクリック領域は各条件で一致した。Escで両欄の値を保持し、3条件とも操作前後でファイル一式のハッシュを保持した。Performance Boundaryの画素差は英語1×で2,765／18,816、日本語1×で2,907／18,816、日本語2×で9,065／75,264画素だった。[浮動Propertiesの残る表示条件](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-modeless-matrix.json>)

モーダルからStart Boundaryを開いて同じ診断オプションで採取したPNGは、通常画面の288,312画素中513画素に最大RGB差1があった。SHA-256は `7b56155911247c50814e3b35676caba4e76f53db22ff02dc8abb7e49d6767bd2`。診断後にAlign to BeatとValid Startを確定し、保存・別起動を照合した。[モーダルの診断PNGと操作ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-modal-diagnostic-en2/>)

日本語900 pt・2×のモーダルで、開始境界の一覧をEscで閉じ、拍に合わせる設定と有効な開始位置の拍を確定して保存した。開始境界の一覧は旧・新とも `402,193,293,246` pt、有効な開始位置は `402,271,293,114` ptで、候補行のクリック領域も一致した。開始境界の輪郭を含む画面比較は288,312画素中11,508画素に差があった。保存値は旧・新候補で全バイト一致し、別起動の浮動Propertiesで設定値を復元した。[旧候補の日本語2×のモーダル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-modal-old-ja2/>) · [新候補の日本語2×のモーダル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-modal-new-ja2-refocused/>)

英語1280 pt・1×と日本語900 pt・1×で、同じモーダルのStart Boundary、Valid Start、AudioPathの矩形と候補行、AudioPathの取消し、Align to Beatと有効開始位置の確定・保存・別起動を照合した。Start Boundaryの画素差は英語1×で3,377／72,078、日本語1×で4,150／72,078画素だった。保存値は両条件で比較候補に全バイト一致した。[モーダルの倍率別比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-modal-matrix.json>)

日本語900 pt・2×のモーダルで、SecondaryのValid StartとInvalidationの無効を確認した。PrimaryにするとQueueとInvalidationを開けた。Queueの一覧は両候補で `402,193,293,246` pt、Invalidationは `402,305,293,70` ptで、候補のクリック領域とEsc後の値が一致した。親を取り消すとファイル一式を保持した。[旧候補のPrimaryと無効状態](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-role-old-ja2/>) · [新候補のPrimaryと無効状態](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-role-new-ja2/>)

## 固定範囲WAVと実機再生

浮動とモーダルで確定したSGPを、それぞれ別のProjectコピーに置いて起動し、0〜6,144 tickを48 kHz、16-bitステレオ、192,000フレームで書き出した。浮動の保存結果のWAVは旧・新候補とも `d2cc11bcf3727150ab718e275631e14b614d2b79df103f56711cdd988dfe8e85`、モーダルの保存結果は両方 `44ed0f71015fe41924a115c6b0cf61786e8fd1b9271b6630c9926b52ab750701`。短時間の文書音声プローブはBarlineで発音する2秒より前に停止したため、実機試験では通常のPlay From Startから自然終了まで記録した。

MacBook Pro内蔵出力の48 kHzで、浮動の保存結果のピークは旧・新とも `0.098493009805679`、モーダルの保存結果のピークは両方 `0.070462785661221`。4試行すべてでDLSが24,000フレームを生成し、自然終了後のピークは0だった。外部コールバック欠落、描画期限超過、ルーティング欠落は0件。観測した総フレーム数には試行差があった。再生したProjectと素材のハッシュを保持した。[範囲WAVと実機出力の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-audio-transport/report.json>) · [通常再生の実行手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/trigger-boundary-audio.py>)

## 故障復旧と共用経路の再試験

英語1280 pt・2×で `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` にした。浮動Performance Boundaryを開き、初回のAppKit状態表示「Choices unavailable」を採取した。ホストの既定設定で両方を `resize` にし、同じ画面を2×→1×→2×に往復した。欄と一覧は前フレームを保持し、一覧の往復前後は75,264画素が一致した。どちらも復旧後にBarlineとUse Target AudioPathを確定し、Undo／Redo・保存・別起動のファイル一式が通常操作に一致した。[初回失敗・復旧後の編集と別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-modeless-initial-en2/>) · [倍率往復・復旧後の編集と別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-modeless-resize-en2/>)

モーダルのStart Boundaryでも初回にAppKitの「Choices unavailable」を表示し、同じ画面での倍率往復時に前フレームを保持した。往復前後は288,312画素中204画素に最大RGB差2があった。両方の復旧後にAlign to BeatとValid StartのBeatを確定して保存し、別起動の浮動Propertiesで復元した。ファイル一式は通常操作でモーダルから確定した結果に一致した。[モーダルの初回失敗・復旧後の編集](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-modal-initial-en2/>) · [モーダルの倍率往復・復旧後の編集](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/segment-trigger-boundary-modal-resize-en2/>)

共用一覧にも変更が入ったため、同じ候補でQuantizeを通常入口から開いた。分割欄の24候補とEsc後の値・フォーカスを確認し、英語1280 pt・2×の一覧は前回の受入候補と178,816画素が一致した。Reskia無効の比較構成は初回実装で全159 CTestが成功した。[Quantizeの画面と再試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/quantize-regression-trigger-en2/>) · [比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-trigger-boundary-native-ctest.log>)

境界とAudioPathの6欄を `dd98d81d…` で受け入れた。標準Releaseでは欄と候補一覧を専用Reskia／AppKitで描き、フォームのJUCEホストとReskia無効構成の旧描画は段階6で追う。試験機のオンライン物理画面はEV2785の1台。倍率の異なる物理ディスプレイ間での移動と音響録音・聴取は統合試験へ引き継ぐ。
