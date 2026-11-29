# Windows 98 SE版 DirectMusic Producerの画面採取結果

2026-11-29 JST。UTMのWindows 98 SE - Producer Trialで、DirectMusic Producer 5.3.0.900を使ってW98-00〜22と追加3ケースを実施した。合計26ケースで、全景1,084図と詳細102図を収録した。通常の採取条件は800×600 px・16ビット・96 DPI。構築時点の既存4図にはUTM側の親画像があり、その来歴と切り出し位置を記録した。[採取計画とケース別記録](../plans/windows-98-producer-screenshot-plan.md#6-採取の進捗と再開点) · [統合図索引](../../local/evidence/win98-producer-screenshots/figure-index-all.jsonl) · [監査結果](../../local/evidence/win98-producer-screenshots/capture-audit.json)

## macOS C++版との比較に使う記録

| 比較対象 | Win98で観測した操作と状態 | 参照 |
| --- | --- | --- |
| メニューとツールバー | Viewのチェックとバーの実表示が連動。浮動候補と固定候補の枠、上辺／下辺へ解放した後の段、浮動窓を閉じて再表示したときの位置を採取した。 | [W98-01 メニュー](windows-98-producer-w98-01-2026-11-29.md) · [W98-02 ツールバー](windows-98-producer-w98-02-2026-11-29.md) |
| Project Treeと文書 | Treeの幅をドラッグ中は点描線で示し、解放後にTimelineの開始位置も変わる。左右固定と浮動を採取した。別文書のTree選択でPropertiesとTransportが切り替わっても前面の編集窓は維持された。 | [W98-03 Tree](windows-98-producer-w98-03-2026-11-29.md) · [W98-22 2文書](windows-98-producer-w98-22-2026-11-29.md) |
| 共通部品と編集 | Tab・コンボ・リスト・スピンの通常、押下、無効、フォーカスを収録した。StyleとTriggerのドラッグではEscで位置を保持し、PatternノートではEsc後に残った移動をUndoで戻した。 | [W98-06 共通部品](windows-98-producer-w98-06-2026-11-29.md) · [W98-22-T 移動](windows-98-producer-w98-22-t-2026-11-29.md) |
| 保存と参照復旧 | 読み取り専用CDへのSave Asでは拒否メッセージが出て入力へ戻り、別名で保存できた。外部Styleを欠いた状態で開いた後、ファイル名を戻してもStylesは空欄で、候補を明示再指定して保存すると再読込で復元した。 | [W98-22 保存と復旧](windows-98-producer-w98-22-2026-11-29.md) |
| ToolGraphと補助アプリ | 試験Tool 2種を一時登録し、原版のPalette、列順、青色のPChannel割当、保存と復元を照合した。HelpのF1、Farm Demo、配布版StylePlayerも同じVMで起動・採取した。 | [W98-17-T ToolGraph](windows-98-producer-w98-17-t-2026-11-29.md) · [W98-21 HelpとFarm](windows-98-producer-w98-21-2026-11-29.md) · [W98-21-S StylePlayer](windows-98-producer-w98-21-s-2026-11-29.md) |

## 保管と確認範囲

- ケースごとの原図・詳細・保存物・メタデータを含む2,626ファイルを、作業側とCT2000X8の保管側でサイズとSHA-256照合した。索引1,186件は図ID、画素寸法、撮影時刻と表示条件、入力、操作、比較箇所を持つ。詳細102図は、親画像のSHA-256と切り出し矩形を確認した。今回のProducer、構築時の既存図、Win32見本、Help、Farm、StylePlayerの来歴は、ケースごとの記録と図索引から追跡できる。[保管先照合台帳](../../local/external-storage/win98-producer-screenshots-2026-11-29.tsv) · [監査結果](../../local/evidence/win98-producer-screenshots/capture-audit.json)
- 音声の範囲はW98-20で書き出したSMFのNote OnとWAVの非ゼロPCMまで。FarmとStylePlayerは操作と描画を確認した。原版の終了時に例外が出たW98-10と17-Tでは別起動で保存物を読み直した。W98-14では例外が出る前のProject再読込と、停止後の保存物を確認した。[W98-20 MIDIとWAV](windows-98-producer-w98-20-2026-11-29.md) · [W98-10 ノート](windows-98-producer-w98-10-2026-11-29.md) · [W98-14 Style](windows-98-producer-w98-14-2026-11-29.md) · [W98-17-T ToolGraph](windows-98-producer-w98-17-t-2026-11-29.md)
- 試験Toolの登録を解除し、元のProducer用CDを接続した。Windowsを通常終了しVMを停止した後、採取用QEMU引数を取り除き、VM設定の全フィールドが開始前と一致することを確認した。ケースの再現手順と作業コピーのSHA-256は各記録を参照できる。macOS C++版への反映と比較の実行は、既存のWGUI計画に沿って行う。[現行WGUI計画](../plans/macos-windows-gui-followup-9ceedcdd-plan.md)
