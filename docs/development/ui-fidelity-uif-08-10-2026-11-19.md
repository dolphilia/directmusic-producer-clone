# UIF-08-10　停止中と試聴中のMotif操作

macOS Releaseの1280／900 ptで、StylePlayerのMotif単独試聴と主試聴への重ね合わせを修正受入した。主試聴の進捗とStop Preview、Cancel後に戻るSegment、保存済みProjectの各7ファイルを照合した。原版の実機図は累計37/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-10/verification.json)

## 原版資料と比較素材

O。図19・20ではRock IのGuitar Riffを押した後も、主試聴の進捗は0でStopは灰色だった。調査本文はこの区間のWASAPIループバックにRMS 0.07442を記録している。図25・26ではBrassyの操作前後で、主試聴の進捗が32,217から33,439へ進んだ。調査本文では混合音中のBrassyの同定が保留されている。4図と本文のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の収録内容と一致した。[原版のMotifと録音](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#motif-単独と録音) · [4図の一覧](../../local/evidence/ui-fidelity/UIF-08-10/reference/overview.png)

L・D。UIF-08-09の比較用Projectを複製した。保存済みのアレンジは32小節、Rising、Intro／Endオン、Seed 654、Variation 2。既定のHarmony SignalはDLSのpatch 0・pan 0を使う。比較用Motif 4件には、Motif所有Bandのpatch 1・pan 127で鳴る同一の1小節を設定した。120 BPMで、固定ピッチのノートの長さは2,304 tick（1.5秒）。左右の出力で主試聴とMotifを判別した。[前の比較素材](ui-fidelity-uif-08-09-2026-11-19.md) · [Motifの素材生成](../../local/evidence/ui-fidelity/UIF-08-10/fixtures.cpp)

## 実装と操作

I・L。基準版のMotif欄は生成時に使うMotifを選ぶ。修正版はその欄を残し、Style内の先頭4件を名前付きの試聴ボタンにした。既存のStyle試聴処理でMotifのノートとBandを解決し、主試聴と独立したRendererからCore Audio出力へ加える。Motif所有Bandを優先し、所有Bandがない場合はStyleのBandを使う。試聴中は現在位置の和声を渡す。Motif用のRendererは1つとし、別のMotifを押すとその試聴を切り替える。[基準版の画面](../../local/evidence/ui-fidelity/UIF-08-10/wide-baseline-initial.jpg) · [Motifの試聴処理](../../apps/desktop/src/Main.cpp#L7998) · [出力の混合](../../modules/engine/src/audio_player.cpp#L195)

L。両幅でSolo Signalを押すとMotif用の試聴が始まり、2.000秒で自然終了した。その間も主試聴の進捗は0でStop Previewは無効、生成用のMotif欄はNoneを保持した。続いてPlay PreviewからLayer Signalを重ねた。試聴番号は1のまま、Motifの前・演奏中・終了後で、1280 ptは2.645→3.253→4.864秒、900 ptは2.597→3.205→4.811秒と前進した。Stop Previewで主試聴の進捗は0に戻った。[単独試聴](../../local/evidence/ui-fidelity/UIF-08-10/wide-solo-playing.jpg) · [900 ptでの重ね合わせ](../../local/evidence/ui-fidelity/UIF-08-10/narrow-layer-playing.jpg) · [Motif終了後の主試聴](../../local/evidence/ui-fidelity/UIF-08-10/narrow-layer-ended.json)

L。Core Audioの48 kHz／256フレームのcallbackから、16-bitステレオWAVを両幅で収録した。単独区間の左の絶対値ピークは247、右の負ピークは−3,036。重ね合わせでは左のみの区間に続き、両側が同じフレームで閾値500を超える区間が7,948フレーム（約166 ms）あり、右の信号が終わった後も左の主試聴が続いた。Motifの右波形は立ち上がりを揃えると、左の主試聴の音が重なるまで単独版との差が1以内だった。収録ドロップは0件。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-10/wide/motif-study.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-10/narrow/motif-study.wav) · [PCM・画面・保存物の照合コード](../../local/evidence/ui-fidelity/UIF-08-10/verify.py)

L。再びStylePlayerを開き、Short Tailの試聴中にCancelを押した。両幅で自然終了前にMotifが停止し、元のRelative Style Arrangementの編集画面に戻った。本体Primaryと編集カーソルを保持し、通常終了後も各7ファイルのSHA-256と更新時刻が一致した。Debug／ReleaseのビルドとCTest各147件が成功した。[900 ptのCancel後](../../local/evidence/ui-fidelity/UIF-08-10/narrow-cancelled.jpg) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-10/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-10/ctest-release.log)

## 保留と次のケース

原版のボタン配置、進捗の外観、Motifの正確な開始時点とMotif同士の重ね合わせは保留。原版の素材・PCMとの直接比較と、音響録音・聴取は未実施。次は図27〜29で、試聴中にShapeをSongからRisingへ確定した時の再始動を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md) · [原版のShape変更](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#bandmotifshape)
