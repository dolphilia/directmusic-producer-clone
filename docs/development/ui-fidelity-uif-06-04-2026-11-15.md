# UIF-06-04 accordionのコンテキストメニューとProperties

## 原版と入力

O。DirectMusic Producer 5.3.0.900の図05を目視した。図は304×374 pxのメニュー部分。上からNew Band、区切り、Cut・Copy・灰色のPaste、区切り、Delete・Rename...、区切り、Propertiesと並ぶ。調査記録ではHeartlandのツリーでMotifsを展開してaccordionを右クリックし、Propertiesから `Motif: Heartland - accordion Properties` を開いている。図の外にあるメニューの位置と原版で閉じた後のフォーカスは未観測。[原版の図05](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-05-motif-menu.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md#accordion-のプロパティと選択)

D・L。UIF-06-02で抽出した配布物のQuickStartを使った。取得台帳の5ファイルのサイズとSHA-256を再照合し、各プロセスで独立したコピーを開いた。原版Helpには、Motifは同じStyle内と別Styleへコピーできると記載されている。[QuickStartの来歴](ui-fidelity-uif-06-02-2026-11-15.md#原版と入力) · [原版Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/motifs.htm) · [独立検証](../../local/evidence/ui-fidelity/UIF-06-04/verification.json)

## macOS Release版の差と修正

L・I。修正前のツリーのMotifには、既存のNew BandとPropertiesの入口があった。Shift+F10ではメニューが開かず、Propertiesの閉鎖はStyle Settingsにフォーカスを戻した。Mac版のメニューに図05の7項目と3本の区切りを揃え、右クリック・Shift+F10を同じメニューに接続した。Propertiesをツリーから開いたときは、閉じた後にそのツリーへフォーカスを戻す。[Project Treeの実装](../../apps/desktop/src/Main.cpp) · [修正前後の操作記録](../../local/evidence/ui-fidelity/UIF-06-04/accessibility.json)

L・I。Macでは既存のメニュー描画を使った。Retina 2×の1280×828 ptと900×828 ptで、どちらの入口も幅304、高さ370 px。区切りの上端は原版のメニュー上端から58・208・314 px、Macは56・206・312 px。Macでは背景枠の角とPasteの灰色、字形に差が残る。空のクリップボードでは、Pasteを灰色に描画し、矢印操作でCopyからDeleteへ直接移る。[Macメニュー拡大](../../local/evidence/ui-fidelity/UIF-06-04/menu-detail.png) · [1280 ptの右クリック](../../local/evidence/ui-fidelity/UIF-06-04/wide-menu.jpg) · [900 ptのShift+F10](../../local/evidence/ui-fidelity/UIF-06-04/narrow-key-menu.jpg)

L・I。Cut・Copy・Paste・Deleteはメニューと、ツリーにフォーカスがあるときのEditコマンドに接続した。Mac版のアプリ内クリップボードにMotifと参照Partを保持し、PasteではPartと所有Bandに新しいGUIDを割り当てる。同名がある場合は `Copy` を付ける。Renameは現在名を提示して確定・取消しを扱う。原版の貼り付けでの命名とPart共有は未観測。[操作の実装](../../apps/desktop/src/Main.cpp) · [Motifの複製処理](../../modules/formats/src/style.cpp)

## 操作とファイルの照合

L。両幅で、右クリックとShift+F10のメニューから同じ対象とタイトルのPropertiesを開き、閉じた直後に矢印だけでaccordionからfiddleへ移動できた。1280 ptではメニューをEscで閉じた直後も同じ移動ができた。900 ptではRenameのEsc、確定後の表とツリーの追従、Undoを確認した。[Properties](../../local/evidence/ui-fidelity/UIF-06-04/wide-properties.jpg) · [閉じた直後の900 pt](../../local/evidence/ui-fidelity/UIF-06-04/narrow-closed.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-06-04/accessibility.json)

L。1280 ptでCopy後にPasteが有効となり、同じStyleに `accordion Copy`、別StyleのMotifsには `accordion` が追加された。Cut後のフォルダーへのPaste、Delete、New BandのBand Editor起動も確認し、各編集をUndoした。すべてのプロセスを正常終了し、作業コピーのSTP・PROを含む配布物5ファイルの全バイト一致を確認した。既存のStyle試験で、移したMotifのノート・PChannel・所有Band、GUIDの更新とUndo／Redoを検証した。Release CTestは145件成功。[Pasteが有効な画面](../../local/evidence/ui-fidelity/UIF-06-04/wide-paste-enabled.jpg) · [検証手順](../../local/evidence/ui-fidelity/UIF-06-04/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-04/ctest-release.log)

UIF-06-04を修正して受入。UI04は累計6/9枚。原版でのキー操作・フォーカス復帰、Paste後の命名・Part共有は保留。次はUIF-06-05で図06のMotifタブを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の作業](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
