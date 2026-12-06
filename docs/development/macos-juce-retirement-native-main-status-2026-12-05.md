# 主窓のステータス欄をAppKitへ直接配置

2026-12-05。段階6b。主窓下端のメッセージ、Note／Curve、Elapsed、Offset、BandのPan／Volを一つのReskia面に配置した。文字、ツールチップとAX値をAppKitへ接続し、各欄を支えていたJUCEコンポーネントを標準Releaseから外した。[主窓ステータス欄](../../apps/desktop/src/appearance/NativeMainStatus_mac.mm) · [主窓の配置と再生表示](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `a7d99018d7ee4756852896cbcea8a9aece068af46c10a9a042aeb698528403c9` |
| 署名済みZIP | `713f14e425b967f1f27df1313d2adaee5dd5ab16011abb55afc2979d6ac0baf2` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

`Windows Focus Baseline.pro` の `EditPosition.sgp` で、停止時の3欄と、音符選択で表示されるNote欄を照合した。英語1280 pt・2×ではAX文字列と座標が先行候補と一致した。日本語900 pt・1×では初回のサーフェス失敗から復旧し、経過時間・先頭からの位置と音符選択を確認した。英語ではステータスバーを非表示で起動した場合に欄が出ないことも確認した。[先行との比較](../../local/juce-retirement-dec01/appkit-native-main-status-proof.zYDqP2/before-timeline-en2/) · [英語](../../local/juce-retirement-dec01/appkit-native-main-status-proof.zYDqP2/signed-timeline-en2/) · [日本語と初回復旧](../../local/juce-retirement-dec01/appkit-native-main-status-proof.zYDqP2/signed-timeline-ja1/) · [非表示](../../local/juce-retirement-dec01/appkit-native-main-status-proof.zYDqP2/signed-hidden-en2/)

`BandProject.pro` では `Stereo.wvp` のフォーマット欄と `Standalone Band.bnp` のPan／Volを照合した。英語のSegmentでは48 kHzで再生し、即時停止後のピーク0、外部コールバック・モニターの欠落と描画期限超過0件を確認した。各試行で入力Projectのハッシュは一致した。音響録音・聴取は統合試験に引き継ぐ。[WaveとBand](../../local/juce-retirement-dec01/appkit-native-main-status-proof.zYDqP2/signed-documents-en2/) · [再生と停止](../../local/juce-retirement-dec01/appkit-native-main-status-proof.zYDqP2/signed-timeline-en2/)

標準ReleaseのCTest全160件と比較構成全159件が通過した。展開アプリの署名と監査用再リンクの `__TEXT,__text` を照合した。描画専用89オブジェクトのJUCEヘッダー参照は0件で、標準リンクには `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトが残る。候補265件と証拠113件をCT2000X8に保管し、ハッシュと展開アプリの署名を照合した。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-main-status-fixed-signed.Julzxr/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-main-status-2026-12-05.tsv)
