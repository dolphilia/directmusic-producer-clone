# UIF-08-11　試聴中のShape変更と再始動

macOS Releaseの1280／900 ptで、StylePlayerの試聴中にShapeをSongからRisingへ確定すると先頭から再生し直すよう修正して受入。EscapeではSongと再生位置を保ち、Cancelでは元のSegmentへ戻った。合成DLSのWAV、明示保存、別起動での再演奏も照合した。原版のStylePlayer実機図は累計40/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-11/verification.json)

## 原版資料と比較条件

O。図27のRock I／Boogie／Electric Buzzは、Songの再生中にShape一覧を開き、9候補とSongの選択を表示する。図28でRisingを確定するとフォーカスがShapeに戻り、進捗は先頭付近に戻る。図29ではRisingの進捗が前進する。原版のAX値は38,881→136→7,805。IntroとEndはオンで、Lengthは32小節。3図は247×437 px、96 DPI。図と本文のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版のShape変更](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#bandmotifshape) · [3図の一覧](../../local/evidence/ui-fidelity/UIF-08-11/reference/overview.png)

D・L。UIF-08-10のProjectから比較素材を用意した。Tempo 120 BPMの4/4、32小節、Intro／Endオン、Variation 2、Seed 654、Chordmap1で、Harmony / Command TemplateはNoneとした。Groove 0〜24はPChannel 2の右DLS（patch 1・pan 127）、25〜100はPChannel 1の左DLS（patch 0・pan 0）に割り当て、各小節の先頭に384 tickの信号を置いた。比較前にSongを生成して保存した。macOS 15.6.1、Retina 2×。本体画像は2560×1656／1800×1656 px、StylePlayerダイアログは1140×1142 px。1280 ptはProject Tree、900 ptはファイル選択から同じProject内のSegmentを開いた。[比較素材の生成](../../local/evidence/ui-fidelity/UIF-08-11/fixtures.cpp) · [900 ptの画面比較](../../local/evidence/ui-fidelity/UIF-08-11/narrow-comparison.jpg)

## 確定と取消し

I・L。変更前のMacはShape欄がRisingになっても、試聴番号1のSongを同じ位置から続けた。修正版では主試聴中のShape確定を再生成に結び付けた。その試聴に使ったStyle、ChordMap、Band、長さなどを引き継ぎ、Shapeだけ差し替えて既存の試聴開始処理で先頭へ戻る。標準幅ではLength 0から保存済みアレンジを試聴した場合も、保存済みの入力を用いて再始動した。主試聴が停止中のShape変更は値を更新する。[変更前にRisingを確定した状態](../../local/evidence/ui-fidelity/UIF-08-11/wide-baseline-rising.json) · [修正箇所](../../apps/desktop/src/Main.cpp#L8076) · [差分](../../local/evidence/ui-fidelity/UIF-08-11/changes.patch)

L。両幅でShape一覧を開き、上矢印の後にEscapeで閉じた。SongとShapeのフォーカスを保持し、試聴番号1の再生位置が前進した。開き直して上矢印とReturnでRisingを確定すると試聴番号2に移行した。確定直前・直後・再始動後の経過は、1280 ptで7.088→0.421→3.232秒、900 ptで6.992→0.432→3.248秒。両幅でStop Previewは有効のまま、新しい進捗が前進した。Cancelで主試聴が停止し、元のSegment、本体Primary、編集カーソルを保持した。StylePlayerを開き直すとSongが復元され、各7ファイルのSHA-256と更新時刻も一致した。Macの一覧は採取したダイアログ画像とAXツリーに候補が写らず、開閉はクリックとキー入力、その後のフォーカスと値で確認した。[Escape後のAX](../../local/evidence/ui-fidelity/UIF-08-11/narrow-shape-escaped.txt) · [Rising確定直後](../../local/evidence/ui-fidelity/UIF-08-11/narrow-rising-restart.jpg) · [Cancel後](../../local/evidence/ui-fidelity/UIF-08-11/narrow-cancelled.jpg)

## 保存・別起動・PCM

L・D。両幅で明示的にRisingをRecomposeして同じSegmentへ保存し、終了時にProject索引を保存した。保存SGPは両幅でバイト一致。RIFFを独立に読むと同じGUID、32小節（98,304 tick）、Seed 654、Intro／Endオン、同じStyleとChordMap参照だった。RecipeのShape値は8→7。Command Trackの最初の4小節はGroove 20・21・23・25で、SequenceはPChannel 2・2・2・1を記録した。SGPとProject索引だけが変わり、別プロセスの起動後と終了後も7ファイルが一致した。[別起動時のRising](../../local/evidence/ui-fidelity/UIF-08-11/narrow-reload-recipe.txt) · [RIFFと保存物の照合コード](../../local/evidence/ui-fidelity/UIF-08-11/verify.py)

L。Core Audio callbackの48 kHz／256フレームから16-bitステレオWAVを収録し、両幅でSongの左の4音に続き、再始動したRisingの右の2音を検出した。保存したSegmentは別起動後に本体のPlay From Startで再生し、0・2・4秒の右、6秒の左を確認した。位置を揃えると、ライブ切替時と別起動時の最初の右2音は各14,813フレームの左右PCMが完全一致した。収録ドロップは0件。Debug／Releaseの構成、ビルド、CTest各147件が成功した。[1280 ptの切替WAV](../../local/evidence/ui-fidelity/UIF-08-11/wide/shape-switch.wav) · [900 ptの切替WAV](../../local/evidence/ui-fidelity/UIF-08-11/narrow/shape-switch.wav) · [900 ptの別起動WAV](../../local/evidence/ui-fidelity/UIF-08-11/narrow/saved-rising.wav) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-11/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-11/ctest-release.log)

## 保留と次のケース

一覧と進捗バーの外観、原版のShapeごとのGroove推移・素材とPCMの直接比較、音響録音・聴取は保留。次は図36を起点に、停止中にChordMapを変更したときの自動試聴を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md) · [原版のChordMap変更](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#設定変更と再生位置)
