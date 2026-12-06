# SequenceのCurve(s)本文とController欄をAppKitに直接配置

浮動Propertiesで、Sequence Curve(s)の時刻・長さ・値の14欄、Type、上下・左右反転、開始値の取得元、PChannel、Controller、CC NumberとRPN／NRPNのパラメーターをAppKitに直接載せた。Patternと時刻・値の本文を共有し、Sequence単一選択では端点に入力した数字を既存の編集処理へ即時反映する。旧CurvePanelの本文は比較構成へ移した。[Curve(s)本文](../../apps/desktop/src/editors/NativeCurveProperties_mac.mm)

- `Controller Proof.pro` のPitch Bendで、入力中のStart Value 0→250、Return、Reset Valueの入力取消しと321→322のスピン、Undo／Redoと別起動を照合した。英語2×、日本語1×、2×→1×→2×で数値入力と診断PNGを確認し、初回・倍率変更時の描画失敗から復旧した。監視出力で浮動窓の埋め込みpeerが0件になった。[日英・一覧・復旧](../../local/juce-retirement-dec01/appkit-native-sequence-curve-proof.g07oVs/)
- 開始値をFrom Currentに、PChannelを1→2に設定し、Pitch Bend→CC 11→RPN 2:17を確定した。数値と選択メニュー、Undo／Redo、保存と別起動を日英で確認した。先行 `675b25ac…` と全バイト一致する保存SGPのSHA-256は数値・Resetのケースが `984ebf35450baa2cd0dc8a8cc4063e913905bba1e78053ebbbfdc0b060e10cc2`、Controllerのケースが `40b6995c100a8d94120f46d15e29ebe6f72b01500d7bb79e719886dff486a7cf`。独立検査で `seqt` 内の `curl` の値とフラグを読んだ。[独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-sequence-curve-proof.g07oVs/sequence-curve-accepted-riff.json)
- 英語2×でタブ34,560画素と、開始値の取得元・PChannel・Controllerの欄を含む各35,109画素が先行と一致した。数値部186,480画素中282画素、Controllerと余白の比較範囲222,900画素中26画素に差があった。PChannelのAX枠は各辺1 pt内側で、比較した名称、値、有効状態とその他の欄の座標は一致した。[画素比較](../../local/juce-retirement-dec01/appkit-native-sequence-curve-proof.g07oVs/sequence-curve-accepted-pixels.txt) · [AX差分](../../local/juce-retirement-dec01/appkit-native-sequence-curve-proof.g07oVs/sequence-curve-accepted-ax.diff)
- 0〜6,144 tickの範囲WAVはステレオ48 kHz、192,000フレームで先行と全バイト一致した。SHA-256は `dd29bd38f602b5583206ab7eeda655a87b6f4ce9f76bedd14c490c08dc259892`。別プロセスの48 kHz Core Audio callbackで初回17,550非ゼロフレームと再演奏、2回のStop後のピーク0を記録した。音響録音・聴取と物理ディスプレイ間の移動は統合試験へ引き継ぐ。[範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-native-sequence-curve-proof.g07oVs/audio/accepted/)
- 同じ署名候補でPatternのType一覧、Esc、両反転、Undo／Redo、Reset・Variations、別起動を再試験した。保存SGPはPatternの受入候補と一致した。[Patternの回帰](../../local/juce-retirement-dec01/appkit-native-sequence-curve-proof.g07oVs/pattern-curve-accepted-regression-en2/)

署名・展開したarm64実行ファイルのSHA-256は `9dba34649a8c0e9b928a45eb100a294d937c27a81e6dd4257c59beb11dcc8ba9`、ZIPは `6a0dd1a19c51a8c95313b9e8a0133f2c26b49719599833b4891e2d5c3cfc67c4`。標準160件と比較159件のCTestが通過した。標準の描画専用127オブジェクトのJUCEヘッダー依存は0件。製品全体のリンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[リンク監査](../../local/juce-retirement-dec01/appkit-native-sequence-curve-appearance-signed.8KHukO/linkage/)

CT2000X8上で候補265ファイルと資料497ファイルを照合し、展開アプリの署名を再検証した。[保管台帳](../../local/external-storage/juce-retirement-native-sequence-curve-2026-12-05.tsv)
