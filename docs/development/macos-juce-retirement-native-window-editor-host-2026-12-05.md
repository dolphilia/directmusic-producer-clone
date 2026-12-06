# 主窓のpeerを外し、共有方式の編集入力を分離

2026-12-05、段階6b。標準構成の主窓ではAppKitがタイトル、寸法変更、フォーカスを扱う。共有方式では作業領域の編集入力にJUCEのホストを置く。独立方式では主窓の起動時に編集方式を確定し、各子文書のJUCE入力peerだけを使う。AppKitのウィンドウと既存の編集入力から、F1、Command＋E、Control＋Tabを主窓のコマンドにつなぐ。[主窓](../../apps/desktop/src/Main.cpp) · [AppKitのキー入力](../../apps/desktop/src/appearance/NativeAppKitWindow_mac.mm) · [作業領域](../../apps/desktop/src/appearance/Workspace.cpp)

初回候補 `3bf1353d…` では独立方式でも共有ホストを先に生成し、ツールバーのドラッグ像が主窓のpeerを参照していた。方式を選ぶ時点を起動前に移し、ツールバーとTreeのドラッグ像をAppKitの座標と画像に接続した。New File、初回のSegment Length、StylePlayer、プラグイン割当と各エディターには主窓のコンテンツビューを渡す。[初回候補の操作記録](../../local/juce-retirement-dec01/appkit-native-window-editor-host-proof.FsT3rB/)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `8bd13512b8ea9a05f52d5e387cc68cb0320a8d99a1efaab079cdc101506df947` |
| 署名済みZIP | `ac34244ba67c61a11e16f898bd2b6d99126d8d8bb8c192c64a082f24e03a6dcd` |

英語2×の両方式で主窓にpeerがないことを診断値から確認した。共有方式だけに編集入力用の共有peerがある。2文書の移動・リサイズ・最小化・復元・閉鎖、Control＋Tab、空の作業領域からのCommand＋E、F1のHelpと復帰を照合した。通常の再生とStopでは48 kHzで外部callback欠落と期限超過が各0件だった。日本語1×では主窓のリサイズ、全画面、別起動を照合した。[主窓・2文書とHelp](../../local/juce-retirement-dec01/appkit-native-window-editor-host-owners-proof.5y4oCN/)

共有方式のStandard、独立方式のTransportとProject Treeでドラッグ像、Esc、浮動を確認した。StandardとTransportは再ドックと別起動も照合した。Sequenceのピッチ用スクロールバーは両方式で上下ボタンとつまみが見え、AX値は57→58→57、つまみのドラッグ後は87.495。Muteも0→1→0で復元した。標準160件・比較159件のCTestが通過した。[スクロールバーの画素](../../local/juce-retirement-dec01/appkit-native-window-editor-host-owners-proof.5y4oCN/rail-pixels.txt) · [署名済み候補とCTest](../../local/juce-retirement-dec01/appkit-native-window-editor-host-owners-signed.FyByiV/)

独立方式で新規SegmentのLengthを1小節増やしてSequenceトラックを追加し、StylePlayerから生成、保存、別起動を確認した。VST3では独立方式でParameter Probeを0.65→0.50、共有方式でRouting ProbeのBypassを1→0に変更し、フォーカス復帰、保存と別起動、48 kHzの再生・停止を照合した。両方の範囲WAVは先行と全バイト一致した。テスト用プラグイン2個は検証後にユーザー用VST3フォルダから回収した。[新規Segment](../../local/juce-retirement-dec01/appkit-native-window-editor-host-owners-proof.5y4oCN/new-segment-retry-independent-en2/) · [StylePlayer](../../local/juce-retirement-dec01/appkit-native-window-editor-host-owners-proof.5y4oCN/style-compose-independent-en2/) · [Parameter Probe](../../local/juce-retirement-dec01/appkit-native-window-editor-host-owners-proof.5y4oCN/plugin-parameter-installed-independent-en2/) · [Routing Probe](../../local/juce-retirement-dec01/appkit-native-window-editor-host-owners-proof.5y4oCN/plugin-bypass-installed-shared-en2/)

再リンクした実行コードは署名済み展開候補と一致した。描画専用140オブジェクトのJUCEヘッダー参照と、製品側73オブジェクトの描画・文字・画像APIへの直接参照は各0件。製品リンクに `juce_graphics` の18入力と `juce_gui_basics` の5入力が残る。[リンク監査](../../local/juce-retirement-dec01/appkit-native-window-editor-host-owners-signed.FyByiV/linkage/)

候補267件と検証資料874件のSHA-256と、展開済みバンドルの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-native-window-editor-host-2026-12-05.tsv)
