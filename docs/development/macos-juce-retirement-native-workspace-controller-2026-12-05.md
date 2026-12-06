# 作業領域の配置と編集入力を分離する

2026-12-05、段階6b。標準版の `Workspace` を文書の配置・選択・重ね順を管理するC++クラスに変更した。独立方式ではAppKitの作業領域から各文書へ配置し、共有方式では既存の入力コンポーネントに作業領域の寸法と文書を渡す。重なった文書のクリップ、影、枠のクリック、最小化された文書の復元は両方式の既存の順序に従う。比較構成では `MultiDocumentPanel` と旧ドロップ経路を使う。[作業領域の実装](../../apps/desktop/src/appearance/Workspace.cpp) · [編集面のクリップ](../../apps/desktop/src/appearance/NativeEditorCanvas.h)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `cd38ad20c2356089eea6eddaff59cb94ffaa8a3ac61a79f749150d9391e1fb5d` |
| 署名済みZIP | `9a018ecd8b7229c34bffe43af14d71015366692832c3bbd38b73aaa4c4382323` |
| 監査用再リンクと署名済み実行ファイルの `__TEXT,__text` | `d0ffcc740b74739eb5c4bcb9995854e43227faa1a586b5c58f9e5e990fcc9d8e` |

英語2×の共有・独立方式で2文書の移動とリサイズ、Control＋Tab、最小化・復元、キャプションとCommand＋Wでの閉鎖、Command＋Eを照合した。Sequenceの上下ボタンは57→58→57、つまみは57→87.495、Muteの上下ボタンは0→1→0となった。48 kHz再生中のズーム、外部callback欠落・期限超過・ルーティング欠落が各0件、停止後ピーク0を確認した。日本語1×の主窓で全画面・最小化・別起動の位置を照合した。[両方式の操作、音声、スクロールバー](../../local/juce-retirement-dec01/appkit-native-workspace-controller-proof.E4jJo5/)

英語のScript Routine Propertiesは浮動窓を移動・リサイズし、Escと閉鎖後のフォーカス、1×／2×の背景の失敗・復旧、別起動の位置を照合した。日本語1×でWave項目の時刻の取消しと適用を確認した。標準ReleaseのCTest全160件、比較構成の全159件が通過した。[Propertiesの位置と復元](../../local/juce-retirement-dec01/appkit-native-workspace-controller-proof.E4jJo5/properties-en2/geometry.json) · [候補とCTest](../../local/juce-retirement-dec01/appkit-native-workspace-controller-signed.20fJNC/)

`Layer Study.pro` のイベントのない `Layer Host.sgp` にTreeの `Chime.wvp` を配置した。両方式と先行候補 `6d95a0f6…` の各回でUndo、Redo、保存、別起動を照合した。4件の復元SGPはすべて `276fd13be5917a026b0862cbee00019e77296d3c35ec06fc3504737218a660de`。有効時刻を外れた先行操作では、対象候補と先行版の双方で保存内容が変わらなかった。[配置後の保存SGP](../../local/juce-retirement-dec01/appkit-native-workspace-controller-proof.E4jJo5/wave-placement.sha256)

描画ライブラリ140オブジェクトのJUCEヘッダー依存と、製品側73オブジェクトの旧GUI描画への監査対象の直接参照は0件。共有では作業領域の入力コンポーネント、独立では各文書の編集用peerが残り、`juce_graphics` 18、`juce_gui_basics` 5オブジェクトがリンクされる。候補と操作・リンク監査の記録をCT2000X8へ保管し、ファイルのSHA-256と展開アプリの署名を照合した。[リンク監査](../../local/juce-retirement-dec01/appkit-native-workspace-controller-signed.20fJNC/linkage/) · [アーカイブ台帳](../../local/external-storage/juce-retirement-native-workspace-controller-2026-12-05.tsv)
