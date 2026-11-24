# UIF-08-12　停止中のChordMap変更と試聴開始

macOS Releaseの1280／900 ptで、停止中に別のChordMapを確定すると自動で試聴が始まるよう修正して受入。Escapeでは元の選択と停止を保持した。Cancel後の文書と保存物、明示保存したSegmentの別起動と再演奏を照合した。原版のStylePlayer実機図は累計41/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-12/verification.json)

## 原版資料と比較条件

O。操作表では、停止中にChordMapをBoogieからClassicalへ変更すると進捗のAX値が0から4,078に増え、Stopが有効になった。図36はRock I、Classical、Electric Buzz、Rising、32小節、Intro／Endオンで進捗が出た状態。ChordMap欄にフォーカスがあり、ポインターはBand欄にある。図は247×437 px、96 DPI。図と本文のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の収録内容と一致した。[原版の操作表](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#設定変更と再生位置) · [図36](../../legacy/windows/docs/analysis/original-gui/figures/sp-36-before-intro.jpg)

D・L。UIF-08-11のProjectを使い、C SignalとG Signalの2つのChordMapを用意した。各MapはそれぞれCまたはGの節点を4拍ごとに反復する。Styleには各小節の頭で和声に追従する384 tickの音を1音ずつ置き、同じPChannel 1とBand、DLS patch 0で鳴らした。DLSのMIDIノート60と67は、それぞれPCMの8,192と24,576を持つRegionに対応する。比較前にC Signalを参照する32小節のSegmentを生成した。120 BPM、4/4、Rising、Intro／Endオン、Seed 654、Variation 2。macOS 15.6.1、Retina 2×で、本体画像は2560×1656／1800×1656 px、StylePlayerは両幅とも1140×1142 px。1280 ptはTreeから、900 ptはファイル選択から同じ名前のSegmentを開いた。[比較素材の生成](../../local/evidence/ui-fidelity/UIF-08-12/fixtures.cpp) · [900 ptの画面比較](../../local/evidence/ui-fidelity/UIF-08-12/narrow-comparison.jpg)

## 選択、試聴、取消し

I・L。基準版はG Signalを選んでも進捗0のままでStop Previewは無効だった。修正版は、主試聴が停止中に具体的なChordMapの選択が変わったとき、有効なLengthから既存の試聴処理で生成して再生する。MacのNoneとLength 0では自動開始を省く。標準幅で同じMapの再選択、None、Length 0で別のMapを確定した場合に停止を確認した。[変更前のG Signal選択](../../local/evidence/ui-fidelity/UIF-08-12/wide-baseline-confirmed.jpg) · [設定処理](../../apps/desktop/src/Main.cpp#L8106) · [Length 0でのMap選択](../../local/evidence/ui-fidelity/UIF-08-12/wide-reload-zero-selected.txt)

L。両幅で一覧を開き、下矢印の後にEscapeで閉じるとC SignalとChordMapのフォーカスを保持し、進捗0、Stop Preview無効のままだった。開き直して下矢印とReturnでG Signalを確定すると、同じ欄にフォーカスが戻り、Play Previewを押さずに試聴番号1が始まった。最初の採取から次の採取まで、経過は1280 ptで0.592→2.603秒、900 ptで0.485→2.693秒と進み、Stop Previewは有効だった。Cancelで試聴が止まり、元のSegmentと編集カーソルを保持した。StylePlayerを開き直すとC Signalに戻り、Stop Previewを押すと明示的に始めたCの試聴も止まった。Cancelまで各8ファイルのSHA-256と更新時刻が一致した。Macのポップアップ本体は採取範囲外で、操作結果とAXのフォーカスから開閉を照合した。[Escape後の状態](../../local/evidence/ui-fidelity/UIF-08-12/narrow-map-escaped.txt) · [開始直後](../../local/evidence/ui-fidelity/UIF-08-12/narrow-g-started.jpg) · [Cancel後](../../local/evidence/ui-fidelity/UIF-08-12/narrow-cancelled.jpg)

## 保存と再演奏

L・D。G Signalを明示的にRecomposeし、同じSegmentとProject索引に保存した。保存SGPは両幅でバイト一致。独立したRIFF読取では、同じGUID、32小節（98,304 tick）、Seed 654、Rising、Intro／Endオンを保持した。RecipeとChordMap TrackはG SignalのGUIDを参照し、Chord TrackとSequenceが新しい和声を反映した。Sequenceの全32音はMIDIノート60から67へ変わり、PChannelと時刻・長さは一致した。保存で変わったのはSGPとProject索引の2ファイル。別プロセスで開いてG Signalと停止状態を確認し、本体Play From Startから再演奏した後も各8ファイルが一致した。[900 ptの別起動Recipe](../../local/evidence/ui-fidelity/UIF-08-12/narrow-reload-recipe.txt) · [RIFF・保存物・PCMの照合コード](../../local/evidence/ui-fidelity/UIF-08-12/verify.py)

L。Core Audio callbackは48 kHz／256フレーム。16-bitステレオWAVの先頭は無音で、G Signalの確定で左のピーク3,357の信号が2秒間隔で出た。Cancel後に明示試聴したC Signalの左ピークは1,122。自動試聴と別起動再演奏の最初のGの2音は、両幅で各18,271フレームの左右PCMが一致した。収録ドロップは0件。Debug／Releaseの構成、ビルド、CTest各147件が成功した。[1280 ptの切替WAV](../../local/evidence/ui-fidelity/UIF-08-12/wide/map-switch.wav) · [900 ptの別起動WAV](../../local/evidence/ui-fidelity/UIF-08-12/narrow/saved-g.wav) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-12/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-12/ctest-release.log)

## 保留と次のケース

ポップアップと進捗バーの外観、試聴中にChordMapを変更した場合の原版動作、原版の和声とPCMの直接比較、音響録音・聴取は保留。次は図37・70・72で、試聴中のIntro切替と再始動を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
