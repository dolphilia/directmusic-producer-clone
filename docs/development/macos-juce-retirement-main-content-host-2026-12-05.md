# 主窓の外枠からJUCEコンポーネントを外す

2026-12-05。段階6b。標準Releaseでは主窓用のJUCE `Window` コンポーネントを外し、`Main` を既存のAppKit窓に直接載せた。主窓のタイトル、F1、起動時の配置、設定保存と閉鎖を `Main` で処理する。編集中のコントロールやWorkspaceを仲介する主窓の共有peerは引き続き使う。[主窓の実装](../../apps/desktop/src/Main.cpp)

受入候補のZIPは `6ca1262fc834a5a2baaef2806c69317be97425cee22567a39211bfd9ecebc51a`。新規展開したarm64実行ファイルは `bec2ad31b7b5815e745e337978e0249c337900a8f5a79a1878cfdaa9beb28395`。標準ReleaseのCTest全160件、比較構成全159件を確認した。再リンクの `__TEXT,__text` は展開済み候補と一致し、専用描画104オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-main-content-host-signed.6B7Cei/)

`Windows Focus Baseline.pro` を英語2×と日本語1×で開いた。主窓の移動、リサイズ、最小化と復帰、全画面の切替、Openの取消し、F1で開いたHelpを閉じた後のフォーカスを照合した。英語2×では先行 `be41d4d2…` と同じく、62 pt右・25 pt下へ移動した後に1,020×680 ptへ変更し、通常と全画面から終了した場合の別起動で同じ通常位置・寸法に戻った。全画面の別起動直後には両候補でAXのグループにフォーカスが戻った。プロジェクト入力のバイトは各試行で一致した。[英語と全画面の別起動](../../local/juce-retirement-dec01/appkit-main-content-host-proof.bRpHY9/signed-main-activation-en2/) · [英語の先行比較](../../local/juce-retirement-dec01/appkit-main-content-host-proof.bRpHY9/reference-main-activation-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-main-content-host-proof.bRpHY9/signed-main-activation-ja1/)

Workspaceで2文書を開き、子窓の移動、最小化・最大化と復帰、WindowメニューのClose All、空の作業領域と診断PNGを照合した。48 kHzのCore Audioで再生しながらズームし、停止後にピーク0を確認した。再生から停止までの経路欠落、外部コールバック欠落、締切超過は各0件だった。[子文書と48 kHz再生](../../local/juce-retirement-dec01/appkit-main-content-host-proof.bRpHY9/signed-workspace-menu-en2/)

## 横・縦Timelineの再計時

EV2785を2×に設定し、`Vertical Integration.pro` を使って先行と移行候補の各方向2試行、計8試行を比較した。各試行でスクロール24回とズーム14回が画面に反映され、入力素材のハッシュは操作後に一致した。各試行で48 kHz再生は24,576 tickで自然終了し、経路欠落、外部コールバック欠落、締切超過は0件だった。[操作・画面反映・音声の集計](../../local/juce-retirement-dec01/appkit-main-content-host-proof.bRpHY9/timing/comparison.json)

| 入力から画面反映までのp95 | 先行の2試行（ms） | 移行候補の2試行（ms） |
| --- | --- | --- |
| 横スクロール | 48.285〜59.938 | 49.889〜57.839 |
| 横ズーム | 53.686〜59.273 | 62.882〜63.360 |
| 縦スクロール | 44.183〜44.652 | 44.766〜45.763 |
| 縦ズーム | 39.864〜51.508 | 51.421〜53.568 |

移行候補のズームで、描画開始から提示までのp95は横6.365〜6.655 ms、縦7.106〜7.315 msだった。画面反映までのズームの差は統合候補で再試験する。[描画と提示の区間](../../local/juce-retirement-dec01/appkit-main-content-host-proof.bRpHY9/timing/display-stages.json) · [AppKitでの入力受信](../../local/juce-retirement-dec01/appkit-main-content-host-proof.bRpHY9/timing/event-receive.json) · [外部保管台帳](../../local/external-storage/juce-retirement-main-content-host-2026-12-05.tsv)
