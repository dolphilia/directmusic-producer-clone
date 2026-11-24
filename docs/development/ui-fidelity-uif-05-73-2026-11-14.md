# UIF-05-73 Projectの保存確認、履歴と再起動

## 原版の観測

O。SEG-14の3枚を個別に目視した。Segment1を保存したあと、Close Projectで `The Segment 'SfxCow.sgp' has been modified. Save changes?` が出る。ボタンは左からYes、Yes All、No、No All、Cancel。本文ではNoを選び、SfxCow.sgpのハッシュが一致した。履歴からProjectを開き直して通常終了すると、次の起動直後には折りたたまれたFarmGameProjectと灰色の作業領域が表示された。Segment1を開くとレイヤーaの第3小節に青いSfxCowが出て、その下のPChannel 2／StringsのPartは空だった。Fileの履歴の位置と番号は、別のSEG-15資料で確認した。[保存確認](../../legacy/windows/docs/analysis/original-gui/figures/wave-71-project-closed.jpg) · [再起動](../../legacy/windows/docs/analysis/original-gui/figures/wave-75-restarted.jpg) · [Segment1の復元](../../legacy/windows/docs/analysis/original-gui/figures/wave-79-load-segment1.jpg) · [Fileメニューの履歴](../../legacy/windows/docs/analysis/original-gui/figures/multi-76-reopen-mru-menu.jpg) · [操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#保存と-producer-の再起動)

## macOS Release版の変更と照合

L。変更前は、保存済みのSegment1を同じ場所へ保存するとProjectの参照メタデータの更新待ちになり、Close ProjectでProject全体の3択が出た。Fileには履歴がなかった。参照先が変わらない個別保存の後も、他の未保存文書の5択を出せるようにした。別文書を選んで保存するときに参照メタデータを更新する場合は、まだ保存していない名前などがProjectに混ざらないよう、ディスクに対応する保存済みリビジョンを使う。Fileの終了項目の直前に、最近開いたProjectを4件まで番号付きで並べ、同名の候補はパスを含めて表示する。履歴と自動再読込の対象はアプリ設定に保存する。[変更前の確認](../../local/evidence/ui-fidelity/UIF-05-73/before-close.jpg) · [Fileメニュー](../../apps/desktop/src/Main.cpp#L1512) · [個別保存とProjectの公開処理](../../modules/project/src/session.cpp#L197)

L。1280／900 ptの検証コピーで、Segment1をCmd＋Sで保存し、既存SfxCow.sgpのWave PropertiesでLoopをオンにして未保存の変更を作った。原版で保存確認を出した個々の表示操作は記録に特定できないため、この編集を検証の対照に使った。FileのClose ProjectでSfxCow.sgpだけの5ボタンを表示し、初期フォーカスはYesだった。1280 ptではEscが編集を保つことを確認してからNoをクリックし、900 ptではTabを2回押してReturnでNoを選んだ。閉鎖後は空のTreeと作業領域になった。Fileの `1 FarmGameProject.pro` から通常幅はクリック、狭幅は上下キーとReturnで同じProjectを開き、Segment1の2つのPartを確認した。[1280 ptの確認](../../local/evidence/ui-fidelity/UIF-05-73/wide-dialog.jpg) · [900 ptの確認](../../local/evidence/ui-fidelity/UIF-05-73/narrow-dialog.jpg) · [閉鎖後の履歴](../../local/evidence/ui-fidelity/UIF-05-73/narrow-history.jpg) · [操作のアクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-05-73/accessibility.json)

L。通常終了後にProjectの指定を外して起動し、異なるPIDで両幅とも折りたたまれたProjectと灰色の作業領域を確認した。TreeからSegment1を開くとレイヤーaの第3小節に青いSfxCow、PChannel 2／Stringsに空の2行が表示された。各コピーのPRO、Segment1.sgp、SfxCow.sgpを含む22ファイルが操作前と全バイト一致。最終Releaseは、個別保存後の別文書の選択保存と未選択文書の名前を含む回帰を `project_session` に追加して、CTest 145件を確認した。GUIは同一のメニュー・No・復元の経路を持つ先のReleaseで照合し、最終ビルドで加えた選択保存時の参照更新はCTestで検証した。[再起動直後](../../local/evidence/ui-fidelity/UIF-05-73/narrow-restart.jpg) · [再読込したSegment1](../../local/evidence/ui-fidelity/UIF-05-73/narrow-segment-restored.jpg) · [再起動後の履歴](../../local/evidence/ui-fidelity/UIF-05-73/narrow-restart-history.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-05-73/verification.json) · [最終Release CTest](../../local/evidence/ui-fidelity/UIF-05-73/ctest-final-release.log)

5択のNo、履歴と再起動を修正して受入。起動直後はMacのPrimary欄に `No primary` とStatus Barに時刻欄があり、原版図のPrimaryとStatus Barはほぼ空。保存確認にはmacOS標準のタイトルバーを使う。次は再起動後のSfxSheepの所属と時刻、Viewの4項目を確認する。
