# UIF-09-08　外部Scene復元後のProject Tree

同じProjectを開いたまま、元の場所へ戻したSceneをTreeから開けるよう修正し、受け入れた。1280 ptではScriptのRefresh後にファイル行が戻り、900 ptでは欠落行のReturnからTimelineを開いた。欠落と同名別GUIDの診断を確認し、両幅で各7ファイルの内容を保持した。S5とS6の直接・Send各96,000 framesは前候補の対応経路と一致した。Release CTestは148件、core ASan／UBSanは147件成功した。[独立照合結果](../../local/evidence/ui-fidelity/UIF-09-08/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-09-08/ctest.log) · [core ASan／UBSan](../../local/evidence/ui-fidelity/UIF-09-08/ctest-core-asan.log)

## 原版と再現条件

O。UI11の図83と88で、再起動後のBGNightのEmbedとBGDawnのReferenceがTreeとAdd/Remove Filesに戻ることを確認した。SEG-13の図04では、別起動後にTreeの `Segment1.sgp` をダブルクリックすると内側の文書行とTimelineが開く。SEG-14の図03は別Projectへの貼り付け時にScript5が欠落した試行で、ファイル指定が開いた。SEG-15では参照先の移動・欠落が追試に残っている。4文書と4図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。開いたまま外部Sceneを戻す挙動はMac側の判断とした。[原版のTree](../../legacy/windows/docs/analysis/original-gui/figures/con-83-reopen-reference.jpg) · [原版の参照一覧](../../legacy/windows/docs/analysis/original-gui/figures/con-88-reopen-both.jpg) · [原版の文書を開く操作](../../legacy/windows/docs/analysis/original-gui/seg-13-reopen.md#segment1-の表示と入力値) · [原版の別Projectでの欠落](../../legacy/windows/docs/analysis/original-gui/figures/scrproject-03-missing-prompt.jpg) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-09-08/original.sha256)

L。macOS 15.6.1、arm64、1280×828 pt／900×828 pt、Retina 2倍。S5とS6で保存した `Script Audition Proof.pro` と6子文書をそれぞれ複製した。旧候補ではSceneを退避してProjectを開き、元のSGPを戻した後も欠落行をダブルクリックすると `No such file or directory` が出た。S6の記録では、同じ状態に対してScriptから再生できることを確認済みだった。[旧候補の欠落行](../../local/evidence/ui-fidelity/UIF-09-08/baseline/missing.jpg) · [ファイルを戻した後のエラー](../../local/evidence/ui-fidelity/UIF-09-08/baseline/restored-but-tree-fails.jpg) · [S6の再現記録](ui-fidelity-uif-09-07-2026-11-19.md)

## 実装と復元

Project Sessionの起動時読み込みと再試行が、同じパス解決、RIFF読取、GUID照合、重複検査を使うようにした。Treeの欠落行から開く操作はその参照を再試行する。ScriptのRefreshはContainerが解決した外部ファイルのうち、Projectの未解決参照に対応する項目だけを再試行する。復元は既存の参照へ文書を割り当てるため、Projectに行を追加せず、別文書の編集中の状態も保持する。回帰試験で明示パスマッピング、欠落、不正RIFF、別GUID、同じ参照の再試行、無変更保存を確認した。[実装差分](../../local/evidence/ui-fidelity/UIF-09-08/source-delta.patch)

1280 ptでは、欠落中にRefreshするとSceneのリンク診断が出て、StartSceneも5行目で失敗した。演奏開始・DLS・Secondaryは0。元のSGPを戻してRefreshすると、ScriptのCount 7とScript Designerのウィンドウを維持したまま、Treeのファイル行が正常に戻った。ダブルクリックでSceneのTimeline、文書行、Primaryが揃った。Script ContentのSceneはReference Runtime、BirdはEmbed Runtimeのままだった。[欠落診断](../../local/evidence/ui-fidelity/UIF-09-08/wide/missing-diagnostic.txt) · [Refresh後](../../local/evidence/ui-fidelity/UIF-09-08/wide/refreshed.jpg) · [SceneのTimeline](../../local/evidence/ui-fidelity/UIF-09-08/wide/opened.jpg) · [Script Content](../../local/evidence/ui-fidelity/UIF-09-08/wide/reference.jpg)

900 ptでは、欠落行のダブルクリックでファイル名と欠落理由を確認した。同じファイル名にBird Overlayのコピーを置くと、GUIDの不一致を表示して欠落行を維持した。元のSceneを戻し、その行を選んでReturnを押すと、同じProjectでSceneのTimelineが開いた。両幅でSave Project後の7ファイルは元の各コピーと全バイト一致し、PROのファイルシステム上の更新時刻だけが変わった。900 ptで保存したProjectを別プロセスで開くと、設定から閉じたルートが復元され、展開とファイル行のダブルクリックでSceneが開いた。[GUID不一致](../../local/evidence/ui-fidelity/UIF-09-08/narrow/wrong-guid.jpg) · [Return前](../../local/evidence/ui-fidelity/UIF-09-08/narrow/before-return.txt) · [Return後](../../local/evidence/ui-fidelity/UIF-09-08/narrow/opened.jpg) · [別起動後のScene](../../local/evidence/ui-fidelity/UIF-09-08/reopen/opened.jpg) · [保存後の独立照合](../../local/evidence/ui-fidelity/UIF-09-08/verification.json)

## 配布候補と演奏の回帰

新しいビルドディレクトリで固定JUCE 9.0.5からReleaseを構成した。UIF-09-01と照合した229入力の差は上記実装と試験の5ファイル。アドホック署名したZIPを別ディレクトリに展開し、同じ実行ファイルと署名を照合した。修正のGUIはすべて展開先から起動し、1280 pt、900 pt、別起動の各プロセスが終了コード0で終わった。[修正後の配布ZIP](../../build/uif-09-08/DirectMusic%20Producer%20macOS%20arm64.zip) · [候補のSHA-256](../../local/evidence/ui-fidelity/UIF-09-08/candidate.sha256) · [署名](../../local/evidence/ui-fidelity/UIF-09-08/extracted-signature-check.txt)

1280 ptのS5では、Sceneの再演奏と、別の演奏でBirdを重ねて個別停止する操作を確認した。Birdは2,624 framesで停止し、Sceneは2秒まで続いた。900 ptのS6では、MissingAliasの29行目の診断とCount 7、発音0を照合した。連番2本目の `Retry1.wav` があると開始が拒否され、既存WAVを保持した。失敗表示を解除して空の保存先で2経路の収録を確定した。[BirdとSceneのcallback](../../local/evidence/ui-fidelity/UIF-09-08/wide/bird-series.jsonl) · [不明alias](../../local/evidence/ui-fidelity/UIF-09-08/narrow/alias-diagnostic.txt) · [連番衝突](../../local/evidence/ui-fidelity/UIF-09-08/narrow/collision.jpg)

両演奏の48 kHz／256 framesのcallbackはDLS 36,000 frames、3,072 tick・2.000秒で自然終了した。Lyricは0／768 tick、Script Trackは384／768 tick。発音から12,000／24,000 framesで、後者はS5の `S5 verified 8` とS6の `S6 recovered 8` を確認した。直接・Send各96,000 framesが元のS5・S6の対応経路と全サンプル一致し、前後は無音。Script、経路、Monitor、収録のドロップは0。Core Audio callbackと内部収録を確認し、音響録音・聴取と物理MIDIは未検証。[S5の直接WAV](../../local/evidence/ui-fidelity/UIF-09-08/wide/output/Recovery.wav) · [S5のSend WAV](../../local/evidence/ui-fidelity/UIF-09-08/wide/output/Recovery1.wav) · [S6の直接WAV](../../local/evidence/ui-fidelity/UIF-09-08/narrow/output/Recovery.wav) · [S6のSend WAV](../../local/evidence/ui-fidelity/UIF-09-08/narrow/output/Recovery1.wav) · [照合コード](../../local/evidence/ui-fidelity/UIF-09-08/verify.py)

次はUIF-09-09で統合の完了条件と資料台帳を監査し、残る作業を再構築計画へ結び直す。[統合試験の計画](../plans/macos-original-gui-refinement-plan.md#uif-09-統合と引継ぎのケース)
