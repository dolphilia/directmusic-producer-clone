# Transport ControlsツールバーのAppKit操作と浮動窓

2026-12-05。段階6b。Primaryの選択、再生・停止・録音・Transition、現在テンポとそのスピン、Alternate Tempoの操作部をAppKitへ移した。ドックと浮動でReskiaの本文を共用し、浮動窓の埋め込みpeerを外した。[ツールバー](../../apps/desktop/src/appearance/NativeTransportToolbar_mac.mm) · [再生と編集への接続](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `4ff3f0efae119a5d5d36dc1d615d5998da3705e31b804e29ecf21936ea3eac70` |
| 署名済みZIP | `c111e548d29fc0bd4322ce0b8e9742ba4db686ef55b37e791a024349aa70255f` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

`Meter Study.pro` の英語2×で現在テンポの入力をEscで取り消し、130.25をReturnで確定した。スピンの上下、保存、Undo／Redoを操作した。Redo後の保存SGPは最初に保存したものと全バイト一致し、別起動では130.00を表示した。[テンポ編集と保存](../../local/juce-retirement-dec01/appkit-native-transport-toolbar-proof.qxeKDb/tempo-field-en2/)

英語2×の浮動窓と日本語1×のドックでAlternate Tempoを開き、124.5%の入力、スピン、Tab、取消し、再表示とフォーカス復帰を照合した。日本語では初回サーフェス失敗と復旧を確認した。別起動で124.5%を復元し、英語の浮動窓の埋め込みpeer診断は `false` だった。48 kHzのCore Audioで再生し、停止後のピークは0だった。[浮動と再生](../../local/juce-retirement-dec01/appkit-native-transport-toolbar-proof.qxeKDb/alternate-float-en2/) · [日本語と初回復旧](../../local/juce-retirement-dec01/appkit-native-transport-toolbar-proof.qxeKDb/alternate-docked-ja1/)

`Queue Study.pro` の浮動窓でTransitionを設定し、Primary選択からHost → Bridge → Secondを再生した。Secondは9,216 tickで自然終了し、有音763,428フレーム、外部コールバックとモニターの欠落・描画期限超過はいずれも0件だった。Projectの試験前後のハッシュは一致した。音響録音・聴取は統合試験に引き継ぐ。[切替とコールバック](../../local/juce-retirement-dec01/appkit-native-transport-toolbar-proof.qxeKDb/segue-float-en2/)

標準ReleaseはCTest全160件、比較構成は全159件が通過した。展開アプリの署名と監査用再リンクの `__TEXT,__text` を照合した。描画専用86オブジェクトのJUCEヘッダー参照は0件で、標準リンクには `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトが残る。候補265件と証拠103件をCT2000X8に保管し、ハッシュと展開アプリの署名を照合した。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-transport-toolbar-signed.XaLvde/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-transport-toolbar-2026-12-05.tsv)
