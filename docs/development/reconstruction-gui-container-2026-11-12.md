# GUI-06C Containerの参照・埋め込みと実行用書き出し

2026-11-12（日本時間）。原版同梱Help（D）のProject Tree、Add/Remove Files、参照Propertiesを、Macの既存のContainer文書と参照解決につないだ。独立Containerの新規作成入口は原版撮影（O）にあり、以下の操作はMac Releaseで照合した。[原版調査とHelp図](../../legacy/windows/docs/analysis/original-gui/ui-11-container.md)

| 操作 | macOS Releaseでの照合結果 |
| --- | --- |
| New Filesから `Runtime Set` を作成 | Project Treeで空の `Embed Runtime` と `Reference Runtime` を表示した。独立文書の浮動Propertiesでは `Container` のNameとAdd/Remove Files、`Info` のGUIDと保存先を確認した |
| Add/Remove Files | Scene Arrangementを中央へ追加し、Resetで開いたときの空一覧に戻した。再度追加してCancelすると文書は空のまま。次にOKで確定した。同一フォルダーへの重複追加は無効になった。既存のBird OverlayをRemoveしてCancelすると参照が残った |
| Treeから追加と復帰 | Bird Overlayのファイル行を空のReference Runtimeへドロップした。別起動後は展開済みのReference RuntimeへScriptをドロップし、Undoでその追加だけを取り消した。`Locate in Tree` は元のBird Overlayを選択し、Containerの編集窓を保持した |
| 参照Propertiesと内蔵Container | BirdのDesign／Runtime／Cacheを開き、Keepを確定した。Projectを別起動し、Keepがオンで復元されることを確認した。SegmentのTreeから空のContainerを作成し、Add/Remove Filesに所有Segment自身が現れないこととUndoを確認した |
| Script Content | Sceneを選ぶと両フォルダーへの重複追加が無効。Scene PCMをEmbed Runtimeへ追加し、Treeの `Change Content Identifier` で `Scene_PCM` を `Samples` に変更して保存した。既存のSceneリンク、Birdの埋め込みとScript Sourceは保存前後で一致した |

## 設計用と実行用の保存

通常のProject保存は `.cop` に3件とも `LIST DMRF` として記録した。Scene ArrangementとScene PCMには `cobu` のEmbed Runtime指定がある。独立Containerの `Export Runtime...` は `.con` のコピーを作り、Scene Arrangementの `RIFF DMSG` とScene PCMの `RIFF DLS ` を埋め込み、Bird Overlayは `LIST DMRF` を保持した。BirdのGUIDを保ち、相対ファイル名を出力先に対する `../input/Bird Overlay.sgp` に更新した。Keepビットを両ファイルに保存した。既存のMac文書の埋め込みは設計用保存で保持する。[SDKのContainer Form](https://documentation.help/DirectMusic/containerform.htm) · [独立RIFF照合](../../local/evidence/gui06c-container/verify.py) · [出力とハッシュ](../../local/evidence/gui06c-container/verified.json)

Macは実際に参照できる文書ファイルへリンクする。参照先の文書をWindows用の実行形式へ個別変換する作業は別途必要。Keepは実行用ファイルへ書き出し、Macでの解決は演奏準備の必要時に行う。Windows Loaderの解放後キャッシュの挙動は試験範囲外。出力前にEmbed Runtimeの参照を解決し、再帰した依存やソースと同じ出力先は診断する。依存先をGUIDだけで指定した音源は、独立試聴用のContainerにも含める必要がある。この素材ではScene PCMもEmbed Runtimeに含めた。

## 別起動と参照の復旧

R6のScript試聴用合成Projectから、Scene Arrangement、Bird Overlay、Scene PCM、Scene Controllerの作業コピーを作った。新しい `Runtime Set.cop` をProjectに保存し、別プロセスで3件の所属を読み戻した。実行用ファイルはさらに別のプロセスで開いた。元のScene Arrangementを置かずに `Play Alias` で試聴し、48 kHzのCore Audio callbackでDLS 216,000 framesを生成した。Bird Overlayがない状態では欠落を報告した。同じ相対位置にファイルを戻すと `Resolve` と `Play Alias` が成功し、DLSを173,568 frames追加した。実行用ファイルのバイトは試聴前後で一致した。[試聴結果](../../local/evidence/gui06c-container/recovery/after-embedded.json) · [復旧後の結果](../../local/evidence/gui06c-container/recovery/after-recovery.json) · [合成素材の出典](reconstruction-r6-script-2026-11-11.md)

Debug／ReleaseのCTestは各141件、core ASan／UBSanは140件成功。`container_toolgraph` では設計用リンク、Script内の重複、Keepと未知チャンクの保持、出力先の衝突、入れ子のDLS参照の付け替え、欠落時の書き出し失敗を検査した。音響録音・聴取とWindows側での実行は未確認。次のToolGraph DesignerとScript Designerの検証は、このProjectの保存済み文書を引き継ぐ。
