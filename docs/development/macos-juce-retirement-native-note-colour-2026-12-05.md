# 音符配色のモーダルをAppKitへ移行

2026-12-05。段階6b。標準の音符配色は、OSのタイトルを持つAppKitモーダルが所有する。色見本、彩度・明度の面、色相の目盛りとプレビューはReskia、入力とAXはAppKitを使う。標準の埋め込みJUCE peerを外し、旧 `NoteColourDialog` は比較構成で使う。編集の確定はPropertiesの既存履歴へ渡す。[実装](../../apps/desktop/src/editors/NativeNoteColourWindow_mac.mm) · [Propertiesへの接続](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名済みZIPから展開した実行ファイルは `d7e9f1b121e9d820f2df806255acbe862185b82f049969e7537785496ed1729f`。 `Part Study.pro` で色見本の選択、260→513×372 ptの展開、RGB入力、色相面、スライダー、カスタム色見本、確定と取消し、Undo／Redo、別起動を確認した。英語2×のAXでは `Basic colors:` と `Custom colors:` をそれぞれ(945, 235)と(945, 426) ptの静的テキストとして確認した。両見出しは最初の候補ではAXに現れず、署名し直した候補で追加した。診断PNGとテスト用倍率の2×→1×→2×、日本語の初回描画失敗からの復旧もこの候補で照合した。[英語の操作と別起動](../../local/juce-retirement-dec01/appkit-native-note-colour-proof.h2kiat/final-rgb-en2-colour-direct/) · [日本語と初回復旧](../../local/juce-retirement-dec01/appkit-native-note-colour-proof.h2kiat/final-rgb-ja-colour-direct/)

| 編集 | 先行と全バイト一致した保存SGPのSHA-256 |
| --- | --- |
| RGB `247B5A` | `2747f26e279e504e90d49ccd8ddc6874eced9f2920cf97f4c88f275b6a90a016` |
| 色相面 `52CD6A` | `e456ecf9fd6b5488ba666dabdfeaa984c0485739e98bce85af3cb02743cd3dfe` |
| スライダー | `ef1e4cf6943022eb0e589225e48370a001692e0d64a90805c752e2bbce4a3ad4` |

RGB試行では取消し直後のProjectが入力と全バイト一致し、別プロセスで確定色を復元した。標準ReleaseのCTest全160件と比較構成全159件が通過した。再リンク監査は最小化欄と共通の候補で実施した。候補265件と証拠464件をCT2000X8へ保管し、ハッシュと展開アプリの署名を照合した。[色相面](../../local/juce-retirement-dec01/appkit-native-note-colour-proof.h2kiat/final-hue-en-colour-direct/) · [スライダー](../../local/juce-retirement-dec01/appkit-native-note-colour-proof.h2kiat/final-slider-en-colour-direct/) · [最小化欄と監査](macos-juce-retirement-native-minimised-strip-2026-12-05.md) · [外部保管台帳](../../local/external-storage/juce-retirement-native-note-colour-verified-2026-12-05.tsv)
