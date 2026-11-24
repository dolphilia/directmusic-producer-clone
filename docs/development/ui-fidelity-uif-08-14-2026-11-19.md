# UIF-08-14　End切替と試聴の再始動

macOS Releaseの1280／900 ptで、停止中のEndオフと、試聴中のEndオンによる先頭からの再始動を修正して受入。Intro、通常Pattern、末尾のEnd Patternを合成DLSのWAVで照合した。Cancel後の文書保持、保存、別起動の再演奏も確認した。原版のStylePlayer実機図は累計47/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-14/verification.json)

## 原版資料と比較条件

O。図39はRock I／Classical／Electric Buzz、Risingの32小節。Introをオフにした後でEndもオフにし、Stopは灰色、進捗は空だった。図73・75はRumbling Point／minor pedal poin／Custom5、Risingの24小節。試聴中にEndをオンにすると、Introをオンに保ったまま進捗のAX値が14,538から1,166に戻った。両図でStopは有効。3図は247×437 px、96 DPI。図と本文のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作表](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#設定変更と再生位置) · [3図の一覧](../../local/evidence/ui-fidelity/UIF-08-14/reference/overview.png)

D・L。UIF-08-13のProjectを複製し、120 BPMの4/4、Rising、ChordMap C Signal、Seed 654、Variation 2を使った。24小節・Introオン・Endオフが保存済みの初期値。IntroはPChannel 2の右DLS（MIDI 60・768 tick）、通常PatternはPChannel 1の左DLS（MIDI 60・2,304 tick）、Endは同じPChannel 1で別のDLS Region（MIDI 67・768 tick）を鳴らす。macOS 15.6.1、Retina 2×。本体画像は2560×1656／1800×1656 px、StylePlayerは1140×1142 px。1280 ptではTreeから、900 ptではファイル選択から比較用Segmentを開いた。[比較素材の生成](../../local/evidence/ui-fidelity/UIF-08-14/fixtures.cpp) · [900 ptの画面比較](../../local/evidence/ui-fidelity/UIF-08-14/narrow-comparison.jpg)

## 操作と再生

I・L。基準版は試聴中にEndをオンにしても、同じ試聴番号で進捗が増えた。修正版はオンの操作をIntroやShapeと同じ再始動処理に接続し、その試聴で使っている設定からEndを有効にする。停止中はEndの値だけを更新する。試聴中のEndオフはこの原版資料では観測されておらず、Macでは既存どおり次の生成に使う設定とした。[基準版のEndオン](../../local/evidence/ui-fidelity/UIF-08-14/wide-baseline-on.jpg) · [変更箇所](../../apps/desktop/src/Main.cpp#L8096)

L。両幅で停止中に32小節・Introオフに設定し、Endをオンからオフへ切り替えても進捗0とStop Preview無効を保持した。24小節・Introオンの試聴に戻り、1280 ptはクリック、900 ptはTabでEndへ移動してSpaceでオンにした。試聴番号1から2へ移り、経過は1280 ptで7.525→0.464→2.475秒、900 ptで7.632→0.597→2.411秒と進んだ。IntroとStop Preview有効を保持し、両幅で48秒の自然終了後に進捗が0へ戻った。再試行ではEndオン後の試聴中にCancelを押すと停止し、元のSegment、Primaryと編集カーソルを保持した。開き直すとEndオフに戻り、各8ファイルのSHA-256と更新時刻も一致した。[停止中のEndオフ](../../local/evidence/ui-fidelity/UIF-08-14/narrow-idle-end-off.jpg) · [End再始動直後](../../local/evidence/ui-fidelity/UIF-08-14/narrow-end-restart.jpg) · [自然終了](../../local/evidence/ui-fidelity/UIF-08-14/narrow-natural-end.jpg) · [Cancel後](../../local/evidence/ui-fidelity/UIF-08-14/narrow-live-cancelled.jpg)

## 保存・別起動とPCM

L・D。IntroとEndをオンにした24小節をRecomposeし、同じSegmentとProject索引に保存した。両幅のSGPはバイト一致。RIFFで同じGUID、長さ73,728 tick、StyleとChordMap参照を確認した。Recipeのフラグは1→3。Command TrackとSequenceの先頭23小節は一致し、24小節目だけがGrooveからEndへ、MIDI 60・2,304 tickからMIDI 67・768 tickへ変わった。別プロセスで両チェックを復元し、本体のPlay From Startから48秒を再演奏した。終了後も各8ファイルが一致した。[別起動の設定](../../local/evidence/ui-fidelity/UIF-08-14/narrow-reload-recipe.txt) · [RIFF・WAVの照合コード](../../local/evidence/ui-fidelity/UIF-08-14/verify.py)

L。48 kHz／256フレームのCore Audio callbackから16-bitステレオWAVを収録した。再始動後は冒頭に右のIntro、2秒から44秒まで左の通常Patternが22音、その後46秒にEnd Patternが鳴った。末尾の左ピークは3,565で、通常Patternの1,208前後と区別できた。開始位置を揃えると、ライブ再始動と保存済みSegmentの別起動再演奏は、両幅で48秒・2,304,000フレームの左右PCMが完全一致した。収録ドロップ0件。Debug／Releaseの構成、ビルド、CTest各147件が成功した。[1280 ptの切替WAV](../../local/evidence/ui-fidelity/UIF-08-14/wide/end-switch.wav) · [900 ptの別起動WAV](../../local/evidence/ui-fidelity/UIF-08-14/narrow/saved-end.wav) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-14/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-14/ctest-release.log)

## 保留と次のケース

試聴中のEndオフの原版挙動、クリック時のフォーカス枠と進捗バーの外観、原版のPatternとPCMの直接比較、音響録音・聴取は保留。次は図40〜42で、進捗バーを押しても再生位置が飛ばず、Stopで進捗が0に戻る操作を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
