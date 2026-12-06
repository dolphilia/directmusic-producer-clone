# StylePlayerの候補欄

段階2の1bで、StylePlayerのStyle、ChordMap、Band、Harmony / Command Template、Shape、Harmonic Activity、Variation、Motifを専用のReskia描画へ接続した。欄の描画は `ClassicComboPaint`、候補一覧は `ClassicChoicePopup` が担当し、AppKitのビューとパネルに提示する。StyleのHomeキーは先頭の候補を確定し、一覧を開いたままBandとMotifを更新する。既存の生成設定、プレビュー、保存コマンドはフォームに接続したまま引き継いだ。[実装](../../apps/desktop/src/editors/StylePlayerDialog.cpp) · [先行候補の比較](macos-reskia-styleplayer-plugin-integration-2026-11-29.md#styleplayerの入力メニュー試聴)

| 対象 | SHA-256 |
|---|---|
| 比較用arm64実行ファイル | `0d3f3dbaba9f304b7bb77cb799c07182d98b7643f181c627ddbb59ab5bc3b0f9` |
| 比較用ZIP | `62d9a89f7495b2df806880edfa0bdedba088bbefd3e9b72afef47648c1386d94` |
| 初回実装のarm64実行ファイル | `647ad3c78d6be1cfb9907cb0a51e4d7aa984314f537249a975e79107b3ea921e` |
| 初回実装のZIP | `12d5383b7aace54c2bea0d33f2969e1f1e903f123250b20e1cf0699f6d49c5c1` |
| 受入候補のarm64実行ファイル | `3a26813ca7e1f7fa54f8eee97b01cfd87978cf829364e5c969ca35a4fece9a9f` |
| 受入候補のZIP | `01579c0b3231bd60ec0a287b0c498d97636b9f02d5e354d03ff63d2c1a834dc6` |
| 固定Reskia動的ライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `StylePlayer Proof.pro` | `be606cecd0026c9bf5cd7f6e54f8a76ac9dfdf67a5a1980c26eaec138fdd472a` |

アドホック署名済みZIPを空の場所に展開し、署名とarm64を確認した。標準ReleaseのCTest 160件、Reskia無効の比較構成159件が成功した。[受入候補、署名とRelease CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/styleplayer-transition-aligned/>) · [初回実装のビルド](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/styleplayer-choices-native/>) · [初回実装の比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-styleplayer-choices-native-ctest.log>)

通常比較では、Add-InsからStylePlayerを開き、`Style Designer Study.pro` の複数StyleでHome・Esc、BandとMotifの連動、候補がないMotifを確認する。`StylePlayer Proof.pro` では各欄を開き、選択と取消し、Variationの長い一覧、プレビューの再生・停止、固定Seedの生成・保存・別起動、同じ固定範囲WAVを比較する。診断PNGは `--snapshot-alert-choices` で候補一覧の描画元から採取する。

## 英語1280 pt・2×でのStyleとHome

別々の `Style Designer Study.pro` を開き、Add-InsのStylePlayerでHeartland Studyを選んだ。Style一覧を開き直してHomeを押すと、一覧を表示したまま先頭のBandless Studyを選択した。Escで一覧を閉じると、Bandless Study、Default Band、無効のNo Motifを両候補で確認できた。新候補では一覧を開いている間にもこれらの欄をAXから読み取れた。親を取り消してProject一式のハッシュを保持した。[旧候補の操作・入力ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-recheck-home-old-en2/>) · [新候補の操作・入力ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-home-new-en2/>)

## 英語1280 pt・2×での生成と別起動

`StylePlayer Proof.pro` の別コピーを開き、比較候補 `0d3f3dba…` と後続の展開候補 `3a26813c…` で8欄を開いた。Variationの一覧をEscで閉じるとAutoを保った。Two Patterns、C to G、Main Left、SignPost Guide、Rising、Harmonic Activity 2、Variation 2、Layer Motifを選択し、Seed 12345、4小節、Motif Start Measure 3を設定した。

診断用dylibを外し、MacBook Pro内蔵出力の48 kHzでPlay PreviewとStop Previewを確認した。ピークは両候補で0.053431760519743、停止後は0、外部コールバック欠落と描画期限超過は0件。Composeで生成した `Retirement Style Proof.sgp` はSave Projectで保存し、別プロセスで同じProjectから開いた。RIFFの相違はSegmentと埋め込みBandの生成GUID 2件に限られた。[旧候補の画面・入力・Core Audio](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-composition-old-en2/>) · [新候補の画面・入力・Core Audio](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-composition-new-en2/>) · [独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-composition-riff.json>)

保存したProjectを再度起動し、Treeから生成Segmentを開いて、FileのExport AudioとOS保存パネルで0〜12,288 tickを出力した。48 kHz・16-bitステレオの768,000フレームは全バイト一致し、SHA-256は `6b3091f59c9cc3d3d4c9088b69b8805bb01e14e41c952ef90557c121c1ff9b4f`。入力一式のハッシュを保持した。[固定範囲WAVの比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-generated-wav.json>)

8一覧の画面上の矩形は旧・新で同じだった。Variation一覧は `457,492,222,516` ptで、旧・新の画素差は53,966／458,208画素。新候補の同じ一覧を `--snapshot-alert-choices` で採取した診断PNGは画面と異なる680画素の最大RGB差が1だった。SHA-256は `03d44cd09fc2f7d1e63bc74adefde16cd1bccd6e499dc06c971011f8bdd2a740`。[8一覧の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-list-pixels-en2.txt>) · [Variationの診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-composition-new-en2/diagnostic.png>)

## Variationの末尾と故障復旧

英語1280 pt・2×でVariation一覧の下端にポインターを置き、両候補でVariation 32を表示した。最終行の上端は旧984 pt、新986 pt、行高は20 ptだった。同じ行をクリックして確定し、再表示してEscで値を保持した。親を取り消すとProject一式のハッシュを保持した。

候補 `3a26813c…` の `PRODUCER_COMBO_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` で「Choices unavailable」を画面から採取し、再描画後に末尾までスクロールしてVariation 32を確定した。ホストの既定設定で両方を `resize` にし、同じ画面の2×→1×→2×で前フレームを保持した。往復前後は458,208画素中325画素に差があり、最大RGB差は2だった。復旧後のスクロール・確定・Escも確認した。[通常の末尾と確定](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-scroll-new-en2/>) · [初回失敗と復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-scroll-initial-en2/>) · [倍率往復と復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-scroll-resize-en2/>)

## 日本語900 pt・1×での生成と別起動

両候補で8欄の通常操作、VariationのEsc、Seed 12345の試聴と停止、Compose、Save Project、別プロセスでの生成Segmentを確認した。8一覧の矩形は一致し、Variationの画素差は17,553／136,308画素だった。48 kHz実機のピークは英語の比較と一致し、停止後のピーク、外部コールバック欠落、描画期限超過は0だった。[旧候補の日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-matrix-old-ja1/>) · [新候補の日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-matrix-new-ja1/>) · [8一覧の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-list-pixels-ja1.txt>)

## 残る表示条件と復旧後の保存

英語1280 pt・1×と日本語900 pt・2×で、両候補を別々のコピーから通常起動し、同じ8欄の選択と取消し、試聴、生成、保存、別起動を確認した。8一覧の矩形は各条件で一致した。Variation一覧の画素差は英語1×で16,125／114,552画素、日本語2×で57,609／545,232画素だった。文字輪郭と一覧の縁を含めた計測値を矩形とともに保存した。[英語1×の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-list-pixels-en1.txt>) · [日本語2×の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-list-pixels-ja2.txt>)

英語1280 pt・2×の受入候補で、初回の状態表示から復旧した後と、同じ画面での2×→1×→2×から復旧した後に、候補を改めて選択した。両試行でPlay／Stop Preview、Compose、Save Projectを行い、別プロセスで生成したSegmentをTreeから開いた。画面、起動設定、保存前後のハッシュと実機音声のログを各試行に残した。[初回失敗からの生成・保存・別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-complete-new-en2-initial/>) · [倍率往復からの生成・保存・別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-complete-new-en2-resize/>)

通常8試行と復旧2試行のRIFFは、Segmentと埋め込みBandの生成GUID 2件を除いて全バイト一致した。2件の16バイトをマスクしたSHA-256は `ad2e2673cbe2adfcdefcdd963dc4bb0e42ea93e61853a4e2963e46d271652b2f`。10試行のMacBook Pro内蔵出力は48 kHz、ピーク `0.053431760519743`、停止後のピーク、外部コールバック欠落、描画期限超過は0だった。8欄を受け入れ、物理ディスプレイ間の移動と音響録音・聴取を統合試験へ引き継ぐ。[10試行のRIFFと実機出力](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/styleplayer-choices-completion-riff.json>)
