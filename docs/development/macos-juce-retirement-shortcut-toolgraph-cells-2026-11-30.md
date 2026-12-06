# SettingsのショートカットセルとToolGraphの割当セル

2026-11-30。SettingsのKeyboard Shortcuts表とToolGraphの割当表で、可視行を各1枚のAppKitビューに提示するようにした。Settingsはコマンドとキー割当をSkParagraphで組版し、ToolGraphはOn・Off・Partial、フォーカス枠と選択色をReskiaで直接描く。既存の表から列・スクロール・選択・入力状態を渡し、ToolGraphは既存のセルボタンから割当コマンドとAXを使う。標準ビルドで両表の行・セルを描くJUCEコールバックを空にした。Settingsのカテゴリー一覧、ToolGraphのPChannel Group・Palette一覧、両画面のスクロールバー、入力・AXのJUCEホストは後続に残る。[Settingsの実装](../../apps/desktop/src/appearance/ApplicationSettings.cpp) · [ToolGraphの実装](../../apps/desktop/src/editors/ToolGraphEditor.cpp)

## 候補と素材

先行の展開実行ファイルは `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。両表を含む標準Reskia Releaseの展開arm64は `624e7ec04a23b1b8d364285384acad7782386e6f55aa0f45a6a64b83df95886f`、アドホック署名ZIPは `0065fe974f89871e0f2f8f73cb0a44a300885b00628175f8fdfca7dd0bf96f9a`。固定Reskiaライブラリは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。空の場所へ展開してarm64・`codesign --verify --deep --strict` と全160 CTestの成功を照合した。従来構成のReleaseは全159 CTestに成功した。

| 素材 | SHA-256 |
| --- | --- |
| Settingsを開いた `Start Length Proof.pro` | `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204` |
| ToolGraphを開いた `Container ToolGraph Proof.pro` | `c3ab4336ab582617a6ad50d763f26b8e8841066365ab87a9fc73b78099a6ab8a` |
| Partialを含む `Velocity Order.tgp` | `8b41bee44aead002e683a472bf2f5f1faba1c5fe5c5396ed269757f866849672` |
| 10列を含む `Velocity Order.tgp` | `720e65f8bbedd74942158503b6af002bb36401d1d21ee5183e379f06e4239d6e` |

各試行に別の素材コピーを用意し、AppKit窓・外枠とReskia部品・エディターを有効、`PRODUCER_RESKIA_TRACE=1` とした。Settingsは英語と日本語の2×で設定SHA-256がそれぞれ `c2319aaccc9d7c63aa793d6fabf6a9595acfd611ef8bba5968c4aa06c6b2ec12` と `7e14268088b1bb9fbd8b01e910501baf64ef8f6e2c8cb967db7125bdb094f807`。ToolGraphは英語1280 pt・2×で、設定SHA-256は `b09a52376384f28c20c2f10cdbcb4582974010252eed099961204eafa806c909`。Core Audioの機器列挙が応答しないため、両候補の検証プロセスに `external-audio-diagnostic/no-hardware.dylib` を適用した。通常の機器を用いた再演奏は再試験に残る。[Settings見出しの先行試験](macos-juce-retirement-settings-header-2026-11-30.md) · [ToolGraph割当の先行試験](macos-reskia-toolgraph-integration-2026-11-29.md)

## Settingsの行選択と縦横移動

Projectを開いてCommand＋コンマ → Keyboard Shortcutsへ進み、クリックで2行目、下矢印で3行目を選んだ。縦ホイールで先頭側から12行目付近へ送り、戻した。水平バーの両端でコマンド名とキー欄のクリップを比較し、Generalへの切替と再表示を確認した。日英とも、通常・選択・縦横移動のAX出力が先行候補と一致した。閉じる前後でProjectの全ハッシュが一致した。

764×268画素の通常時のセル領域で、RGB差は英語4,878画素、日本語8,998画素、最大チャンネル差が12を超えたのはそれぞれ3,640画素と7,941画素だった。「新規ファイル...」の濃色画素の幅は先行146画素、字幅調整後147画素、高さは両候補21画素。両言語でクリック領域と青い選択行、横移動時のクリップを確認した。`--snapshot-settings` のAppKitコンテンツPNGは英語が `9a70465a10b38b0e250e20725dcb60ec2aef5956707276bc5864f973b23912e4`、日本語が `cdf7c8ae9fa8b415233401684f3e7b907d86db552a121e19ec4d4b7f11142957`。

`PRODUCER_SETTINGS_ROWS_SURFACE_FAILURE=initial` でAppKitの状態表示を再現し、復旧してから行選択と縦横操作を照合した。通常の実行ログから `Settings shortcut row background` と `Settings shortcut cells` の従来経路を外した。

## ToolGraphの割当と保存

Treeから `Velocity Order.tgp` を開いてOn・Off・Partialの表示とボタンのAX位置を照合した。Velocity Tool 2のPChannel 1–2をPartialからOnへ変更し、Undoで入力TGP、Redoで編集後TGPへの全バイト一致を確認した。右クリックメニューをEscで閉じた後も保存値を照合した。両候補の保存TGPは同一でSHA-256は `79e19381689c9bbe0f849cc3a54ebea4ef0a4f78bbe5ac6fa167de439f6949f1`。別起動で同じToolGraphを開き、Onを復元した。

4セルの472×88画素で、初期・押下・割当直後・Undo後は全画素一致した。`PRODUCER_TOOLGRAPH_ROWS_SURFACE_FAILURE=initial` で面名と `AppKit status` をログで確認し、復旧後に上記の編集・保存と診断PNGを採取した。全窓PNGのSHA-256は `85b9a44c49410837b5079603aa3fc9ef02d020d951c1dc13ab1c67f0f24792d3`。実行ログに `ToolGraph matrix rows` と `ToolGraph assignment cells` の従来経路は出なかった。

10列の素材では水平つまみを右へ動かして10列目を表示し、All PChannelsをOffからOnへ戻してつまみを左へ戻した。10列目の236×44画素で移動直後、Off、On、左に戻した状態のそれぞれが全画素一致した。別起動の保存素材を用いたProjectの0〜3072 tickの範囲書き出しは、両候補で48 kHz・96,000フレーム、非ゼロPCMを含む全バイト一致。WAVのSHA-256は `12ad8f006c36f7022b2f629fa9354696828a592d22ed2a31bb9777617093bf6e`。このWAVは同じProjectの範囲書き出しを照合した結果として記録する。[同じProjectの音声比較条件](macos-juce-retirement-toolgraph-header-2026-11-30.md#配置と診断)

証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。候補と署名は `shortcut-and-toolgraph-rows/`、Settingsは `settings-header-tests/cells-{ref,combined}-{en,ja}/`、`settings-header-tests/cells-combined-failure-en/` と `settings-header-tests/rows-accept.zsh`。ToolGraphは `document-info-tests/{reference,combined}-en-toolgraph-assignment*/`、`document-info-tests/toolgraph-cells-accept.zsh` と `document-info-tests/assignment-wav/comparison.json`。従来構成のCTestは `table-heading-tests/assignment-compat-ctest.log`。

## スクロールバーの比較起点

同じ候補の英語SettingsでKeyboard Shortcutsを開き、縦の下矢印のホバー・押下・長押し・解放、上矢印での逆方向の移動、横の右矢印の押下と左への移動を撮影した。初期画像のSHA-256は `059bbb2b0d44b895f5590cb09eb90d304de73ab73b347d09417ebef8b53da7e4`。`settings-header-tests/scrollbar-shared-baseline-en/` に入力設定と画像・AX、`settings-header-tests/scrollbar-baseline.zsh` に操作を収録した。次はこの表で、矢印、レール、つまみを直接Reskiaに移し、縦横のスクロール位置と表の追従を照合する。続けてToolGraphの表と、縦横両方のバーが出るProject Treeを同じ候補で確認する。
