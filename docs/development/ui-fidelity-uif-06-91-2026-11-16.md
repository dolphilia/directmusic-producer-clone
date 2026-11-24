# UIF-06-91 Compose ChordsのSignpost候補不足警告

## 原版と比較入力

O。図07は391×154 pxの `Signpost Track`。白い本文領域に黄色い三角と3行の文言があり、下の灰色帯の右端に `OK` がある。本文の要旨はChordMapに現在のSignpostと一致するコードが見つからないこと。原版の記録では、Chordmap1が割当済みでPattern TrackがあるSegment1から警告を開き、閉じた後も第2小節第2拍の `2DbM` が残った。本文と図07のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-compose-chords.md#chordmap-の候補不足) · [図07](../../legacy/windows/docs/analysis/original-gui/figures/compose-07-no-group.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-91/reference.sha256)

L。UIF-06-90の合成Project2を幅ごとに複製した。Segment1には時刻0のChordmap1参照、Group F・CadenceオンのSignpost、 `2DbM`、16小節・1音の内蔵Patternがある。Chordmap1のChord PathとSignpost表には登録がない。変更前はヘッダーのボタンでSeedとComposeの確認画面を開き、実行時に `Add ChordMap nodes before composing` を表示した。閉じた後の比較用5ファイルは全バイトと更新時刻が一致した。[比較入力](ui-fidelity-uif-06-90-2026-11-16.md#保存値と判定) · [変更前の確認画面](../../local/evidence/ui-fidelity/UIF-06-91/baseline-confirmation.txt) · [変更前の警告](../../local/evidence/ui-fidelity/UIF-06-91/baseline-error.txt)

## 警告と選択への復帰

L・I。既存のChordmapとStyle／Patternの前提判定に続き、ChordMapのSignpost候補に含まれるグループを集め、選択したSignpost Track上の各項目と照合する。一致しない項目があると、確認画面の手前で図07の3行、黄色い三角、右下の `OK` を表示する。比較にはグループのビットを使い、Cadenceフラグは候補判定から除く。原版の今回の記録はFを1件置いた場合で、複数項目の判定は既存の作曲処理のグループ照合に沿った。図77と共通の警告部品を使い、図07の窓を391×154 ptとした。タイトルバーはmacOS標準で、文字とアイコンは近似した。[警告の実装](../../apps/desktop/src/Main.cpp#L6583) · [グループ照合](../../apps/desktop/src/Main.cpp#L6622) · [修正後の警告](../../local/evidence/ui-fidelity/UIF-06-91/wide-warning-crop.png) · [警告の本文とフォーカス](../../local/evidence/ui-fidelity/UIF-06-91/wide-warning.txt)

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×で、第2小節の `^F` を選び、Signpostsヘッダーから警告を開いた。初期フォーカスは `OK`。通常幅はクリック、狭幅はReturnで閉じた。両幅でタイムラインのフォーカス、黒い小節選択、編集位置 `2:2:492`／`2:2:480` と `2DbM` が維持された。F11でF・Cadenceオンを再確認した。EditメニューのUndo／Redoは警告の前後とも無効だった。[閉じた後の通常幅](../../local/evidence/ui-fidelity/UIF-06-91/wide-return-detail.png) · [狭幅の復帰](../../local/evidence/ui-fidelity/UIF-06-91/narrow-return.txt) · [狭幅のF11](../../local/evidence/ui-fidelity/UIF-06-91/narrow-signpost.txt)

L。対照用のChordmap1にEの候補と節点を1件追加し、SegmentのSignpostを一時的にEへ変えた。従来の確認画面が開き、Cancelの後も `Undo SignPost Properties` が残った。UndoでFへ戻すとEの候補を持つ状態でも図07の警告が出た。Escで閉じた後も `Redo SignPost Properties` があり、実際にRedoしてEを確認し、再度Undoで入力のFに戻した。PatternとStyleがないUIF-06-88の入力では、図77の6行の警告を再確認した。[対照用ChordMapの生成](../../local/evidence/ui-fidelity/UIF-06-91/fixture.cpp) · [一致時の確認](../../local/evidence/ui-fidelity/UIF-06-91/group-e-match-confirmation.txt) · [不一致の警告](../../local/evidence/ui-fidelity/UIF-06-91/group-e-unmatched-warning.txt) · [警告後のRedo](../../local/evidence/ui-fidelity/UIF-06-91/group-e-redone-value.txt) · [図77の回帰](../../local/evidence/ui-fidelity/UIF-06-91/prereq-warning.txt)

## 保存値と判定

L。両幅とEの対照入力のPRO、CDP、2本のSGP、STPは、操作と通常終了の前後で全バイトと更新時刻が一致した。両幅の保存値を独立に読み、既存Chordは3840 clocksと4サブコードのroot 13、Signpostは3072 clocksと `0x8020`、Activity Levelは値1、Patternは16小節・1音であることを確認した。Chordmap参照のGUIDも一致した。Release CTestは和声生成の回帰を含む145件が成功した。[独立照合の結果](../../local/evidence/ui-fidelity/UIF-06-91/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-91/ctest-release.log)

図07を目視し、資料は3／17枚。候補不足の警告と復帰、値と履歴の保持を修正して受入。外観の細部、原版の保存ファイルとの直接比較は保留。一致時の原版の即時生成は、Signpostコード登録後のケースに引き継ぐ。[資料台帳](../plans/macos-original-gui-source-register.md)
