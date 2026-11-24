# R2：Timeline・PropertiesのRelease回帰（2026-11-11）

[R2の初期検証](reconstruction-r2-2026-11-11.md)で残っていたトラック追加、ルーラー範囲、矩形選択、Info／グループ／ループ、拡大と小さい内部窓を確認した。元の`SequenceWork.pro`と`Melody.sgp`を作業用にコピーし、Apple M1 Pro・macOS 15.6.1でReleaseを起動した。

## 操作と保存結果

- Edit → Insert → TrackからSequence、Tempo、Time Signature、Bandを追加した。既存のTempo 100と3/8拍子に加え、新しいTempo 120、4/4拍子の行を表示した。演奏時の初期Tempoは100のまま。Part 2を選択し、Track Groupsを2、5に変更した。画面のPart表示は16進マスクの`[12]`。
- InfoのAuthorに空白を含む日本語「回帰 検証」を入力した。Subjectへ入力した文字列はEscapeで取り消した。Loopは1:2:0〜2:1:0、Repeat Countは2。保存したSegmentのtick位置は384〜1,152だった。
- Part 1のルーラーをクリックしてカーソルを0に置き、Shift+clickで2,304までの範囲を選んだ。Command+C／VでPart 2へ貼り付け、0・768・1,536 ticksの3音とCC7を得た。2,304 tickの音符は範囲の終端に当たる。矩形選択で貼り付けた3音を選べることを確認した。
- 拡大して水平位置を1,152 tickへスクロールし、内部窓を約575×460 pointへ縮めた。Part 2、選択中の3音、水平位置を保持し、鍵盤側のスクロールも操作できた。画面の拡大・位置変更により文書に変更印は付かなかった。
- 独立RIFF検査で既存4トラックの全バイト一致、新規4トラックの種類・順序、Part 2のマスク0x12とコピーした音符／CCの全バイト、AuthorとSubjectの取消し、ループ、Projectの文書ID・サイズを照合した。別起動で追加Part、3音、Info、ループ設定を確認した。

## 選択切替の修正

音符を選んだ状態でルーラーをShift+clickすると、ルーラー範囲を表示しながらNote Propertiesに元の音符が残り、QuantizeやVelocityの対象にも残っていた。ルーラーから選択を開始するときに音符・CC・イベント等の選択を解除するよう修正した。Sequenceがない文書では、ルーラー範囲だけでDeleteを有効にしない。

修正後のReleaseで、同じ操作の後にNote Propertiesが閉じ、EditのCopy／Cut／Deleteが有効、Quantize／Velocityが無効になることを確認した。再読込後にPart 2を選んで矩形選択すると3音を選べた。最終Debug／ReleaseのCTest各72件が成功した。

## 演奏確認

GUIでカーソルから再生し、追加の反復を確認した。再演奏中にBar Stopを指定すると2:1:0で停止した。Play From Startで再開し、即時Stopも操作した。保存したProjectを最終Releaseの別プロセスで開き、48 kHzのCore Audio callbackで初回7,918非ゼロframes、再開後累計15,836非ゼロframes、2回の停止後peak 0を確認した。音響録音・聴取、原版との新たな動的比較、R7の統合回帰は継続する。

作業コピーと保存物、独立検査`audit.py`、`independent-audit.json`、`transport-gui.jsonl`、`reopened-audio.json`は`local/evidence/r2-timeline-regression/`。
