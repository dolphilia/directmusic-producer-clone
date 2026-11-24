# GUI-02B　2文書の操作対象・別名保存・閉じる操作

2026-11-12 JST。原版5.3.0.900のSEG-05・10・13を参照し、別の音を持つAlphaとBravoで、Timeline、浮動Properties、現在の再生、次回のPrimary、文書ごとの履歴を照合した。原版の記録にあるツリーからの対象切替と別起動を基準にした。別名保存と閉じる操作の分岐はMacで仕様を決めた。[原版の履歴](../../legacy/windows/docs/analysis/original-gui/seg-05-clipboard-history.md) · [原版のProperties](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md) · [原版の再起動](../../legacy/windows/docs/analysis/original-gui/seg-13-reopen.md)

## 保存・参照・閉じる規則

- Save Asは開いている文書のGUIDを保ち、新しいパスを採用する。ディレクトリを移る場合、文書と履歴内の相対ファイル参照を、同じ対象へ解決するように書き換える。埋め込まれた文書が持つ相対参照にも適用する。出力先がProjectや他の管理中の文書と同じ場合はエラーにする。
- 同じProjectの別文書から旧ファイルを指す参照があれば、新しいパスへ更新する。GUIDを含む参照ではGUIDの一致も確認する。Undo／RedoとDiscard用の保存時点にも参照更新を反映する。新しいコピーを作成した後も、ディスク上の旧Projectは旧ファイルを参照する。更新した参照元とProjectの新しいパスをSave Projectで一緒に確定する。確定に失敗した場合は、先に書き換えた子ファイルを復元して再試行できる。[文書の保存](../../modules/project/src/document.cpp) · [Projectの確定処理](../../modules/project/src/session.cpp)
- 変更済み文書の最後の編集窓ではSave／Discard／Cancelを表示する。Saveは文書を保存し、参照の一括更新が必要な文書ではProjectも保存する。Discardは保存時点に戻して履歴を消し、保留中の必須参照更新を引き継ぐ。保存ファイルのない新規文書をDiscardするとProjectから取り除く。同じ文書を編集する別の窓が開いていれば、変更を文書に保持したまま閉じる。Projectを閉じる場合とアプリ終了時は、同じProject全体の確認を使う。保存を選んだ場合は書き込み成功後に閉じる。[コマンドと確認](../../apps/desktop/src/Main.cpp) · [編集窓の終了処理](../../apps/desktop/src/appearance/Workspace.cpp)

## Mac Releaseでの照合

| 操作 | 観測・保存結果 |
| --- | --- |
| Alpha再生中にツリーでBravoを選び、F11 | 編集窓と演奏はAlpha、次回のPrimaryとPropertiesはBravo。画面の `Next: Bravo` とcallback上の `primaryName=Alpha` を確認 |
| BravoのPropertiesのSubjectを編集中にCut／Undo／PasteとSpace | 文字欄の選択文字だけが切り取られ、Undo／Pasteで戻った。Spaceは入力文字になり、Alphaの再生が継続。Returnで `Take　Name` をBravoに確定 |
| BravoのTimelineで全選択、Cut、Paste、Undoを2回 | Bravoにだけ未保存マークが付き、2回目のUndoで消えた。Alphaの音符は保存前後で一致。Bravoの2音は別名保存したSGPと元のSGPで一致 |
| Bravoの編集窓のCloseをCancel、Save Asの上書き確認をCancel | Bravoの窓と未保存マークを保持。元のProject、Alpha、Bravo、外部素材、上書き候補のSHA-256は一致 |
| 別ディレクトリへ `Bravo Take.sgp` を保存 | Bravoの元ファイルと旧Projectは全バイト一致。Bravo Takeに元のGUID、埋め込んだSegment、Subjectが残った。外部参照の相対パスは新しい場所から同じ外部Segmentへ解決。Alphaは新しいBravoのパスを使う編集状態になり、ディスク上のAlphaはProject保存まで一致 |
| Bravoの最後の編集窓でSave、次の編集でDiscard | SaveでSubject `Editor Saved` を新しいSGPに保存して編集窓を閉じた。`Discard Me` を入力してDiscardした後、窓を開くと `Editor Saved` が戻った。Alphaのディスク内容は両操作の前後で一致 |
| アプリ終了とProject CloseをCancelし、Project CloseをSave | CancelでProjectと両文書を維持。Saveで `.pro` とAlphaのSegmentRefが `Bravo Take.sgp` を参照するようになった。編集窓を閉じた後も、旧Bravoと外部素材は入力と一致 |
| 別起動でProjectを開き、Bravo Takeを再演奏。次の編集をアプリ終了時にDiscard | 48 kHzのCore Audio callbackでBravoと、0.5秒台・1.1秒台の各参照Segmentの発音を確認。参照起動のdropは0。アプリ終了時に破棄した後、Project、元ファイル、保存済みコピーと外部素材のハッシュはProject保存時と一致 |

元のBravoとBravo Takeを個別に開いて冒頭2秒をWAVへ書き出した。48 kHz・16-bit stereoの96,000 framesが全バイト一致。独立したRIFF検査で、AlphaのGUIDとファイル名、Projectの2つの参照、Bravoの埋め込みデータと外部ファイルのパスを照合した。PCMの3区間から、Bravo、埋め込みSegment、外部SegmentのMIDI 72・84・79に対応する520・1,045・785 Hzを確認した。

Debug／ReleaseのCTest各137件、core ASan／UBSanのCTest 136件成功。新規回帰試験はネストした外部リンク、Undo／Redo、別文書への上書き防止、保存失敗後の参照整合と再試行、文書のDiscardと新規文書の除去を検査する。実機操作ではProject CloseのSaveとアプリ終了のCancel／Discardを確認した。音響録音・聴取はR0で扱う。合成入力、`verify.py`、保存段階のSGPとハッシュ、WAVとcallback時系列は `local/evidence/gui02-close/` にある。[回帰試験](../../tests/core_tests.cpp) · [原版GUIの照合計画](../plans/original-gui-fidelity-plan.md)
