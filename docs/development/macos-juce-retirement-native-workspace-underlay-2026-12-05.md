# 作業領域の背景と子文書の背面をAppKit主窓へ配置

2026-12-05。段階6b。AppKit主窓では窓の背景と編集ホストの間に作業領域用のビューを置く。子文書の背面と、空いている領域・重なる文書に落ちる影のReskia面をこのビューに載せる。作業領域の面、外枠、最小化帯の配置はAppKit主窓を基準にする。共有・独立子文書の編集本体は既存のJUCEコンポーネントと入力ホストを使う。同じ候補では、主窓の状態、全画面、診断PNGとシート・警告の親をAppKit主窓から取得する。[AppKitの背景層](../../apps/desktop/src/appearance/NativeAppKitWindow_mac.mm) · [作業領域の提示](../../apps/desktop/src/appearance/Workspace.cpp) · [主窓の状態と子窓](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `6cffc0dbd2cbe7b90b6d426a6b20c4304ed7d1be1696cd3626dd4461408fb04d` |
| 署名済みZIP | `bebcf61dbd295f42a981f237102ec2a3bb33bb5318d1d37d8ca062567389c4af` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

最初の候補 `8253b30e…` では、共有方式で2文書を重ねたとき背景色が影を覆った。`DenseStrips` を移動・リサイズした画面では、作業領域3,064,416画素のうち各39,132画素に差があり、最大チャンネル差は32だった。修正候補では影の面を文書の背景色より上に置き、同じ画面の差は各1,833画素、最大チャンネル差3になった。[初回候補の差分](../../local/juce-retirement-dec01/appkit-native-workspace-underlay-proof.VASoLn/shadow-diff.txt) · [修正後の検証](../../local/juce-retirement-dec01/appkit-native-workspace-shadow-order-proof.ar01xe/)

英語2×の共有・独立で、移動、リサイズ、重ね順、最小化と復元、閉鎖と空表示を比較した。画面の最大チャンネル差は両方式とも3で、診断PNGでは各3,064,416画素がすべて一致した。48 kHzの再生中にズームし、停止後ピーク0、外部コールバック欠落・期限超過各0件を確認した。英語で背景の初回描画失敗からの復旧、日本語1×で倍率往復中の前フレーム保持と復旧後の操作を照合した。音高とMuteのスクロールは、初回試行で音高が一段多く動いた。試験を繰り返し、両方が元の座標と値へ戻ることを確認した。[画素の比較](../../local/juce-retirement-dec01/appkit-native-workspace-shadow-order-proof.ar01xe/workspace-pixels.txt) · [日本語の復旧](../../local/juce-retirement-dec01/appkit-native-workspace-shadow-order-proof.ar01xe/candidate-resize-ja1/) · [音高とMuteの再試験](../../local/juce-retirement-dec01/appkit-native-workspace-shadow-order-proof.ar01xe/candidate-shared-rails-en2-retry/workspace-rails.json)

英語2×と日本語1×で主窓の移動、寸法変更、全画面と元のサイズへの復帰、最小化、Openの取消し、別起動を確認した。英語では全画面のまま終了してから再度開き、元の寸法へ復帰した。HelpはF1で開いて文書に戻り、DLS Designerの警告を閉じた。新規Projectから作った文書を閉じる確認ではEsc、閉じるボタン、Command＋W、破棄を照合した。別の検証ではTreeから `DenseStrips` と `Velocity` を変更し、Yes Allで2つのSGPを保存して別起動で両方の名前を確認した。[英語](../../local/juce-retirement-dec01/appkit-native-main-window-owners-proof.Ds9E8o/candidate-main-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-native-main-window-owners-proof.Ds9E8o/candidate-main-ja1/) · [Help](../../local/juce-retirement-dec01/appkit-native-main-window-owners-proof.Ds9E8o/candidate-help-en2/) · [複数の保存](../../local/juce-retirement-dec01/appkit-native-main-window-owners-proof.Ds9E8o/batch-tree-edit/) · [別起動](../../local/juce-retirement-dec01/appkit-native-main-window-owners-proof.Ds9E8o/batch-tree-reopened/)

標準Releaseは全160件、比較構成は全159件のCTestが通過した。再リンクした実行コードを署名展開候補と照合し、描画専用140オブジェクトのJUCEヘッダー参照とアプリ側73オブジェクトのJUCE描画・組版・画像への直接参照を各0件と確認した。製品には `juce_graphics` 18入力と `juce_gui_basics` 5入力が静的リンクされる。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-native-workspace-shadow-order-signed.Q4b5Pd/)

候補267件、作業領域の資料368件、主窓の資料317件をCT2000X8へ保管し、ハッシュと展開バンドルの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-workspace-underlay-2026-12-05.tsv)
