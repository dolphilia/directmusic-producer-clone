# W98-17 Container・Script Content・ToolGraph

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px、16ビット、96 DPI。本体と子窓を最大化。Project Tree、Standard Toolbar、Transport Controls、Status Barを表示。独立した `C:\W98\W9817\QuickStart\` の初期5ファイルは原版で開く前にCDのSHA-256と照合した。Container1.cop、Script1.spp、Toolgraph1.tgpをこのProject内で作成した。Treeを広げて参照名を読み取れる状態で撮り、終了前に標準の幅へ戻した。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-17/2026-11-29/quickstart-guest-before.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-17-010〜018、090 | NewでContainer。TreeにEmbed RuntimeとReference Runtimeの2フォルダー。Container PropertiesからAdd/Remove Filesを開き、3一覧でheartland.sgpをEmbed、DemoStyle.stpをReferenceに指定。OK後にTreeが展開した。DemoStyleのリンクを選び、Designに作業フォルダーのパス、Runtimeに未保存、Cacheは初期オフ。Keep cachedをオンにした。 |
| W98-17-019〜024 | DemoStyleリンクのDeleteで確認を出し、Escでリンクを保持。元のHeartlnd.stpをReference Runtimeへドラッグし、保持中の選択色と確定後のHeartlandリンクを撮影。リンクのDeleteを確定しても元のHeartlnd.stpは残った。 |
| W98-17-030〜040、091 | 新規Script1のScript Contentを展開し、元のheartland.sgpをReference Runtimeへドラッグ。リンクの右クリックからChange Content Identifierを使い、Treeのインライン入力でCueSegmentを確定。Script ContentのNameは無効。Add/Remove Filesで一時的に参照元ファイルをReferenceからEmbedへ移した。Cancel後にCueSegmentはReferenceへ戻った。 |
| W98-17-050〜062、092 | 新規Toolgraph1で最初のInsert PChannel GroupをCancel。グループ、ツールを置く中央、Tool Paletteの3ペイン。Paletteの境界を広げる間の点描線と解放後を採取。左ペインからInsertを実行しAdd Next 16で1–16を追加。別グループに17と19を追加。重複する1を入力するとAddとAdd Next 16が無効。Ctrl+Aで2行を青く選択し、17, 19だけをDelete後、Undoで復元した。 |
| W98-17-063〜066 | Projectを保存し、同じProducerプロセスで閉じて開き直した。ToolGraphの2グループとPalette幅、Script ContentのCueSegment、ContainerのEmbedとReferenceが復元された。 |

Tool Paletteは空で、幅を変え、文書を再読込しても候補は出なかった。停止前にDirectMusicの親キーをエクスポートし、HKLMの出力にDefaultsとSoftwareSynthsがあり、Tools配下がなかった。HKCUの出力ファイルは生成されなかった。その後、W98-17-Tで試験Toolを2種一時登録し、Toolの追加、順序、PChannel割当、別起動と解除を確認した。[登録の読み取り](../../local/evidence/win98-producer-screenshots/W98-17/2026-11-29/tool-palette-registrations.json) · [W98-17-T ToolGraph](windows-98-producer-w98-17-t-2026-11-29.md)

## macOSで比較する箇所

Containerの3一覧では移動中の選択、確定後のTree、削除取消し、元文書が残る条件、Design／Runtime／Cacheの表示を照合する。Script Contentは固定の名前欄、論理名とエクスポート参照の違い、識別子のインライン編集、役割変更のCancelを確認する。ToolGraphは3ペインと幅、連番／飛び番のグループ表示、使用中PChannelの無効化、DeleteとUndo、保存後の復元を照合する。[MacのContainer](reconstruction-gui-container-2026-11-12.md) · [MacのToolGraph](reconstruction-gui-toolgraph-2026-11-12.md) · [旧原版のToolGraph調査](../../legacy/windows/docs/analysis/original-gui/ui-12-toolgraph-editing.md)

## 証拠と次の操作

原図43点、詳細3点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-17/2026-11-29/`。保管先はCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-17/2026-11-29/`。サイズとSHA-256を照合した。[保存SHA-256](../../local/evidence/win98-producer-screenshots/W98-17/2026-11-29/saved-files.sha256) · [図索引](../../local/evidence/win98-producer-screenshots/W98-17/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-17/2026-11-29/archive.sha256)

次はW98-18。独立した `C:\W98\W9818\QuickStart\QuickStart.pro` を開き、Scriptを新規作成。Add-InsのMessage Windowを開いてからTrace用Routineを入力し、Refreshと手動呼び出しを採る。
