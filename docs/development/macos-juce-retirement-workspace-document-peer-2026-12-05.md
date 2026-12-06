# 独立子文書の外枠をAppKitへ移行

2026-12-05。段階6b。独立ビューで表示する子文書の外枠をAppKitのビューに置き、編集コンポーネントをその範囲に直接載せた。外枠のJUCE peerを外し、編集本体の入力とアクセシビリティを受けるpeerは引き継いだ。外枠の移動・リサイズ、最小化・復元・最大化、前後関係はWorkspaceが管理する。既定の共有方式では子文書を引き続きJUCEコンポーネント階層に配置する。[AppKitの外枠](../../apps/desktop/src/appearance/AppKitDocumentHost_mac.mm) · [Workspaceの配置と入力](../../apps/desktop/src/appearance/Workspace.cpp)

署名ZIPは `4a5d998ff74407abeebb963d9fa9b5099530af461af240d92dc92031c1a71550`。新規展開したarm64実行ファイルは `a819de098d1bff1d69a56eb21bd4b5d94fa6428e512329a928da5b6181323d60`。標準ReleaseのCTest全160件、比較構成全159件を確認した。再リンクの `__TEXT,__text` は展開済み候補と一致した。描画専用108オブジェクトのJUCEヘッダー参照は0件。標準には `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-workspace-document-peer-signed.AXxnXI/)

`Windows Focus Baseline.pro` のDenseStripsとVelocityを同時に開いた。英語2×の独立方式と既定の共有方式で、移動、枠のドラッグによるリサイズ、最小化と復元、最大化と復元、ボタンとCommand＋Wでの閉鎖、WindowのClose Allを確認した。48 kHz再生中にズームし、停止後のピークと、経路、コールバック、期限超過の欠落は各0件だった。独立方式で英語の枠の初回復旧と、日本語1×の倍率変更失敗・直前フレームの保持・再表示を確認した。各試行で入力素材は変化しなかった。[独立方式](../../local/juce-retirement-dec01/appkit-workspace-document-peer-proof.WYuXkY/candidate-separate-en2/) · [共有方式](../../local/juce-retirement-dec01/appkit-workspace-document-peer-proof.WYuXkY/candidate-shared-en2/) · [初回の復旧](../../local/juce-retirement-dec01/appkit-workspace-document-peer-proof.WYuXkY/candidate-separate-initial-en2/) · [日本語と倍率変更](../../local/juce-retirement-dec01/appkit-workspace-document-peer-proof.WYuXkY/candidate-separate-ja1/)

先行と同じ位置にあるピッチとMuteのスクロールバーでは、候補で上下の矢印が見える。実際のクリックでは両候補でピッチ57→58→57、Mute 0→1→0になり、AX矩形は一致した。再生中のズームで観測した横スクロール値は先行203、候補197だった。ボタンとスクロールバーのAX位置・寸法は同じだった。[先行のピッチとMute](../../local/juce-retirement-dec01/appkit-workspace-document-peer-proof.WYuXkY/reference-rails-en2/) · [候補のピッチとMute](../../local/juce-retirement-dec01/appkit-workspace-document-peer-proof.WYuXkY/candidate-rails-en2/) · [先行の2文書と再生](../../local/juce-retirement-dec01/appkit-workspace-document-peer-proof.WYuXkY/reference-separate-en2/)

## 独立方式の横・縦Timeline

EV2785の2×で `Vertical Integration.pro` を開き、ビルド停止中に先行と候補を各方向2回、計8回測った。各試行でスクロール24回とズーム14回が画面に反映し、48 kHz再生は24,576 tickで自然終了した。経路欠落、外部コールバック欠落と期限超過は各0件だった。[操作・画面反映・音声の集計](../../local/juce-retirement-dec01/appkit-workspace-document-peer-proof.WYuXkY/timing/comparison.json)

| 入力から画面反映までのp95 | 先行の2試行（ms） | 移行候補の2試行（ms） |
| --- | --- | --- |
| 横スクロール | 47.278〜55.639 | 51.983〜52.549 |
| 横ズーム | 55.113〜59.721 | 62.725〜66.294 |
| 縦スクロール | 44.288〜46.446 | 46.186〜51.495 |
| 縦ズーム | 44.614〜52.387 | 62.713〜66.410 |

候補のズームで、描画開始から提示までのp95は横6.557〜6.873 ms、縦7.176〜7.670 msだった。縦ズームの提示から画面反映までのp95は22.009〜22.337 msから34.728〜38.413 msへ伸びた。AppKitの表示更新と合成を追い、共有・独立の両方式を統合候補で再計測する。[描画と提示の区間](../../local/juce-retirement-dec01/appkit-workspace-document-peer-proof.WYuXkY/timing/display-stages.json) · [AppKitの入力受信](../../local/juce-retirement-dec01/appkit-workspace-document-peer-proof.WYuXkY/timing/event-receive.json) · [外部保管台帳](../../local/external-storage/juce-retirement-workspace-document-peer-2026-12-05.tsv)
