# UIF-06-79 Chordmapの新規作成とSegmentへの復帰

## 原版と比較入力

O。図63は237×330 pxの `Create New File(s)`。11種類のうち4行目の `Chordmap` が選択され、`Use Default Names` がオンでName欄は空白の灰色。本文ではOKで `Chordmap1.cdp` と子ノード `Chordmap1` が現れ、Designerが開き、Ctrl+Sで文書を保存した。図68では2つのChordmapノードがSegment1.sgpより上にあり、音符と右矢印のアイコンが両行に付く。Segment1の子ノードは青く、前面のTimelineに `Empty`、`^F`、`2DbM` が見える。本文と2枚のSHA-256を調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#参照先の作成esc-と-undoredo) · [図63](../../legacy/windows/docs/analysis/original-gui/figures/harm-63-new-chordmap-selected.jpg) · [図68](../../legacy/windows/docs/analysis/original-gui/figures/harm-68-segment-document-active.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-79/reference.sha256)

L。UIF-06-78の閲覧用Project2を複製し、macOS 15.6.1のRelease、1280／900 pt、Retina 2×、子窓最大化、停止中のSegment1を使った。Chordmap Trackには時刻0の空参照、Chord Trackには `2DbM` がある。合成入力のSignpost Trackは空のため、図68の `^F` は後続のSignpostケースで扱う。変更前から既定名での作成、Designerを開く操作、Segment1のファイル行による折り畳み、子ノードによる復帰は動作した。Chordmapの枝はSegment2.sgpの後ろにアイコンなしで現れ、初回保存の候補フォルダーはDocumentsだった。試行を破棄し、比較用のProjectと2本のSGPが保持されたことを確認した。[比較入力](ui-fidelity-uif-06-78-2026-11-16.md#保存値と判定) · [変更前のDesigner](../../local/evidence/ui-fidelity/UIF-06-79/baseline-designer.jpg) · [変更前の保存先](../../local/evidence/ui-fidelity/UIF-06-79/baseline-saved.jpg)

## 作成、保存、Treeからの復帰

L・I。Project直下のファイル行を、表示名の大文字小文字を区別しない自然順で表示し、Chordmapのファイル行と子ノードに原版の音符と矢印を参考にしたアイコンを描いた。初回の文書保存では、保存済みProjectのフォルダーをダイアログの候補とした。1280 ptではツールバーから開いてマウスで種別を選び、900 ptではCommand+N、下矢印3回、Returnで作成した。両幅で237×330 pt、Use Default Namesオン、Name欄は灰色で、`Chordmap1.cdp > Chordmap1` がSegmentの前に表示された。Designerで文書名 `Chordmap1` を確認し、Command+Sの保存ダイアログで `Chordmap1.cdp` と検証用Projectのフォルダーを確定した。[1280 ptの新規ダイアログ](../../local/evidence/ui-fidelity/UIF-06-79/wide-new.jpg) · [900 ptのDesigner](../../local/evidence/ui-fidelity/UIF-06-79/narrow-designer.jpg) · [初回保存の候補](../../local/evidence/ui-fidelity/UIF-06-79/narrow-save-dialog.txt) · [Treeの表示順](../../apps/desktop/src/Main.cpp#L5225) · [初回保存の設定](../../apps/desktop/src/Main.cpp#L7039)

L。両幅で `Segment1.sgp` のファイル行をダブルクリックすると枝が閉じ、Designerは前面に残った。右矢印で枝を展開し、子ノード `Segment1` をダブルクリックすると、同じSegment1が前面に戻った。Timelineの `Empty`、`2DbM`、位置線を確認した。Macでは復帰したエディターにフォーカスが移るため、Treeの選択色は灰色になった。続けてFileのSave Projectを実行し、通常終了。起動引数で個別ファイルを指定せず別PIDでProject2を復元し、Chordmap1とSegment1の子ノードから両文書を開いた。[折り畳み後のDesigner](../../local/evidence/ui-fidelity/UIF-06-79/wide-segment-file-collapsed.jpg) · [1280 ptの復帰](../../local/evidence/ui-fidelity/UIF-06-79/wide-segment-return-detail.png) · [900 ptの復帰](../../local/evidence/ui-fidelity/UIF-06-79/narrow-segment-return-detail.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-79/narrow-relaunch-designer.jpg)

## 保存値と判定

L。両幅のCDPは3882バイトの `RIFF DMPR`。名前は `Chordmap1`、既定パレットは24件、Chord PathとSignpostのリストは空で、両CDPの差は文書GUIDだった。PROは既存のチャンクに相対名 `Chordmap1.cdp` のファイル参照1件を追加して176バイト増えた。参照の文書GUID、サイズ、更新時刻はCDPと一致し、実行用の名前の欄は `Chordmap1.cdm` だった。2本のSGPは開始前と全バイト・更新時刻が一致し、Segment1の9トラックと `stmp=0` だけの空参照を保持。各コピー4ファイルは別起動前後で全バイト・更新時刻が一致した。Release CTestは145件すべて成功した。[RIFF・画面・PIDの照合](../../local/evidence/ui-fidelity/UIF-06-79/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-79/ctest-release.log)

図63・68を目視し、資料の累計9／31。既定名での作成、Tree上の順序と子ノード、Project内への保存、Segmentへの復帰と別起動を修正して受入。自然順は図68の並びに合わせた判断で、他の文書種別を含む原版の照合規則は未確定。アイコンの細部は近似とし、復帰直後の青い選択、原版生CDP・PROとの比較を保留した。Macでは初回の保存ダイアログを使う。Designer内部の外観とChordmapの割当は後続の図で照合する。[資料台帳](../plans/macos-original-gui-source-register.md)
