# UIF-08-13　試聴中のIntro切替と再始動

macOS Releaseの1280／900 ptで、試聴中にIntroをオンにすると先頭から再始動し、オフにすると停止するよう修正して受入。クリックとTab／Space、合成DLSのWAV、Cancel後の文書、保存と別起動の再演奏を照合した。原版のStylePlayer実機図は累計44/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-13/verification.json)

## 原版資料と比較条件

O。図37ではRock I／Classical／Electric Buzz、Risingの32小節で、Introをオフにした直後に進捗バーが空になり、Stopが灰色になる。Endはオン。図70と図72ではRumbling Point／minor pedal poin／Custom5、Risingの24小節で、EndオフのままIntroをオンにした。進捗のAX値は24,490から1,129に戻り、調査本文は先頭付近からの再始動を記録している。3図は247×437 px、96 DPI。SHA-256は本文とともに調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作表](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#設定変更と再生位置) · [図36・37・70・72の一覧](../../local/evidence/ui-fidelity/UIF-08-13/reference/overview.png)

D・L。UIF-08-12のProjectを複製した。比較用Styleの通常PatternはPChannel 1の左DLS（patch 0・pan 0）、IntroはPChannel 2の右DLS（patch 1・pan 127）。いずれも各小節の頭のMIDIノート60で、ノートの長さは通常が2,304 tick、Introが768 tick。Motifは空。120 BPMの4/4、Rising、ChordMap C Signal、Seed 654、Variation 2を用いた。主試験は24小節・Endオフ、停止の追加試験は32小節・Endオン。macOS 15.6.1、Retina 2×で、本体画像は2560×1656／1800×1656 px、StylePlayerは1140×1142 px。1280 ptではTreeから、900 ptではファイル選択から同名のSegmentを開いた。[比較素材の生成](../../local/evidence/ui-fidelity/UIF-08-13/fixtures.cpp) · [900 ptの画面比較](../../local/evidence/ui-fidelity/UIF-08-13/narrow-comparison.jpg)

## 操作と再生

I・L。基準版はIntroをオン、オフと切り替えても、同じ試聴番号の進捗が前進した。修正版では、試聴中のオンで現在の試聴条件からIntroを有効にして再生成し、既存の試聴を先頭から開始する処理をShapeと共有した。オフは主試聴を止めて進捗を0へ戻す。停止中のオンは値を更新する。IntroとEndのチェックには共通の `ProducerCheckBox` を使い、Tabで受け取ったフォーカスを表示してSpaceで切り替える。検証中、変更前のReturnは既定のRecompose & Playを実行したため、試験コピーでUndoし、保存物の一致を確認した。最終候補は900 ptでTabとSpaceを使ってIntroをオンにした。[基準版のオン](../../local/evidence/ui-fidelity/UIF-08-13/wide-baseline-on.jpg) · [試聴の処理](../../apps/desktop/src/Main.cpp#L8076) · [共通チェックボックスの適用](../../apps/desktop/src/editors/StylePlayerDialog.h#L37) · [Space前のフォーカス](../../local/evidence/ui-fidelity/UIF-08-13/narrow-before-space-confirmed.txt)

L。試聴番号1でIntroをオンにすると両幅で番号2へ移り、経過は1280 ptで4.699→0.533→2.139秒、900 ptで4.805→0.475→2.288秒と進んだ。Stop Previewは有効だった。オフでは発音中に停止し、Stop Previewが無効、進捗が0になった。32小節・Endオンでも同じ停止を確認した。再度Play Previewで始めた試聴はCancelで止まり、元のSegmentとPrimary、編集カーソルを保持した。開き直すとIntroとEndはオフで24小節に戻り、Cancelまで各8ファイルのSHA-256と更新時刻が一致した。[Intro再始動後](../../local/evidence/ui-fidelity/UIF-08-13/narrow-intro-restart.jpg) · [32小節・Endオンでの停止](../../local/evidence/ui-fidelity/UIF-08-13/narrow-end-on-after-off.jpg) · [Cancel後](../../local/evidence/ui-fidelity/UIF-08-13/narrow-live-cancelled.jpg)

## 保存・別起動とWAV

L・D。Introオン・Endオフの24小節を明示的にRecomposeし、同じSegmentとProject索引に保存した。両幅のSGPはバイト一致した。RIFFでは同じGUIDと長さ73,728 tick、StyleとChordMapの参照を保持し、Recipeのフラグは0→1。Command Trackの先頭はGrooveからIntroへ変わり、Sequenceの先頭はPChannel 1・2,304 tickからPChannel 2・768 tickへ変わった。2小節目以降の音符とCommandは一致した。別プロセスでIntroオンを復元し、本体のPlay From Startで再演奏した。通常終了後も各8ファイルが一致した。[別起動の設定](../../local/evidence/ui-fidelity/UIF-08-13/narrow-reload-recipe.txt) · [RIFFと保存物の照合コード](../../local/evidence/ui-fidelity/UIF-08-13/verify.py)

L。Core Audio callbackの48 kHz／256フレームから16-bitステレオWAVを収録した。両幅で通常Patternの左の3音に続き、再始動したIntroで右の信号（負ピーク−2,269）が出た。2秒後に通常Patternが左に戻り、Introオフの操作で1.5秒の音が途中で止まった。以降は両幅で2秒以上の無音。ライブ切替時と別起動時のIntroを先頭で揃えると、左右28,649フレームが一致した。収録ドロップ0件。Debug／Releaseの構成とビルド、CTest各147件が成功した。[1280 ptの切替WAV](../../local/evidence/ui-fidelity/UIF-08-13/wide/intro-switch.wav) · [900 ptの切替WAV](../../local/evidence/ui-fidelity/UIF-08-13/narrow/intro-switch.wav) · [900 ptの別起動WAV](../../local/evidence/ui-fidelity/UIF-08-13/narrow/saved-intro.wav) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-13/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-13/ctest-release.log)

## 保留と次のケース

原版のIntroオフ直後より先の状態、チェックと進捗バーの外観、原版のPatternとPCMの直接比較、音響録音・聴取は保留。次は図39・73・75で、停止中のEndオフと試聴中のEndオンによる再始動を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
