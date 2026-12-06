# 再生中のTransition

2026-12-02（日本時間）。段階2。View → Transport → Transition...の本文、枠、ラベルとQueue／CancelをReskiaの専用ビューへ移した。Destination、Start、Bridge、Invalidationの4欄は `TextChoiceContent` と既存の `ClassicChoicePopup` を使う。Motif BandとAdd Project Waveとウィンドウを共用し、同じコマンドで演奏元の検証、境界とBridge、Invalidation、予約を処理する。[Transitionと共用窓](../../apps/desktop/src/Main.cpp) · [専用ビュー](../../apps/desktop/src/appearance/TextChoiceContent_mac.mm) · [4欄の先行受入](macos-juce-retirement-entry-modal-choices-2026-11-30.md)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `c77ee914bef66179480b222a4be8e7e060637b344433e1649f190bbc158d6141` |
| アドホック署名済みZIP | `791969c12d624d748ec1fa7dc8932ffd23d9926568da21b801f4d3212f1a60cc` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Queue Study.pro` | `08b425390aba1541ccdb2005f2575931392df95d9508d9e42a5fc5a83a4efb70` |
| 入力 `Host.sgp` | `d4a6115b1ab7e290320ec74851004a1d1cb80ab741e3a08c07c99045b8883bde` |
| 入力 `Bridge.sgp` | `a48c2bafc5198ff803445fff70106e3148ea0198537d130132b808f5ad16a355` |
| 入力 `Second.sgp` | `c23dc7e3962c41f7881f82fa83eb53974f72d707517f845f032dab56068ad666` |

先行候補はMotif BandとAdd Project Waveを移した `b68c044e…`。新候補を空の場所へ展開し、arm64と `codesign --verify --deep --strict` を確認した。専用描画ターゲットのコンパイル依存にJUCEヘッダーを含まず、標準ReleaseのCTest 160件と比較構成の159件が通過した。[候補と依存](../../local/juce-retirement-dec01/transition-form-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/transition-form-final-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/transition-form-final-compat-ctest.log)

`Queue Study.pro` のHost.sgpをPlay From Startで再生し、View → Transport → Transition...を開いた。初期値はFirst、Next Bar、Direct、Use Destination's Default。Queue → Cancel → Destination → Start → Bridge → Invalidationの順とShift＋Tabを照合し、一覧をEsc、親フォームをCancelで閉じると予約を入れず、Hostの演奏を保持した。英語350×364 pt、日本語429×364 ptの窓は先行と同じ座標で開いた。新候補はQueueのフォーカスを点線で表示し、AppKitのAXは各入力欄とボタンの各辺を1 pt広く報告した。説明の3行は英語2×で字形上端が一致した。日本語の折返しを先行に揃え、各行の字形上端は2〜3画素下だった。字幅とタイトルの字の太さに画素差がある。英語2×の `--snapshot-project-choice` と通常画面は509,600画素中982画素、日本語2×の `--snapshot-alert-choices` と通常のDestination一覧は142,688画素中136画素が異なり、RGB成分差はいずれも最大1だった。[英語の先行画面](../../local/juce-retirement-dec01/transition-form-baseline-en2/) · [日本語の先行画面](../../local/juce-retirement-dec01/transition-form-baseline-ja2/) · [英語のフォーム診断](../../local/juce-retirement-dec01/transition-form-final-diagnostic-en2/) · [日本語の一覧診断と字形比較](../../local/juce-retirement-dec01/transition-form-final-popup-ja2/)

英語・日本語でSecond、Next Bar、Bridge、Don't Cut Offを選んでQueueした。英語では4欄を選択した後にTabでQueueへ移り、Returnでも確定した。MacBook Proのスピーカーを選んだ48 kHzのCore AudioでHost → Bridge → Secondの順に切り替わり、BridgeとSecondの間で発音フレーム数が増え、Secondが自然終了した。先行候補と新候補のピークは0.038011405616999で、自然終了後のピーク、ルーティング欠落、描画期限超過、外部コールバック欠落は0だった。別の試行ではSecondの演奏中にフォームを開き、Secondの自然終了を待ってからQueueすると演奏元が停止または変更された旨の警告を表示し、予約は入らなかった。すべての試行でProjectと5本のSegmentのSHA-256が一致した。[日本語の選択とCore Audio](../../local/juce-retirement-dec01/transition-form-final-queue-ja2/) · [QueueのReturn確定](../../local/juce-retirement-dec01/transition-form-final-queue-key-en2/) · [演奏元の終了時の警告](../../local/juce-retirement-dec01/transition-form-final-stale-en2/)

英語の両候補でExport to WaveのWAV Captureを演奏前に開始し、Secondの自然終了を待って停止した。先行試験と同じ切り出し方で、最後の非ゼロフレームまでの8秒を比較した。48 kHz・16 bitステレオの384,000フレームは全バイト一致し、SHA-256は `3f904637e932827101bf2c39f1647ecdb6de96ba97fa5cedc09bba8ea85c4b64`。元の収録はキャプチャ開始からの無音区間を含む。物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[先行のWAVとCore Audio](../../local/juce-retirement-dec01/transition-form-record-reference-verified-en2/) · [新候補のWAVとCore Audio](../../local/juce-retirement-dec01/transition-form-final-record-en2/) · [抽出範囲とハッシュ](../../local/juce-retirement-dec01/transition-form-final-candidate/recording-comparison.json)

日英1×でTabと取消しを再試験した。フォームの初回生成を強制的に失敗させるとAppKitで状態を表示した。同じ画面で2×→1×→2×と変更した際にフォームとDestination一覧を個別に失敗させると前フレームを保持し、復旧後のフォーム509,600画素と一覧116,480画素はすべて一致した。共用窓のMotif BandでTab順、Band一覧からのEsc、親の取消しと素材の一致を再試験した。[英語1×](../../local/juce-retirement-dec01/transition-form-final-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/transition-form-final-1x-ja/) · [初回失敗](../../local/juce-retirement-dec01/transition-form-final-initial-en2/) · [フォームの倍率変更](../../local/juce-retirement-dec01/transition-form-final-form-resize-en/) · [一覧の倍率変更](../../local/juce-retirement-dec01/transition-form-final-popup-resize-en/) · [Motif Bandの回帰](../../local/juce-retirement-dec01/motif-band-transition-final-regression-en2/)
