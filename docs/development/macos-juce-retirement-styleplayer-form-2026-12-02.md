# StylePlayerのCompose／Recomposeフォーム

段階2。Add-InsのStylePlayerから開く親フォームの本文、各ラベル、4入力欄、8候補欄、2チェック、進捗とボタンを専用NSViewへ移した。固定Reskiaの既存のコンボ、チェック、ボタン、進捗の描画を使い、入力、フォーカスとAXはAppKitのフィールドエディターとボタンへ接続した。StylePlayer Menuも `ClassicChoicePopup` へ接続し、Aboutは既定生成メッセージを使う。比較構成は従来のフォームを使う。標準ReleaseではJUCEの `TopLevelWindow` がモーダルの開始と終了、配置、タイトル部分のドラッグを仲介する。生成・参照更新・プレビュー・履歴は既存の処理へつないだ。[専用ビュー](../../apps/desktop/src/appearance/StylePlayerContent_mac.mm) · [モーダルの接続](../../apps/desktop/src/editors/StylePlayerDialogNative.cpp)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `c77ee914bef66179480b222a4be8e7e060637b344433e1649f190bbc158d6141` |
| 比較用ZIP | `791969c12d624d748ec1fa7dc8932ffd23d9926568da21b801f4d3212f1a60cc` |
| 検証用arm64実行ファイル | `d688fef390d5ba84f6b6207c873757d5fdc9e0e6dde63b0da22cef68e6c0cc4a` |
| 最終arm64実行ファイル | `7f84374ed06d79f64073fc4a2ee1af1f785588adeb0f6d85ef1efeef2f95ac29` |
| 最終ZIP | `a323bfab363c5969a77dcfe5d70258dcf174c53ce26f79433569cc4887979602` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `StylePlayer Proof.pro` | `be606cecd0026c9bf5cd7f6e54f8a76ac9dfdf67a5a1980c26eaec138fdd472a` |

署名済みZIPを空の場所に展開し、arm64と `codesign --verify --deep --strict` を確認した。専用ビューのコンパイル依存と未解決シンボルにJUCEは含まれなかった。標準Releaseの全160件と比較構成の全159件のCTestが通過した。[展開候補と描画依存](../../local/juce-retirement-dec01/styleplayer-parent-verified-candidate/) · [標準CTest](../../local/juce-retirement-dec01/styleplayer-parent-verified-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/styleplayer-parent-verified-compat-ctest.log)

## 画面と操作

`StylePlayer Proof.pro` を開き、Add-Ins → StylePlayer...を選んだ。ComposeはTwo Patterns Arrangement、12小節、Seed 0、Autoで開く。保存したSegmentをTreeから開いたRecomposeは4小節、Seed 12345、Variation 2で開く。両方ともフォームは570×571 pt。AppKitのAX矩形はボタンと入力欄の外側に1 ptずつ広がり、実描画とVariation一覧のアンカーは先行の矩形と一致した。選択中の名前はAppKitのフィールドエディターが描き、ラベルとボタンの文字輪郭には差がある。StylePlayer Menuは2項目が連続する共用一覧になった。[先行Compose](../../local/juce-retirement-dec01/styleplayer-parent-baseline-final-en2/) · [先行Recompose](../../local/juce-retirement-dec01/styleplayer-recompose-baseline-final-en2/)

Segment Nameに初期フォーカスがあり、21回のTabで無効の項目を飛ばして名前に戻る。Shift＋TabでStylePlayer Menuに戻る。Variationの一覧をEscで閉じると値を保持した。Shift＋F10でメニューを開き、AboutでReturnを押すと名前欄にフォーカスが戻った。Close StylePlayerと、別の試行でのCancelのAXPressでフォームが閉じた。どちらもProjectは入力と一致した。日本語IMEでは未確定の「あ」を表示し、最初のEscで変換を取り消し、次のEscでフォームを閉じた。[AboutとClose](../../local/juce-retirement-dec01/styleplayer-parent-verified-menu-en2/) · [CancelのAXPress](../../local/juce-retirement-dec01/styleplayer-parent-verified-ax-en2/) · [日本語IME](../../local/juce-retirement-dec01/styleplayer-parent-verified-ime-ja2/)

複数Styleを含む `Style Designer Study.pro` ではHeartland Studyを選び、その一覧でHomeを押した。Bandless Studyへの切替が一覧を開いたまま反映され、BandはDefault Band、Motifは無効のNo Motifになった。EscはStyleの変更を保持し、親のCancelではProject一式を保持した。[StyleとBand／Motifの連動](../../local/juce-retirement-dec01/styleplayer-parent-verified-multi-en2/)

## 編曲、音声と保存

英語の試行ではLengthの0、1025、1.5を拒否してフォーム内の説明を表示した。4に直すと説明が消え、IntroとEndはクリックとSpaceで切り替わった。日本語ではLength、Seed、Motif Start Measureを全角の４、１２３４５、３で入力した。両言語でTwo Patterns、C to G、Main Left、SignPost Guide、Rising、Activity 2、Variation 2、Layer Motifを選び、Retirement Style ProofをComposeしてSave Projectし、別プロセスでそのSegmentを開いた。独立RIFF照合で、先行との違いはSegmentと埋め込みBandの生成GUIDだけだった。[英語の入力と生成](../../local/juce-retirement-dec01/styleplayer-parent-verified-compose-en2/) · [日本語の入力と生成](../../local/juce-retirement-dec01/styleplayer-parent-verified-compose-ja1/)

MacBook Pro内蔵出力の48 kHz Core AudioでPlay Preview、Recompose PreviewとLayer Motifの発音を個別に確認した。Stop Previewで試聴のピークは0へ戻った。日本語の通常の固定Seed試聴のピークは先行と同じ0.053431760519743だった。ルーティング欠落、描画期限超過、外部コールバック欠落は0件だった。[試聴と停止](../../local/juce-retirement-dec01/styleplayer-parent-verified-compose-en2/)

保存済みのSegmentからRecomposeを開き、Seedを67890に変更してRecompose & Playした。既存Segmentで再生と停止を確認してSave Fileした。RIFFの `sphd` でSeed 67890と4小節を確認し、Undo後のSGPは初回生成と、Redo後のSGPは再生成と全バイト一致した。別プロセスで開いたRecomposeにもSeed 67890が出た。[保存・Undo／Redo・別起動](../../local/juce-retirement-dec01/styleplayer-parent-verified-recompose-en2/)

別起動したProjectの生成Segmentを開き、Export AudioとmacOSの保存パネルで0〜12,288 tickを書き出した。48 kHz・16-bitステレオの768,000フレームは先行候補と全バイト一致した。SHA-256は `6b3091f59c9cc3d3d4c9088b69b8805bb01e14e41c952ef90557c121c1ff9b4f`。[範囲WAVとRIFFの照合](../../local/juce-retirement-dec01/styleplayer-parent-verified-arrangement.json)

## 診断と復旧

`--snapshot-project-choice` で親フォーム、`--snapshot-alert-choices` でVariation一覧を実画面と同じ描画から採取した。英語2×のフォームは1,301,880画素中3,297画素、最大RGB差2。日本語2×の一覧は545,232画素中830画素、最大差1だった。`PRODUCER_STYLEPLAYER_FORM_SURFACE_FAILURE=initial` でAppKitが「StylePlayer display unavailable」を表示し、再描画後に試聴・生成と別起動を続けられた。既定ホストで `resize` を指定し、同一ディスプレイの2×→1×→2×で前フレームを保持した。倍率を戻した親フォームは1,301,880画素中1,596画素に差があり、最大RGB差は12。Variation一覧も独立して故障させ、往復後は458,208画素中325画素に差があり、最大差2だった。復旧後の生成・保存・別起動を確認した。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[英語フォームの診断PNG](../../local/juce-retirement-dec01/styleplayer-parent-verified-diagnostics-en2/) · [日本語一覧の診断PNG](../../local/juce-retirement-dec01/styleplayer-parent-verified-popup-ja2/) · [画素照合](../../local/juce-retirement-dec01/styleplayer-parent-verified-pixels.txt) · [初回失敗の状態表示](../../local/juce-retirement-dec01/styleplayer-parent-verified-initial-status-en2/initial-status.png) · [初回失敗からの復旧](../../local/juce-retirement-dec01/styleplayer-parent-verified-recovery-initial-en2/) · [親フォームの倍率変更からの復旧](../../local/juce-retirement-dec01/styleplayer-parent-verified-recovery-resize-en2/) · [Variation一覧の倍率変更からの復旧](../../local/juce-retirement-dec01/styleplayer-parent-verified-recovery-popup-resize-en2/) · [実行結果一覧](../../local/juce-retirement-dec01/styleplayer-parent-verified-matrix.log)
