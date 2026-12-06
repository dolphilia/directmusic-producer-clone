# Sequence ToolbarのAppKit操作と浮動窓

2026-12-05。段階6b。Sequence Part、Snap、PChannelの選択とPChannelのテキスト入力をAppKitへ移した。Reskiaの本文をドックと浮動窓で共用し、浮動窓の埋め込みpeerを外した。アクティブなTimelineが切り替わると、選択肢と表示値もその文書へ切り替わる。[ツールバー](../../apps/desktop/src/appearance/NativeSequenceToolbar_mac.mm) · [Timelineとの接続](../../apps/desktop/src/editors/Timeline.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `726d7198147c607d9b484db56d944cb30709382334489c9b496519ebaff7337f` |
| 署名済みZIP | `a8421a021b19589e82983ac9fd5a1bbd732e15373cb912797831c10ad143fdee` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

`Windows Focus Baseline.pro` の英語2×では浮動窓を別プロセスで `(980, 545)` pt、415×55 ptに復元し、埋め込みpeerの診断値は `false` だった。日本語1×の900 pt幅ではツールバーが2段に収まり、一覧の初回描画失敗から選択操作を復旧した。日英とも `DenseStrips.sgp` でPartからPChannelへの連動を確認し、`EditPosition.sgp` でSnapのキー確定後にノートを削除した。Undoは素材を、Redoは保存結果を復元した。日英と先行候補の編集SGPが全バイト一致し、SHA-256は `6bf22c6ffdf5cfbccadb51825083cb76675c16f2717b944d585a1ee6c9e45911` だった。[英語の浮動窓](../../local/juce-retirement-dec01/appkit-native-sequence-toolbar-proof.xlh4zf/fixed-sequence-float-en2/) · [日本語のドックと初回復旧](../../local/juce-retirement-dec01/appkit-native-sequence-toolbar-proof.xlh4zf/fixed-sequence-dock-ja1/)

PChannel一覧の取消しと選択、手入力のReturn、無効な0、Esc、フォーカス移動とTabによる確定を日英で照合した。PChannel 23のAX値を確認してノートを挿入し、別プロセスでPartを復元した。日英と先行候補の保存SGPは全バイト一致し、SHA-256は `0213b46c1ff6b472a91f61d0bb71de8fc4343191043bbe18ac0e41b46c05c8ea` だった。[英語のPChannel](../../local/juce-retirement-dec01/appkit-native-sequence-toolbar-proof.xlh4zf/fixed-pchannel-float-en2/) · [日本語のPChannel](../../local/juce-retirement-dec01/appkit-native-sequence-toolbar-proof.xlh4zf/fixed-pchannel-dock-ja1/)

起動時の浮動窓をタイトルのダブルクリックで再ドックした。同じ候補で48 kHzのCore Audio再生と即時停止を確認し、外部コールバック・モニターの欠落と描画期限超過は0件、停止時のピークは0だった。試験前後でProjectの全ファイルのハッシュは一致した。音響録音・聴取は統合試験に引き継ぐ。[再ドックと再生](../../local/juce-retirement-dec01/appkit-native-sequence-toolbar-proof.xlh4zf/accepted-redock-audio-en2/)

標準ReleaseのCTest全160件と比較構成全159件が通過した。展開アプリの署名と監査用再リンクの `__TEXT,__text` を照合した。描画専用87オブジェクトのJUCEヘッダー参照は0件で、標準リンクには `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトが残る。候補265件と証拠543件をCT2000X8に保管し、ハッシュと展開アプリの署名を照合した。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-sequence-toolbar-fixed-signed.B0gcSu/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-sequence-toolbar-2026-12-05.tsv)
