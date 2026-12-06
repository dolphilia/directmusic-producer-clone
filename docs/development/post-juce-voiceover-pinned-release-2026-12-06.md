# Project TreeのVoiceOverと確定コミットによる標準Release

2026年12月6日。macOS 15.8.3（24H241、arm64）、CMake 4.5.1。Producerの基点 `c51de81a4cf996d872fc3115bc3b7c44b9949aab` に作業ツリーの差分を適用した。確定コミットを自動展開する新規の `macos-release` でビルドし、署名してZIPから展開した。実行ファイルSHA-256は `25cda06bcb11ed505d1974e6dd3b90dfbff57a666ec042caaf918cc3c00b9430`、ZIPのSHA-256は `9441dd0faf19ea6d17989d6f0c461edbbf4954ee9e96945aadd6dfcf936d8e55`。 [候補と検証資料](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-voiceover-pinned-release.GxUCrKW2/>)

## Project Treeの行メニュー

`Windows Focus Baseline.pro` と7件のSegmentで英語1280 ptのドックを2×、日本語900 ptの主窓から分離した浮動Treeを1×で試した。VoiceOverの音声言語は日本語。ハイライトやコマンドの実行可否に使う値を保持し、VoiceOverが有効なときは無効なコマンドにもカーソルを移せるようにした。並べ替えのチェックは `AXMenuItemMarkChar` で公開する。 [メニューの実装](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm) · [試験素材と従来の比較](post-juce-retained-project-menu-2026-12-06.md)

| 試験 | 英語ドック | 日本語浮動 |
| --- | --- | --- |
| ポインターと `VO+下矢印` で無効項目へ移動 | `Paste、淡色表示` | `ペースト、淡色表示` |
| `VO+右矢印` で子を開く | `✓、by Filename` | `✓、ファイル名順` |
| `VO+下矢印` で別の並べ替えへ移動 | `by File Size` | `ファイルサイズ順` |

表の文言はmacOSのVoiceOver字幕で確認した。無効項目に `VO+Space` を送ってもメニューが残った。ファイルサイズ順に `VO+Space` を送るとメニューが閉じ、Projectの項目は同じ7件のまま順序が変わった。外部AXクライアントから、無効項目の `AXEnabled=0`、選択中の並べ替えの `AXMenuItemMarkChar=✓`、未選択項目のマークなしを照合した。 [字幕・AXログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-voiceover-pinned-release.GxUCrKW2/voiceover/>)

両方の表示でEscの後にShift＋F10で行メニューを開き直した。親子を開いたままmacOSのFileメニューを開くと、Treeの2枚のポップアップが閉じた。FileメニューをEscで閉じた後はTreeへキーフォーカスが戻り、Shift＋F10で行メニューを開き、Escで閉じた。試験後にVoiceOverを無効へ戻し、画面を元の2×に戻した。 [macOSメニューと復帰のログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-voiceover-pinned-release.GxUCrKW2/voiceover/>)

## 固定ソースとバイナリ

標準構成では、隣接Gitリポジトリの確定コミットから必要なソースだけをビルド先の `deps/sources/` に展開する。製品、独立接続、保持型UIデモが展開した全6ライブラリのファイルは、前回の固定コミット版で使ったソースと一致した。保管済みGit bundleから2件の確定ブランチを空のリポジトリへ復元し、別配置を指定して構成した。リポジトリが欠ける構成では名前、コミット、探索先が診断に出ることを確認した。展開済みソースを明示した構成では、その指定が使われた。Debugの標準構成とリポジトリが存在しないパスを渡したcore-only構成も確認した。 [確定コミット](../plans/macos-post-juce-integration-plan.md#7-自作cライブラリの統合作業) · [前回のソース保管](post-juce-integration-release-2026-12-06.md#バイナリ監査とソース)

製品160件、独立接続8件、保持型UIデモ6件のCTestが通過した。署名は展開後に深さ優先の厳密検証を通過した。Ninjaの233翻訳単位、リンク入力とマップ、シンボル、同梱Mach-O 2本のJUCE GUI依存は0件だった。製品の自作5ライブラリは静的リンクだった。CMakeに展開済みソースを指定したVoiceOver修正候補と、この標準構成の実行コード領域のSHA-256は `44712e98a66d034facd3579ff7f2310c5eecd055a324dd64c95d57b4b0f78170` で一致した。 [試験結果と監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-voiceover-pinned-release.GxUCrKW2/>)

## 実機の追試

今回もMacBook Proは蓋が閉じた状態で、有効画面は外部1台、音声入力は内蔵のみ、CoreMIDIの送信先と受信元はともに0件だった。異なる倍率の物理画面間での移動、スピーカー出力の音響録音と聴取、物理MIDI送受信は機器を接続した状態で追試する。 [機器条件](macos-juce-retirement-integration-hardware-2026-12-04.md)
