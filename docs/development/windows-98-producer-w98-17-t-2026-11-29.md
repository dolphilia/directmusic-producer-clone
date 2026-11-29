# W98-17-T ToolGraphのTool追加とPChannel割当

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px・16ビット・96 DPI。W98-17の `QuickStart` を `C:\W98\W9817T\QuickStart\` に複製。グループ `1–16` と `17, 19` があるToolgraph1.tgpから開始した。W98-17では空だったTool Paletteに投入する試験入力として、パラメーターを持たないDirectMusic COM Tool `W98 Pass A` と `W98 Pass B` を作った。32ビットDLLのインポート先はKERNEL32.dllのみ。試験用の2つのCLSIDと、HKLMの `Software\Microsoft\DirectMusic\Tools` にある各CLSIDの `ShortName` を一時登録した。ToolGraph Designerのインストール済みOCXは配布媒体とバイト一致した。[W98-17の基準画面](windows-98-producer-w98-17-2026-11-29.md) · [試験入力のSHA-256](../../local/evidence/win98-producer-screenshots/W98-17-T/2026-11-29/probe-inputs.sha256) · [Microsoft SDKのToolインターフェース](https://documentation.help/DirectMusic/idirectmusictool8interface.htm)

| 図ID | 操作と観測 |
| --- | --- |
| W98-17-T-010〜017、090 | 登録後にProducerを起動しToolgraph1.tgpを開くと、右側のPaletteにAとBが出た。Aを選択して中央へドラッグ中にコピー用のポインターが出て、解放後にA列と青いセル2つが出た。Bを単独選択してから同様にドラッグすると、中央にA→Bの2列が並んだ。 |
| W98-17-T-018〜025、091 | B列の1–16とA列の17, 19をクリックすると、それぞれのセルが青から白に切り替わった。B見出しをA見出しの左端へドラッグすると、解放後にB→Aとなり、色と割当も列と一緒に移った。Ctrl+ZでA→B、Ctrl+YでB→A。逆向きドラッグ中のEscでB→Aを保持した。 |
| W98-17-T-026〜029 | B列のヘッダーを右クリックするとCut、Copy、Delete Tool(s)、Insert PChannel Group、Propertiesが出て、グループ削除は無効。F11のTitleに `W98 Pass B1 W98 Pass B Tool Properties`、Nameに `W98 Pass B1`。試験Toolには専用ページがなく、Edit Tool Propertiesを押しても別ページが出なかった。Propertiesを閉じてCtrl+S。 |
| W98-17-T-030〜033、092 | Projectを閉じてProducerを終了した時にMFC42.DLLのinvalid page faultが出た。別プロセスで再度開くと、B→A、Bは17, 19、Aは1–16の青いセルが復元された。ToolGraph子窓を先に閉じてからProjectとProducerを閉じた回は終了例外を表示しなかった。試験登録の削除後にクリーンな別コピーを開くとPaletteは空に戻った。 |

保存した574バイトのDMTGから2個の `tolh` を読み取った。先頭はBのCLSID、index 0、格納PChannel `[16,18]`。次はAのCLSID、index 1、格納PChannel `[0,1,…,15]`。画面表示はいずれも格納値に1を足した番号だった。終了後にゲストディスクを読み取り専用で照合し、登録中のエクスポート、削除後のキーのエクスポートが生成されないこと、元のOCXのSHA-256を記録した。この回はToolGraph DesignerのUIと保存値を確認した。[保存値の確認](../../local/evidence/win98-producer-screenshots/W98-17-T/2026-11-29/toolgraph-saved-check.json) · [解除とOCXの確認](../../local/evidence/win98-producer-screenshots/W98-17-T/2026-11-29/cleanup-verification.txt)

## macOSで比較する箇所

同じ2グループで、Palette選択、ドロップ中のカーソル、青／白の割当セル、列見出しのドラッグ、移動に追従する割当を比べる。表示値とRIFF格納値の差、Undo／RedoとEscで残る列順、別起動での2割当を照合する。Tool固有の処理は使用するToolごとに確認する。[MacのToolGraph Designer](reconstruction-gui-toolgraph-2026-11-12.md) · [WGUI-16-04](wgui-16-04-2026-11-21.md)

## 証拠

原図24点、詳細3点。CT2000X8へ73ファイルを収録してサイズとSHA-256を照合した。試験DLL、Cソース、登録と解除のREGファイル、読み取り専用ISOと保存物を同じ実施回に保管した。[図索引](../../local/evidence/win98-producer-screenshots/W98-17-T/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-17-T/2026-11-29/archive.sha256)
