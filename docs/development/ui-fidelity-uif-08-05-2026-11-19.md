# UIF-08-05　Style一覧でのHomeとEscape

macOS Releaseの1280／900 ptで、Style一覧を開いたままHomeで先頭を選び、Escape後もそのStyleと依存項目が残る操作を修正受入した。手動指定のChordMapと停止状態を保持した。原版のStylePlayer実機図は今回の2点を含め累計12/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-05/verification.json)

## 原版資料と比較条件

O。図81はStyle一覧の先頭に20th C. Choraleの選択色が付いた状態。図83はEscapeで閉じた後も20th C. Chorale、classical colors、Default、4枠のMotifが表示され、Rising・24小節・Intro／Endオンの状態でStopが有効、進捗バーが進んでいる。Homeの直前が停止中のRumbling Pointだったことと、一覧が開いている時点で依存項目と演奏が切り替わったことは調査本文を参照した。本文と2図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の収録物とSHA-256が一致した。[原版のキーボード選択](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#キーボードで選択した場合) · [原版の2図](../../local/evidence/ui-fidelity/UIF-08-05/reference/overview.png)

L・D。UIF-08-04の合成Projectを幅ごとに複製し、停止中のExternalを編集対象にした。Studio CompactはCompact KitのみでMotifは0件。先頭のRelative Styleは既定BandのDefaultと4件のMotifを持つ。自動選択との違いを測るためにAlternate Mapを手動指定し、Rising・24小節・Intro／Endオンに揃えた。[前回の比較素材](ui-fidelity-uif-08-04-2026-11-19.md#原版資料と比較project) · [幅別の準備](../../local/evidence/ui-fidelity/UIF-08-05/setup.py)

## 一覧の内外と確定操作

L・I。基準版では一覧を開いてHomeを押しても、Studio CompactとCompact Kit、無効のNo Motifが残り、EscapeとReturnのどちらで閉じても同じ値だった。修正版はStyleのポップアップだけでHomeを受け、既存のメニュー項目のフォーカス操作を使って先頭を表示し、Styleの選択通知でBand／Motif欄を更新する。キーボードの確定・取消しは既存のメニューを使う。[基準版のHome直後](../../local/evidence/ui-fidelity/UIF-08-05/wide-baseline-home.jpg) · [実装](../../apps/desktop/src/editors/StylePlayerDialog.cpp#L6)

L。両幅で、一覧を開いたままStyleがRelative Style、BandがDefault、Motifが選択可能なNoneになった。開いている間は撮影範囲にポップアップ本体が含まれなかったため、背面の4欄を画像で照合し、Home後の下矢印とReturnで2番目を選べることから先頭への移動を確認した。Escapeだけ、またはReturnだけで一覧を閉じた場合はRelative Styleが残った。Home後に下矢印を押すと、EscapeではRelative Styleが残り、ReturnではStudio Compactに戻った。畳んだ後のフォーカスはStyle、続くTabはChordMap。Alternate Map、Rising、24小節、Intro／Endオンは保持した。[900 ptのHome直前](../../local/evidence/ui-fidelity/UIF-08-05/narrow-popup-before-home.jpg) · [Home直後](../../local/evidence/ui-fidelity/UIF-08-05/narrow-popup-home.jpg) · [Escape後](../../local/evidence/ui-fidelity/UIF-08-05/narrow-home-escape.txt) · [下矢印とReturn後](../../local/evidence/ui-fidelity/UIF-08-05/narrow-home-down-enter.txt)

L。両幅でCancel後は同じ停止中のExternalへ戻り、本体のAX、各10ファイルのSHA-256と更新時刻が一致した。48 kHz／256 framesのCore Audio callbackが進み、一覧操作ではTransport起動と非ゼロ出力が0だった。[Cancel後](../../local/evidence/ui-fidelity/UIF-08-05/narrow-closed.txt) · [Home操作のcallback](../../local/evidence/ui-fidelity/UIF-08-05/narrow-popup-home.json)

## 長い一覧と手動試聴

L。UIF-08-03のStyle 65件のProjectを別に複製した。末尾のRelative Styleを起点にHomeからEscapeで先頭のQA Style 1、Home後の下矢印とReturnでQA Style 2を確認した。QA Style 1をHomeで選んでからCompose & Playを実行すると、一時SegmentのQA Home PlaybackでTransportが1回始動した。即時停止時は10.027秒、DLS 66,000 frames、非ゼロ出力443,408 frames。終了時に一時生成を破棄し、97ファイルの内容と更新時刻を保持した。Debug／ReleaseのビルドとCTest各147件が成功した。[65件の一覧素材](ui-fidelity-uif-08-03-2026-11-19.md) · [先頭の確定](../../local/evidence/ui-fidelity/UIF-08-05/long-home-escape.txt) · [手動試聴中](../../local/evidence/ui-fidelity/UIF-08-05/long-playing.txt) · [即時停止のcallback](../../local/evidence/ui-fidelity/UIF-08-05/long-stopped.json)

原版のChordMap自動選択、Home時の自動試聴と4枠のMotif試聴、ポップアップの選択装飾、音響録音・聴取は保留。次は図13・15〜18でLengthの選択、12→32の入力とTab、再生・停止の状態を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
