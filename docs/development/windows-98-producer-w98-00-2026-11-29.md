# W98-00 Windows 98 SEの採取基準と最初の画面

2026-11-29 JST。UTM 5.0.8の **Windows 98 SE - Producer Trial**（`89D07430-D1BE-4477-9353-F18183D666E2`）をWindowsの通常終了から起動した。対象は英語版Windows 98 SE 4.10.2222上のDirectMusic Producer 5.3.0.900。停止中のゲストディスクを読み取り専用で開き、インストール済み `DMUSProd.exe` のSHA-256が `fad2eec4d5dacd3bfd67694ea63ca169517902b73e30d283998cf7726e41c011` と一致することを確認した。ゲストはi386 i440FX、Cirrus Logic 5446 PCI、PS/2、SB16。DirectX 9.0c 4.09.0000.0904とSB16の認識は構築記録を参照。今回は待機時の表示と文書の描画を確認した。再生・音声出力・聴取は未確認。[採取計画](../plans/windows-98-producer-screenshot-plan.md) · [導入と起動試験](windows-98-ui-reference-2026-11-29.md#directmusic-producer-530900の起動試験)

## 条件と操作

| 図ID | 操作と観測 |
| --- | --- |
| W98-00-010、020 | 通常終了後にUTMからコールド起動。Welcomeを閉じるとデスクトップが表示され、タスクバーはy=572から下にある。 |
| W98-00-030、040、041、042、050 | Control PanelのDisplayで800×600 px・High Color 16-bit、Windows Standardを確認した。Active Title Barの設定はサイズ18、MS Sans Serif（Western）8pt Bold。MenuはMS Sans Serif 8pt。同じVMのWin32 Control Referenceが96 DPI、ComCtl32 5.80.2614を表示した。050の出所はWin32見本の診断ダイアログ。 |
| W98-00-060、070 | 原版の起動直後には待機カーソルと未描画のTreeが現れ、描画後は前回のQuickStartルートを復元した。今回の起動ではConductor警告を観測しなかった。Help → Aboutで5.3.0.900を確認した。 |
| W98-00-080、090 | File → Close ProjectでTreeと文書の両方が空になった。最大化した本体と、Alt+Space → Restoreで復元した本体を採取した。 |
| W98-00-100、110、120 | 本体を最大化し直してFile → Open Projectから `C:\W98\W9800\QuickStart\QuickStart.pro` を開いた。Projectルートの選択後、テンキーの+で展開するとDemoMIDI.mid、DemoStyle.stp、heartland.sgp、Heartlnd.stpが表示された。 |
| W98-00-130、140 | 展開したルートからDownを2回、DemoStyle.stpでEnter。Style DesignerにPatternA、PatternB、PatternC、PatternEndingが表示され、TreeにはBands・Motifs・Patternsが現れた。Alt+Space → Restoreで子文書を表示したまま本体が復元され、Treeに縦横スクロールバーが現れた。 |
| W98-00-201〜204 | 構築時の同じVMからStyle Designer 2図とViewメニューを照合した。DxDiag Systemは16ビット切替前の図。800×638 pxのUTM親画像を保管し、矩形 `(0,38,800,600)` を抽出した。原ファイル名、親画像のハッシュと抽出条件は図索引に記録した。 |

QuickStartは読み取り専用メディアの `D:\QuickStart\` から `xcopy D:\QuickStart\*.* C:\W98\W9800\QuickStart\ /Y /I` で作業コピーを作成した。ISOへの入力5ファイルのSHA-256は `quickstart-source.sha256` に記録した。複製からの読込とStyle Designerの描画を確認した。ISO内の5ファイルが複製元のハッシュと一致した。通常終了後の内蔵ディスクを読み取り専用で検査し、4素材は全バイト一致、ゲストの `QuickStart.pro` は2846→3006バイトと確認した。明示的なSaveは行っていない。入力と検査後の値を[ゲスト作業コピーマニフェスト](../../local/evidence/win98-producer-screenshots/W98-00/2026-11-29/quickstart-guest.sha256)で対照できる。既存図は構築時の `C:\DMPTEST\QuickStart\` で採った。[既存図と入力](windows-98-ui-reference-2026-11-29.md#directmusic-producer-530900の起動試験)

新規図はゲストのQEMUフレームバッファをPPMで採取し、同じ800×600 pxのPNGに変換した。ゲストのポインターを含む。採取用に対象VMへローカルUnixソケットのQMPを一時追加している。設定の元のコピーは作業領域の `tools/producer-trial-before-capture.plist` に保存した。

## 採寸とmacOSでの比較

座標は原図の左上が原点。外枠と境界線を含む場合は範囲を半開区間で示す。

| 条件と図 | 原図での寸法・観測 | macOSで照合する箇所 |
| --- | --- | --- |
| 最大化、Projectなし（080） | 画面に対する本体は800×572 px。キャプションはy=[0,18)、メニューはy=[18,38)、ツールバー段はy=[39,309)。TreeとMDIの帯はy=[309,553)、TreeとMDIの境界はx=155付近。ステータスはy=[553,572)。 | WGUI-07-01の空ワークスペース。WGUI-08-02のバーに占める高さ、行送りと文書領域。 |
| 本体復元、Projectなし（090） | 外枠はx=[40,640)、y=[41,452)で600×411 px。ツールバー最下段後の作業領域はy=[354,428)、x=200付近でTree/MDIに分かれる。 | 同じ表示項目のまま本体だけを狭め、狭幅で目に入るツールバー、TreeとMDIの配分、ステータスの位置を比較する。 |
| 最大化から復元、Styleあり（130、140） | 最大化時はStyleのメニュー統合と対象タイトルを確認できる。復元時はTreeとPattern一覧が同時に狭くなり、スクロール操作が現れる。 | WGUI-08-01・08-03のメニュー対象とTree選択、MacのStyle Designerの列と狭幅表示。96 DPIのゲストpxとMacのウィンドウpt／実画素を別々に記録する。 |

最大化時はStandardのボタン段、Bookmarks、Transport Controls、Transport Options、Output Status、Secondary Segment Toolbar、Synth Status、Wave/MIDI Export、DLS Conditionsの9段が見える。ケースW98-02ではViewの名称と実際のバーを一つずつ対応させる。[WGUI-07-01比較基準](wgui-07-01-2026-11-20.md) · [WGUI-08共通画面](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-08-共通画面) · [Macワークスペース](macos-reskia-appkit-workspace-2026-11-29.md) · [Macのツールバーと狭幅](macos-reskia-workspace-bars-2026-11-29.md) · [Mac Style Designer](macos-reskia-style-designer-2026-11-29.md)

## 証拠と次の操作

- 等倍原図20点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-00/2026-11-29/`。図IDとパスの対応は[図索引](../../local/evidence/win98-producer-screenshots/W98-00/2026-11-29/figure-index.jsonl)。索引内のパスは `win98-producer-screenshots/` 基準。
- CT2000X8の保管先は `archive/2026-11-29/scratch/win98-producer-screenshots/W98-00/2026-11-29/`。PNG・親画像・入力ハッシュ・索引を[収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-00/2026-11-29/archive.sha256)で照合した。
- W98-01は文書なしのメニューを確認した後、別作業コピー `C:\W98\W9801\QuickStart\QuickStart.pro` のルートを選択し、FileとEditを順に開く。
