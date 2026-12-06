# Motif Band・Project Wave・Transition・WAV書き出しの候補欄

段階2の1bで、Motif Band、Add Project Wave、TransitionのDestination・Start・Bridge・Invalidation、Export AudioのSample rateを `AppOwnedAlertWindow::addClassicChoice` へ接続し、候補 `3a26813c…` で受け入れた。欄の図形と文字を `ClassicComboPaint`、一覧を `ClassicChoicePopup` で描き、AppKitに提示する。7欄の `addComboBox` と `getComboBoxComponent` の呼び出しを除去した。親ダイアログは既存ホストを使い、選択値を既存のコピー、DLS Wave追加、遷移予約、WAV書き出しへ渡す。[実装](../../apps/desktop/src/Main.cpp) · [共用部品](../../apps/desktop/src/appearance/ProducerLook.cpp)

| 対象 | SHA-256 |
|---|---|
| 比較用arm64実行ファイル | `52fd1ba4eb843db9ede8b3b2e846291758e39d98597841f88d3bbd3abbd5c9e9` |
| 比較用ZIP | `2e41832a9f1be68e18a4cdd1d1d98ac3457f31c06e646aeca128e6d903efadb2` |
| 作業中のarm64実行ファイル | `4e391435948817d2e49232f63078d94fec7e45466143b7f2aeb8e46acef6f8eb` |
| 作業中のZIP | `e4f297493b8f540d8bbe274e4f55ed0fa9ebac5df25c1142f31561de320b31de` |
| 固定Reskia動的ライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

標準ReleaseのCTest 160件と互換構成159件が成功した。アドホック署名済みZIPを空の場所へ展開し、arm64と署名を確認した。[展開候補、署名とRelease CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/entry-modal-choices-native/>) · [互換構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-entry-modal-choices-native-ctest.log>)

DLS試聴設定の日本語文字幅を調整した次の展開候補 `0d3f3dbaba9f304b7bb77cb799c07182d98b7643f181c627ddbb59ab5bc3b0f9` で、Motif Band、Add Project Wave、Transitionを確認した。ZIPのSHA-256は `62d9a89f7495b2df806880edfa0bdedba088bbefd3e9b72afef47648c1386d94`。今回の7欄は同じ実装を使う。Releaseの160件と互換構成159件が成功し、欄と一覧の描画ターゲットのコンパイル依存にJUCEのヘッダーがないことを確認した。[調整後の候補・ビルド・コンパイル依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-modal-dls-aligned/>) · [互換構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-document-modal-dls-aligned-ctest.log>)

## 比較する通常操作

- StyleのTreeからMotifを開き、Motif SettingsのAssign Bandで候補を切り替える。取消しとコピー、Undo／Redo、保存と別起動のMotif所有Bandを照合する。
- DLS CollectionのWave一覧でAdd Project Waveを開き、Project内のWaveを選ぶ。取消しと追加、Undo／Redo、保存と別起動のPCMと参照を照合する。
- 有限のPrimaryが演奏中にTransitionを開き、各欄の取消し、目的地・境界・Bridge・Invalidationを確定する。実機で切替順と各Segmentの発音を確認する。
- SegmentのFileからExport Audioを開き、入力範囲を固定してSample rateを変更する。OSの保存パネルの取消しと確定、WAVのヘッダーとPCM、ProjectとSegmentの保存バイトを照合する。

## Export Audioの英語1280 pt・2×

別々の作業コピーの `Path Designer Proof.pro` から `Send Arrangement.sgp` をTreeで開き、FileのExport Audioを呼んだ。既定は48,000 Hzで、96,000 Hzにカーソルを置いてEscすると既定値を保持した。親の取消しとOSの保存パネルの取消しでもファイルを生成しなかった。0〜3,072 tickを指定して保存パネルを開き、試験専用の出力先へ44,100 Hzと96,000 Hzで保存した。ステレオ16-bitの各ファイルは旧・新で全バイト一致し、Project／Segmentを含む入力一式のハッシュを保持した。

| 書き出しレート | フレーム | WAVのSHA-256 |
|---|---:|---|
| 44,100 Hz | 88,200 | `f95862019f2ae8280ff2ae73fff3d42373e29455d275f9d298a0c79af7d72aff` |
| 96,000 Hz | 192,000 | `04d542ff504b3f30fe2738a3b835fc99cbd9c59727dba9842cfaad03e3c8bd51` |

欄は `530,518,310,22` pt、一覧は `530,496,310,64` ptで寸法と候補行のAX矩形が一致した。画素差は欄が651／27,280画素、一覧が1,289／79,360画素で、差は文字と選択印の範囲にあった。実機の画面比較は `--open`、`--ui-settings`、`--monitor-probe` とAppKit／Reskiaの試験設定で、音声機器を列挙しない診断用dylibを使用した。本ケースはオフライン書き出しの確認。[旧候補の画像・操作・WAV](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-export-old-en2/>) · [新候補の画像・操作・WAVと素材のハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-export-new-en2/>)

## Add Project Waveの英語1280 pt・2×

比較候補 `52fd1ba4…` と調整後の候補 `0d3f3dba…` で、`S3 Study.pro` のTreeから `S3 Collection.dlp` を展開し、子の `S3 Collection` を開いた。Add Project Waveの一覧からEscで `Tone (Tone.wvp)` を保持し、親を取り消した。追加を確定するとWave 3 Toneを選択した。保存、Undoで入力のバイト列へ復帰、Redo、別起動でCollectionを開き直すところまで確認した。

欄と一覧の旧・新の矩形はそれぞれ `545,445,280,22` pt、`545,443,280,24` pt。2×の画素差は欄が1,268／24,640画素、一覧が862／26,880画素だった。独立RIFF照合では既存の楽器・Wave・参照が同じで、追加された3件目のPCM 1,600 bytesと形式が `Tone.wvp` と全バイト一致した。両候補の相違は新規Waveの `dlid` と `guid` に限られた。入力Project、DLP、WVPのSHA-256と両候補の保存ハッシュを実行資料に記録した。[旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-project-wave-verified-old-en2/>) · [新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-project-wave-verified-new-en2/>) · [独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-project-wave-riff-en2.json>)

## 再生中のTransitionの英語1280 pt・2×

`Queue Study.pro` の `Host.sgp` をPlay From Startで再生し、View → Transport → Transitionを開いた。Destination一覧と親を順に取り消して演奏元を保持した後、Second、Next Bar、Bridge、Don't Cut Offを選びQueueした。診断用dylibを外し、旧候補 `52fd1ba4…` と候補 `0d3f3dba…` をMacBook Pro内蔵スピーカーの48 kHz Core Audioで再生した。HostからBridge、Secondへの切替を観測した。新候補はBridgeとSecondのコールバックで非ゼロの出力を記録し、双方の試験でルーティング欠落・描画期限超過・外部コールバック欠落は0件だった。Projectと5本のSegmentは全バイトを保持した。[旧候補の操作・入力ハッシュ・Core Audio](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-transition-verified-old-en2/>) · [新候補の操作とCore Audio](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-transition-final-new-en2/>) · [素材の先行試験](reconstruction-gui-primary-queue-2026-11-12.md)

各一覧の矩形と選択した候補行のAX矩形は旧・新で一致した。画素差はDestinationが1,747／116,480画素、Startが5,384／183,680画素、Bridgeが2,075／138,880画素、Invalidationが5,785／94,080画素だった。差の範囲は文字と選択印の周囲だった。

## Motif Bandの英語1280 pt・2×

`Style Designer Study.pro` の `Heartland Study.stp` からaccordionを開き、Expand Pattern PartとMotif Bandページを経てCopy Bandを開いた。候補一覧をEscで閉じて親を取り消した後、Alternateを選んでCopyした。Motif所有のAlternateを開き、保存、Undoで元のSTP、Redoで保存したSTPに戻ることを確認した。別プロセスでMotifのOpen Motif Bandから同じBandを開いた。独立RIFF照合ではaccordionの `pttn` に追加された `DMBD` だけが変更され、追加Bandは生成GUID以外、Style所有のAlternateと一致した。入力STP、比較用Project、旧・新の保存SHA-256を実行資料に記録した。

欄は `545,460,280,22` pt、一覧は `545,458,280,44` ptで旧・新が一致した。2×の画素差は欄が800／24,640画素、一覧が1,037／49,280画素だった。[旧候補の操作と画像](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-motif-final-old-en2/>) · [新候補の操作と画像](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-motif-final-new-en2/>) · [独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-motif-riff-en2.json>)

## Motif BandとAdd Project Waveの日英・1×／2×

英語1280 ptと日本語900 ptの1×・2×で、それぞれ別々の作業コピーを開いた。MotifのAlternateとDLSのToneについて、一覧と親の取消し、確定、Undoで入力へ復帰、Redo、保存と別起動を全条件で確認した。独立RIFF照合では、MotifにはStyle所有のAlternateに一致するBandが生成GUIDを伴って追加され、DLSには同じ形式とPCMを持つWaveが生成識別子を伴って追加された。欄と一覧の矩形が全条件で一致した。1×の一覧の画素差はMotifが461／12,320画素、DLSが398／6,720画素だった。[日英・倍率別の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-copy-matrix-pixels.txt>) · [全条件の独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-copy-matrix-riff.json>)

## TransitionとExport Audioの日英・1×／2×

Transitionも英語1280 ptと日本語900 ptの1×・2×で比較した。各試行でBridgeとSecondへの実機切替を観測し、48 kHzのCore Audioのピーク、欠落0件、入力一式のハッシュが一致した。欄と一覧の位置は同じだった。日本語2×で「次の小節」の一覧の文字幅は旧86 px、新74 px、閉じた欄は旧86 px、新100 pxだった。日本語の図形とヒット領域を維持し、閉じた欄と一覧の文字を12.9 ptへ調整した。[調整前の日英・倍率別の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-transition-matrix-pixels.txt>)

調整後の候補 `3a26813ca7e1f7fa54f8eee97b01cfd87978cf829364e5c969ca35a4fece9a9f` では、「次の小節」が一覧87 px、閉じた欄86 pxになった。Invalidationの閉じた欄は旧262 px、調整後261 pxだった。ZIPのSHA-256は `01579c0b3231bd60ec0a287b0c498d97636b9f02d5e354d03ff63d2c1a834dc6`。標準Release 160件、互換構成159件に成功した。[文字幅の再測定](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-transition-adjusted-text-widths.txt>) · [展開候補、署名とRelease CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/styleplayer-transition-aligned/>) · [互換構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-styleplayer-transition-aligned-ctest.log>)

Export Audioも同じ4条件で旧・新の別コピーを使い、一覧のEsc、親の取消し、OS保存パネルの取消しと確定を確認した。画面の欄・一覧矩形は同条件で一致し、1×の一覧の画素差は583／19,840画素。0〜3,072 tickを書き出した8試行の44,100 Hzと96,000 HzのWAVは、各レートで英語2×の結果と全バイト一致した。[書き出しの画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-export-matrix-pixels.txt>) · [全条件のWAVハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-export-matrix-wavs.json>)

## 診断PNGとサーフェス復旧

候補 `3a26813c…` で `PRODUCER_COMBO_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` を指定し、通常の入口から一覧を開いた。AppKitの「Choices unavailable」を採取し、再描画後に各操作を続けた。同じ一覧を `--snapshot-alert-choices` で診断PNGに保存した。4例の画面とPNGのRGB差は最大1だった。

| 一覧 | 2×の比較画素 | 診断PNGと画面の差 | 同じ画面の2×→1×→2×後の差 |
|---|---:|---:|---:|
| Motif Band | 49,280 | 77 | 0 |
| Add Project Wave | 26,880 | 64 | 0 |
| Export Audio | 79,360 | 67 | 0 |
| TransitionのDestination | 142,688 | 136 | 0 |

`PRODUCER_APPKIT_WINDOWS` を外した既定ホストでは、両方の失敗指定を `resize` にして、一覧を開いたまま倍率を変更した。前フレーム保持と再描画を確認した。復旧後、Motif BandとDLSは編集・履歴・保存・別起動、TransitionはBridgeとSecondへの実機切替、Export AudioはOS保存パネルを経た44.1／96 kHzのWAVを照合した。書き出したWAVは比較用の通常操作と全バイト一致した。日本語のTransitionは調整後に900 pt・1×でも切替とCore Audioを確認した。[初回状態・診断PNG・倍率往復のハッシュと比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-recovery-summary.txt>) · [調整後の日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-transition-adjusted-ja1/>)

## 保存後の試聴

日本語1×のGUIで保存した作業コピーを候補ごとに複製し、診断用dylibを外してMacBook Proの内蔵出力を使った。accordionではコピーしたAlternateのままPlay From Startで自然終了し、旧・新ともSample framesは61,393、非ゼロのフレームは64,302、ピークは0.024200761690736だった。DLSは保存済みCollectionを開き、Sample / LoopでWave 3 Toneを選んでAuditionした。旧・新ともDLS framesは4,801、非ゼロのフレームは4,721、ピークは0.009909110143781だった。4試行とも48 kHz、停止後のピーク0、外部コールバック欠落0、描画期限超過0だった。試聴前後のProjectと参照のSHA-256を保持した。[Motifの実機出力](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-motif-audio-new/>) · [DLSの実機出力](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-project-wave-audio-new/>)

同じ試聴をExport to WaveのStart／Stop WAV Captureで収録した。先頭と末尾のデジタル無音を除いた48 kHz・16-bitステレオを別ファイルに保存すると、Motifの51,601フレームとDLS Waveの4,799フレームは旧・新で各々全バイト一致した。元の収録、抽出範囲、SHA-256は個別に記録した。[Motif・DLS Waveの収録範囲とハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-recorded-motif-and-wave-ranges.json>)

Transitionも、Hostを再生する前にStart WAV Captureし、BridgeからSecondへ切り替わって自然終了した後にStop WAV Captureした。最後の非ゼロフレームまでの8秒を切り出した384,000フレームのWAVは旧・新で全バイト一致し、SHA-256は `8eb4fa509215df546da6f63ef7d9704db7c3c6e0fd0e55117bf5c4d9aaf9318c`。物理ディスプレイ間の移動と音響録音・聴取は統合試験で行う。[Transitionの収録と範囲WAV](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-recorded-transition-range.json>)
