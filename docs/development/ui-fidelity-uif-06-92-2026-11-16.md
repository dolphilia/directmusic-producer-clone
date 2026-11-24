# UIF-06-92 空のSP列からの2CM作成

## 原版と比較入力

O。図10は391×200 pxの `Signpost Chord Scale/Inversion Properties`。 `Chord/Scale` と `Chord Inversion` があり、ルート欄は `2C`、名前欄は `M`、Sharpsが選択済み。4段のChord／Scale鍵盤が並ぶ。図11では窓を閉じた後、青く選択された `2CM` と斜体の `<new>` がSP列の1行目と2行目にある。Chord Pathは空で、C1・C2とグループ列にも値がない。本文と図10・11のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-compose-chords.md#グループ-f-を割り当てる) · [図10](../../legacy/windows/docs/analysis/original-gui/figures/compose-10-new-signpost.jpg) · [図11](../../legacy/windows/docs/analysis/original-gui/figures/compose-11-signpost-created.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-92/reference.sha256)

L。UIF-06-91で照合した合成Project2から幅ごとの比較コピーを作った。変更前は `<new>` を押すとDesignerが詳細画面に切り替わり、 `Select a node to make a SignPost.` が出た。比較用の5ファイルは通常終了後も全バイトと更新時刻が一致した。[比較入力](ui-fidelity-uif-06-91-2026-11-16.md#保存値と判定) · [変更前の結果](../../local/evidence/ui-fidelity/UIF-06-92/baseline-click.txt)

## 追加とProperties

L・I。SPの `<new>` からセッションのUndo対象としてSignpostを1件追加する。ChordMapの標準のMajorコードからルート12の4レベルを使い、グループとCadenceは空で登録する。既存のChord／Scale鍵盤とChord Inversionを共用し、追加したSPを選択して391×200 ptのモデルレスPropertiesを表示する。タイトルバーにはmacOS標準を使った。[登録処理](../../modules/formats/src/chord_map.cpp#L320) · [SPの入口](../../apps/desktop/src/editors/ChordMapEditor.cpp) · [Propertiesの実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×で、Chordmap1の子ノードからDesignerを開き、SPの `<new>` を押した。両幅で `2C`、 `M`、Sharps、4段の鍵盤とChord Inversionを確認した。編集を加えず×で閉じ、青い `2CM` と次の `<new>` が表示され、Signpost表にフォーカスが戻った。左のChord Pathは空のままだった。通常幅の追加確認では、作成済みSPをダブルクリックして下スピンで `1B` を表示し、Undoで `2CM` に戻した。上段の試聴ボタンではCore Audio callbackで非ゼロ24,718フレームを確認。共用部品の回帰としてSegment1で `2Db`、 `M` とChord Inversionを確認した。[Chord/Scale](../../local/evidence/ui-fidelity/UIF-06-92/wide-chordscale.jpg) · [Chord Inversion](../../local/evidence/ui-fidelity/UIF-06-92/narrow-inversion.txt) · [閉じた後の狭幅](../../local/evidence/ui-fidelity/UIF-06-92/narrow-created-overview.png) · [下スピン](../../local/evidence/ui-fidelity/UIF-06-92/wide-transposed.txt) · [試聴の記録](../../local/evidence/ui-fidelity/UIF-06-92/wide-audition-monitor.json) · [SegmentのChord Properties](../../local/evidence/ui-fidelity/UIF-06-92/wide-segment-chord-regression.txt)

## 保存値と判定

L。両幅で作成したCDPを保存し、UndoしたCDPの3882バイトが入力と、Redoした3986バイトが初回保存と全バイト一致した。独立したRIFF読取で、CDPの差は `spsq` 内の `spst` 1件とサイズ欄だった。 `spsh` のグループ・フラグは0、 `chrd` の名前はMで、4つのSubChordはroot 12。 `cmap` は空で、既存のSubChordデータベースとpaletteは一致した。Project2.proはCDPのサイズ・更新時刻欄だけが変わった。2本のSGPとSTPは全バイト・更新時刻を保持し、Segment1の参照GUIDはCDPと一致した。[独立照合の結果](../../local/evidence/ui-fidelity/UIF-06-92/verification.json)

L。保存後に通常終了し、両幅を別プロセスで起動してTreeからChordMapを開いた。 `2CM` と次の `<new>` が出て、SPを開くと再び `2C` と `M` が表示された。再起動前後の各幅5ファイルの全バイトと更新時刻が一致した。Release CTestはChordMap格納・和声生成を含む145件が成功した。[狭幅の別起動](../../local/evidence/ui-fidelity/UIF-06-92/narrow-reopened.jpg) · [別起動後のProperties](../../local/evidence/ui-fidelity/UIF-06-92/narrow-reopened-properties.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-92/ctest-release.log)

図10・11を目視し、資料は5／17枚。コード追加、モデルレス窓の表示と復帰、Undo／Redo、保存と別起動を修正して受入。鍵盤脇の小ボタンの配置・操作、文字とタイトルバーの細部、原版の生CDPとの直接比較、実音の録音・聴取は保留。F列は次のケースで扱う。[資料台帳](../plans/macos-original-gui-source-register.md)
