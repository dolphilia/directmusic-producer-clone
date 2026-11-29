# W98-01 本体メニューと文脈メニュー

2026-11-29 JST。Windows 98 SEの原版DirectMusic Producer 5.3.0.900を800×600 px・16ビット・96 DPIで最大化した。文書なしの状態はFile → Close Projectから作った。続いて読み取り専用メディアから `xcopy D:\QuickStart\*.* C:\W98\W9801\QuickStart\ /Y /I` でケース用の5ファイルを複製し、File → Open Projectで作業コピーを開いた。開いた子文書はDemoStyleとheartland。読込と画面上の選択を確認した。編集コマンドの実行、保存、音声再生は行っていない。入力のSHA-256は[複製元5ファイルのマニフェスト](../../local/evidence/win98-producer-screenshots/W98-01/2026-11-29/quickstart-source.sha256)を参照。通常終了後にゲストディスクを読み取り専用で検査し、4素材は全バイト一致、`QuickStart.pro` は2846→3146バイトだった。ゲストの採取後ハッシュは[作業コピーマニフェスト](../../local/evidence/win98-producer-screenshots/W98-01/2026-11-29/quickstart-guest.sha256)に記録した。[採取基準と版の確認](windows-98-producer-w98-00-2026-11-29.md)

| 図ID | 操作と観測 |
| --- | --- |
| W98-01-010〜014 | 未読込でAlt+F／E／V／A／Hを使い、各メニューをEscで閉じた。本体にWindowタブは出ていない。FileのInsert、Save、Duplicate、Close、Runtime Save All Filesは無効。未読込時のEditで先頭Undoの行にハイライトは付くが、文字は無効色。ViewでProject Tree、Status Bar、各ツールバーなど11項目にチェックがあり、Propertiesはチェックなし。Add-InsはMessage Window、HelpはContentsとAbout。 |
| W98-01-020〜025、071、072、090 | QuickStartルートを選択するとFileのProject操作とEditのDeleteが有効になる。FileからDownを3回、RightでImportを展開するとMIDI、Wave、Wave Variation、IMAの4項目が並ぶ。Escを1回押すと子のメニューだけが閉じ、親にImportの選択が残った。再度Escで本体へ戻った。ルートを左クリックして続けて右クリックするとNew、Insert Files、Import、Save、Sort Treeなどを表示した。Treeの余白を右クリックした図ではルート選択が残り、ポップアップは出なかった。Shift+F10でも、確認したルートの条件ではポップアップは出なかった。 |
| W98-01-030〜032、040〜046、085、091 | Treeを展開し、DemoStyle.stpのファイル行を選択した時点でEditのCopyとDeleteが有効。EnterでStyleを開くと本体のメニューに子窓アイコンとWindowが加わる。WindowにはCascade、Tile Horizontally、Tile Vertically、Arrange Icons、Close Allとチェック付きのStyleがある。別のHeartlnd.stp行を選択して右クリックすると前面のStyleを保持しながら、対象のファイル名を含むSave、Rename、Propertiesなどが出る。 |
| W98-01-050〜054、060〜064、070、092 | Treeのheartland.sgpを選択してEnterで開いた。Segmentの最初の既存コード2DMを選択して右クリックするとCut、Copy、Paste、Select All、Insert、Delete、Hide from Chord Rhythm、Add／Delete Track(s)、Propertiesを表示した。このポップアップではPasteとInsertは無効。続けてAlt+Eで開いたEditでは一部が有効色に見え、別の空セルへ移って開き直したEditでも同じ有効表示を観測した。コマンドを実行した際の結果は未確認。Treeのheartland論理行は、左クリックしてフォーカスを与えてから右クリックするとNew、Rename、Propertiesを表示した。 |
| W98-01-080〜084 | Segment前面のWindowでチェック付きのSegmentが先頭、Styleが2番目。数字2でStyleに切り替えてWindowを再度開くと、チェック付きのStyleが先頭、Segmentが2番目へ変わった。タイトルとTreeの非アクティブ選択はStyleへ移り、Transportの対象はheartlandを保った。 |

Viewの上段付近はメニューの表示行差17 pxを確認できる。ショートカットは右欄、アクセラレータは各項目の下線、サブメニューは右矢印で読める。詳細図090〜092は原図を拡大せずに切り出し、親画像と矩形を図索引に記録した。

## macOSで比較する箇所

- **WGUI-08-01**。Mac C++版のアプリ内メニューと標準メニューで、未読込・Projectルート・ファイル行・Style／Segmentの前面・Timelineの既存イベント／空セルを揃える。Fileの対象名と無効状態、Importの階層、Escの復帰、Viewのチェック欄、アクセスキー、高さ、Itemとコマンドの対応を確認する。Alt+Eの有効表示と個別ポップアップの違いは操作結果と組で検証する。[WGUI-08-01の実施記録](wgui-08-01-2026-11-20.md) · [既存原版メニュー調査](../../legacy/windows/docs/analysis/original-gui/ui-01-main-menus.md)
- **WGUI-08-03**。同じ2文書で、Windowのチェックと順序、Treeのフォーカス／非アクティブ選択、Transportの対象を対照する。Treeのルート、ファイル、論理行、余白で右クリックの内容と対象を確認する。[WGUI-08-03の実施記録](wgui-08-03-2026-11-20.md) · [MacのTree](macos-reskia-project-tree-2026-11-29.md)

## 証拠と次の操作

原図40点、詳細3点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-01/2026-11-29/`。CT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-01/2026-11-29/` とサイズ・SHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-01/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-01/2026-11-29/archive.sha256)

次はW98-02。専用コピー `C:\W98\W9802\QuickStart\QuickStart.pro` のheartlandを開き、最大化した本体のStandard Toolbar右端を指す。押下、浮動候補の枠、解放を分けてゲストの画素で採る。
