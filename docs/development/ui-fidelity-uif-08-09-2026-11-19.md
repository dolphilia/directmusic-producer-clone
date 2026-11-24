# UIF-08-09　試聴中のBand変更と再生位置

macOS Releaseの1280／900 ptで、Band一覧を開いている間と、別のBandを確定した後も同じ試聴位置から進む操作を修正受入した。Core AudioのミックスWAVで左右の信号の切替を照合し、明示的な保存と別起動でもRight Signalを確認した。原版のStylePlayer実機図は累計33/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-09/verification.json)

## 原版資料と比較素材

O。図22ではRock I、Boogie、Default、Song、32小節で試聴中。図23はBand一覧を開き、Defaultを選択したままの状態。図24ではElectric Buzzが選択され、進捗が前へ進んでいる。調査本文には12,652→27,573の進捗と、変更前後の録音のRMS 0.09438／0.08730が記録されている。原版の録音からBandごとの音色を同定する作業は保留されている。3図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の収録物とSHA-256が一致した。[原版のBand切替と計測](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#bandmotifshape) · [3図の一覧](../../local/evidence/ui-fidelity/UIF-08-09/reference/overview.png)

L・D。UIF-08-08の32小節のProjectを複製した。Relative Styleの既定BandはHarmony Signalで、実験用DLSのpatch 0・pan 0を使う。Right Signalを同じStyleに追加し、全キーを覆う負値PCMのpatch 1・pan 127を割り当てた。Rising、Chordmap1、Intro／Endオン、Seed 654を保持した。原版の配布素材との直接比較は保留。[比較素材の来歴](ui-fidelity-uif-08-08-2026-11-19.md) · [比較Projectの作成コード](../../local/evidence/ui-fidelity/UIF-08-09/setup.py)

## 一覧・取消し・確定

L・I。基準版では試聴中のBand欄をRight Signalへ変更できた。試聴素材を更新する処理はPlay Previewなどの明示的な開始に結び付いていた。修正版は試聴中のアレンジの設定から選択したBandに差し替え、既存のRenderPlan更新経路で試聴位置を引き継ぐ。Lengthなど他の未確定入力は次の再生成に使う。保存済みアレンジをLength 0のまま試聴する経路など、試聴用の生成設定を持たない場合のライブ切替は保留。[基準版のBand選択](../../local/evidence/ui-fidelity/UIF-08-09/wide-baseline-band-selected.txt) · [Band更新](../../apps/desktop/src/Main.cpp#L8043) · [試聴のRenderPlan更新](../../modules/engine/src/audio_player.cpp#L378)

L。両幅で試聴番号1のまま、一覧を開いている間も経過とクロックが進んだ。下矢印の後にEscapeで閉じるとHarmony Signalを保持した。開き直し、下矢印とReturnでRight Signalを確定。1280 ptでは確定前後が7.792→8.192秒、900 ptでは8.011→8.411秒だった。Length欄の下書きを48にしても、進捗は再生中の32小節・64秒を基準に進んだ。試聴中の本体Primaryは停止を保持。Cancel後は同じ編集中のSegmentに戻り、各7ファイルの内容と更新時刻が一致した。ポップアップ本体は採取画像の外に出るため、開閉はAXの状態とキーの結果を使って確認した。[一覧を開いた状態](../../local/evidence/ui-fidelity/UIF-08-09/narrow-menu-open.txt) · [Escape後](../../local/evidence/ui-fidelity/UIF-08-09/narrow-menu-cancel.txt) · [確定直後](../../local/evidence/ui-fidelity/UIF-08-09/narrow-band-confirmed.jpg)

L。Core Audioのミックスを48 kHz・16-bitステレオのWAVへ収録した。両幅でEscapeによる取消し後も左優勢の信号があり、確定後に右で負値の信号が出た。左右の絶対値ピークは切替前が3,951／234、切替後が151／2,532。保存して別起動したWAVは右で同じ−2,532を記録し、左は151以下だった。原版の波形との直接比較、切替時の持続音・残響の処理、音響録音と聴取は保留。[1280 ptのライブWAV](../../local/evidence/ui-fidelity/UIF-08-09/wide/live-band.wav) · [900 ptのライブWAV](../../local/evidence/ui-fidelity/UIF-08-09/narrow/live-band.wav) · [900 ptの別起動WAV](../../local/evidence/ui-fidelity/UIF-08-09/narrow/reopened-band.wav)

## 文書の保存と別起動

L。Cancel後に開き直すと32小節とHarmony Signalが戻った。Right Signalを選び、文書のRecomposeで同じGUIDへ保存した。RIFFの独立読取では、RecipeはBand index 1、Band Trackはpatch 1／pan 127、他のトラックと参照は同一だった。両幅のSegmentはバイト一致し、新規文書の追加はなく、既存SegmentとProject索引の2ファイルだけが変わった。両幅で別起動後の選択とWAV、無変更終了後の保存物を確認した。Debug／ReleaseのCTestは各147件成功。次は図19・20・25・26で、停止中と試聴中のMotif操作を照合する。[別起動の設定](../../local/evidence/ui-fidelity/UIF-08-09/narrow-reload-recipe.txt) · [RIFF・WAVの照合コード](../../local/evidence/ui-fidelity/UIF-08-09/verify.py) · [計画書](../plans/macos-original-gui-refinement-plan.md)
