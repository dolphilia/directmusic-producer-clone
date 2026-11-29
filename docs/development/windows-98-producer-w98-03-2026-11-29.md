# W98-03 Project Treeの幅、左右固定と選択

2026-11-29 JST。Windows 98 SEの原版DirectMusic Producer 5.3.0.900を800×600 px・16ビット・96 DPIで最大化。読み取り専用CDから `C:\W98\W9803\QuickStart\` に複製し、heartlandを開いた。Project Treeは左固定、全ツールバー表示。座標はゲスト画面。PS/2の入力を押下・移動・解放に分け、ポインターと候補の線または枠をフレームバッファから採取した。[環境と採取方法](windows-98-producer-w98-00-2026-11-29.md)

| 図ID | 操作と観測 |
| --- | --- |
| W98-03-010〜019、090、091 | 左仕切りの約(152,430)に置くと縦線を挟んだ左右矢印とStatus Barの `Resize the Project Tree` が現れる。押下で点描の縦線が出て、ドラッグ中は線だけが動いた。解放後はTree/Timeline境界がx≈155からx≈289へ、Timelineの時刻0もx≈247からx≈381へ移った。左右の画面端まで引いた試行の境界は最小x≈31、最大x≈765。最小時はTreeに展開印と横スクロール、最大時は右端にTrackヘッダーの一部が残った。 |
| W98-03-020〜027、092 | Timeline下部の余白をクリックするとTreeのheartland選択が灰色になった。heartlandの論理行を左クリックしてから右クリックするとNew、Rename、Propertiesを表示。Renameでラベル編集を開き、`Land98` を入力。EnterでTreeの論理名、タイトル、Transportの対象表示が同時に変わり、ファイル行の名前は `heartland.sgp` を保った。F2で再度入力しEscで取り消すとLand98を保持。F2とEnterで論理名をheartlandへ戻した。 |
| W98-03-030〜036、093、094 | 左固定の上端（約76,311）をつかんで中央へドラッグし、点描枠と解放後の浮動Project Treeを採取。展開と選択を維持した。浮動タイトルを持って右端へ動かすと、x≈679では太い浮動候補、x≈751では細い固定候補。解放で右固定になり、境界はx≈647。 |
| W98-03-040〜045 | 右固定の内側の仕切りで同じ左右矢印と点描線を採取した。左へ広げて解放すると境界がx≈538へ移った。Shift+F11で一時非表示にするとTimelineが広がり、Viewのチェックが外れた。Viewから再表示すると右側の位置・幅・展開・選択が戻った。 |
| W98-03-046〜048 | Alt+F4でSegment変更の保存確認が出たのでNoで終了した。原版を起動し直すと右固定の幅が復元され、QuickStartルートは折りたたまれ、子窓は閉じていた。ルートを展開しheartland.sgpをEnterで開き直しても右側を保った。 |
| W98-03-050〜057、095 | x≈797の外側ベベルをつかんで中央へ移動。浮動の太い枠と解放後のウィンドウを採取し、右側で広げた幅は浮動時にも引き継がれた。浮動タイトルを左へ動かすとx≈96では浮動の太い枠、x≈52では細い候補枠。解放で左固定へ戻った。仕切りを動かし基準の幅付近へ戻した。 |

通常終了後の読み取り専用検査で、入力の付属素材4点とゲスト内のファイルのSHA-256が一致した。改名を行った `heartland.sgp` も一致した。Projectは2846→2992バイト。明示的なProject保存および音声再生は行っていない。[入力ハッシュ](../../local/evidence/win98-producer-screenshots/W98-03/2026-11-29/quickstart-source.sha256) · [ゲスト検査後のハッシュ](../../local/evidence/win98-producer-screenshots/W98-03/2026-11-29/quickstart-guest.sha256)

## macOSで比較する箇所

**WGUI-08-03とWGUI-09-02**。Mac C++版のTree、Timeline、Transportを同じ文書で開き、左／右と浮動の間の選択、仕切りのつかみ位置、カーソル、ドラッグ中の候補と解放後の境界、最小幅と最大幅を比較する。Viewから同じ幅と展開に復帰する場合と、別起動で位置と幅を復元してルートを閉じた状態を区別し、macOS側の保持範囲を記録する。論理名とファイル名は別項目とし、編集入力中／確定後／取消し後のタイトルと再生対象を対照する。[既存原版のTreeドック](../../legacy/windows/docs/analysis/original-gui/ui-01-project-tree-docking.md) · [WGUI共通画面](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-08-共通画面) · [Mac Project Treeの表示](macos-reskia-project-tree-2026-11-29.md) · [MacのTreeドラッグ](macos-reskia-tree-drag-2026-11-29.md)

## 証拠と次の操作

原図42点、詳細6点。作業先 `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-03/2026-11-29/` と、CT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-03/2026-11-29/` の収録ファイルをサイズとSHA-256で照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-03/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-03/2026-11-29/archive.sha256)

次はW98-04。本体のTreeを左固定に戻して終了した。専用コピー `C:\W98\W9804\QuickStart\QuickStart.pro` を開き、DemoStyleとheartlandを表示する。まず2文書の前面とタイトルを記録し、続いて子窓とPropertiesを操作する。
