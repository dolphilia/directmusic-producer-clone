# UIF-06-88 Compose Chordsの警告と選択への復帰

## 原版と比較入力

O。図77は391×193 pxの `Signpost Track`。左に黄色い三角、白い本文領域に `Unable to compose chords.` から始まる6行、下の灰色の帯の右側に `OK` がある。本文はStyle／Patternがない状態で、Chordmap参照が割当済みの場合も `Empty` の場合も同じ警告が出て、閉じた後にSignpostと既存Chordが維持されたと記録する。図は割当済みの回を掲載している。原版本文と図のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#signpost-の挿入cadence-トラック設定) · [図77](../../legacy/windows/docs/analysis/original-gui/figures/harm-77-compose-map-only.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-88/reference.sha256)

L。UIF-06-87のProject2を幅ごとに複製した。Segment1にはChordmap1の参照、第2小節の `^F` と既存Chord、Signpost Trackに `Medium High` があり、Style TrackとPattern Trackはない。変更前の通常幅では割当済みと空の両方で `Signpost Track` が開いた。警告はJUCEの標準体裁で、手順を案内する本文は原版図と異なった。比較用の4ファイルは全バイトと更新時刻を維持した。[比較入力](ui-fidelity-uif-06-87-2026-11-16.md#保存値和声生成と判定) · [変更前の割当済み](../../local/evidence/ui-fidelity/UIF-06-88/baseline-warning.jpg) · [変更前の空参照](../../local/evidence/ui-fidelity/UIF-06-88/baseline-empty-warning.jpg)

## 警告と選択への復帰

L。DLSの既存警告部品を共通化し、Compose Chordsで前提を満たさないときに図77の6行、黄色い三角と右下の `OK` を表示する391×193 ptのモーダルを開くようにした。タイトルバーはmacOS標準を使い、文字とアイコンの寸法・余白は近似した。既存の和声生成の回帰を含むRelease CTestは145件成功した。[警告の共通部品](../../apps/desktop/src/Main.cpp#L546) · [Compose Chordsの入口](../../apps/desktop/src/Main.cpp#L6582) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-88/ctest-release.log)

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×で、両幅とも `^F` を選びヘッダーから警告を開いた。Chordmap参照ありの状態を確認した後、参照セルを右クリックしてDelete、続けてInsertし、`Empty` を保存して再試行した。両条件とも同じ6行が表示され、初期フォーカスは `OK`。クリックとReturnで閉じ、元のタイムラインのフォーカス、黒い小節選択と表示位置への復帰を確認した。空参照でF11を押すとF・Cadenceオンが表示され、Track PropertiesのActivity Levelも `Medium High` だった。Editメニューは割当済みの回で操作前後ともUndo／Redoなし、空の回で操作前後とも `Undo Insert Chordmap Reference` だった。[割当済みの警告](../../local/evidence/ui-fidelity/UIF-06-88/wide-assigned-warning.jpg) · [空参照の警告](../../local/evidence/ui-fidelity/UIF-06-88/narrow-empty-warning.jpg) · [空参照の値](../../local/evidence/ui-fidelity/UIF-06-88/narrow-empty-properties.txt) · [閉じた後の選択](../../local/evidence/ui-fidelity/UIF-06-88/narrow-empty-return-detail.png) · [FとCadence](../../local/evidence/ui-fidelity/UIF-06-88/narrow-empty-event.txt) · [Activity Level](../../local/evidence/ui-fidelity/UIF-06-88/narrow-empty-activity.txt)

L。Waveを持たないDLS CollectionでInsert Instrumentを試し、既存の本文、黄色い三角、`OK` の初期フォーカス、元のBand窓と `Instruments` 選択への復帰を確認した。3ファイルの全バイトと更新時刻が一致した。[DLSの警告](../../local/evidence/ui-fidelity/UIF-06-88/dls-warning.jpg) · [閉じた後の選択](../../local/evidence/ui-fidelity/UIF-06-88/dls-return.txt)

## 保存値と判定

L。参照が割当済みの回は各幅4ファイルの全バイトと更新時刻が警告の前後で一致した。空の回は警告の前後で保存したSegment1の2410バイトが一致した。独立したRIFF読取で、空参照の `pfrf` は時刻0の `stmp` だけを持ち、Chord Track、3072 clocksのF・Cadenceを示す `sgnp`、値1の `pspd` と他トラックが一致した。PROの差は明示的な保存によるSegment1の更新時刻と、参照有無に対応するサイズ欄だった。最後にDeleteとInsertを2回のUndoで戻して保存し、`Project2: Chordmap1 Major` と入力時のSegment1の2538バイトを復元した。この保存済みProject2を次の比較入力に使う。[復元した参照](../../local/evidence/ui-fidelity/UIF-06-88/narrow-restored-reference.txt) · [独立照合の結果](../../local/evidence/ui-fidelity/UIF-06-88/verification.json)

図77を目視し、資料は累計28／31。警告の体裁・文言、確定後の復帰と編集内容の保持を修正して受入。原版の空参照時の体裁は本文の記録に基づく。原版生SGPとの直接比較、`Audition (Design) Only` の編集、タイトルバー、文字とアイコンの細部は保留。[資料台帳](../plans/macos-original-gui-source-register.md)
