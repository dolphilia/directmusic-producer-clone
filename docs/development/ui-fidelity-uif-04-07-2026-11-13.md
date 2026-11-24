# UIF-04-07 Start atとMusic Timeの有限ループ

## 原版と比較条件

SEG-12「再生開始点と有限ループ」の13画像を確認した。原版はStart atを第2小節にし、Repeat 1にするとMusic Time欄が有効になり、既定のLoop Endは `21:1:1:0`。設定後はLoop Start `2:1:1:0`、Loop End `4:3:1:0`。本文の保存値はStart 3072、端点3072／9984 clocks。編集位置のOffsetは0.875秒。Play From Startは第2小節から進み、96.50 BPMの区間を2回通過し、折り返し1回の後にElapsed 34.100秒で自然終了した。原版のSGPと連続撮影ログはこのチェックアウトにない。[原版の本文と画像](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md#再生開始点と有限ループ) · [比較した13画像](../../local/evidence/ui-fidelity/UIF-04-07/original-contact.png) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-07/original.sha256)

UIF-04-06のReleaseと2文書Projectの複製を使った。Segment1は20小節・48384 ticks、Tempoは120→96.50→120 BPM、拍子は4/4→6/8。原版は96 DPI・1280×752 px。MacはmacOS 15.6.1、子窓最大化、本体1280×828 ptと900×828 pt、Retina 2倍。原版の再生画像にはTransport Optionsが表示される。Macでは基本2段のまま比較し、Play Cursorはオン。[入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-07/input.sha256) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-07/release.sha256)

## 操作と再生

両幅でStart Barの上スピンを押し、LoopタブでRepeat 0の端点欄が無効、Repeat 1で有効になり既定のEnd Barが21になることを確認した。Loop Start Barは上スピン、Loop End Barは数値入力とTab、End Beatは上スピンで設定した。Clock Time LoopingとInfiniteはオフ。保存後、両幅のSegment1は全バイト一致した。変更は `segh` のRepeat・Start・両端点だけで、ProjectのSegment1参照はサイズと更新時刻を更新した。Segment2は一致した。[Loop設定の比較](../../local/evidence/ui-fidelity/UIF-04-07/loop-settings-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-07/observations.json)

両幅でルーラーの第1小節途中に位置線を置いた。停止中のOffsetは1280 ptで0.880秒、900 ptで0.873秒。位置線と第4小節の6/8を確認し、原版と同様にルーラー上に独立したループ端点ハンドルは見えなかった。Play From Startを押すと、両幅で第2小節へ移り、Stop ImmediatelyとStop at Boundaryを表示した。900 ptの画面ではElapsed 4.299秒・Offset 6.299秒から、Elapsed 5.045秒・Offset 2.498秒へ折り返した。その後Elapsed 9.643秒・Offset 7.095秒で、同じ終点を越えた。Macの採取時刻は原版と異なる。[原版と900 ptの再生画面](../../local/evidence/ui-fidelity/UIF-04-07/loop-playback-comparison.png) · [1280 ptの先頭再生](../../local/evidence/ui-fidelity/UIF-04-07/main-playing.jpg)

| 48 kHz Core Audio callback | 1280 pt | 900 pt | 別プロセス |
| --- | --- | --- | --- |
| 最初の採取位置 | 3285 ticks | 3187 ticks | 3187 ticks |
| 折り返し前後の採取位置 | 9733 → 3116 ticks | 9962 → 3361 ticks | 9946 → 3329 ticks |
| 自然終了 | 48384 ticks・34.095125秒 | 同じ | 同じ |

最初の採取のElapsedとOffsetの差は2秒で、開始3072 ticksの計算と1フレーム以内で一致。折り返しは3試行とも1回で、96.50 BPMを両周で確認した。テンポマップからの計算では折り返し4.547563秒、自然終了34.095126秒。自然終了時は第1小節、Offset 0.000秒と緑の再生ボタンへ戻った。非無音フレームは各73,374。通常幅の保存物を別起動してStartと端点を画面で確認し、再演奏後に無変更保存したPRO・SGPも一致した。[通常幅のcallback](../../local/evidence/ui-fidelity/UIF-04-07/main-series.jsonl) · [狭幅のcallback](../../local/evidence/ui-fidelity/UIF-04-07/narrow-series.jsonl) · [別起動のcallback](../../local/evidence/ui-fidelity/UIF-04-07/reopen-series.jsonl) · [保存と時刻の検査](../../local/evidence/ui-fidelity/UIF-04-07/verification.json) · [再保存の照合](../../local/evidence/ui-fidelity/UIF-04-07/resave-check.log)

## 受入と残差

Music Timeの開始・有限ループ・保存復元を現行実装で受入。原版の自然終了の画面との差は約5 ms。原版の右クリックメニューはRealtime Display、Snap To、トラック操作、横ズームの専用構成。Macのルーラーは共通の編集メニューを開く実装で、今回の画面採取にはポップアップ本体が写らなかった。メニュー差はルーラーの照合に引き継ぐ。Macの停止画面には `Loop 1` が残り、Propertiesのタブと枠の外観にも差がある。[Macのメニュー実装](../../apps/desktop/src/editors/Timeline.cpp)

製品コードの変更はない。Release CTest 144件成功。文書SMFは設定前と全バイト一致し、S2の範囲WAV・文書SMFも前回と一致した。今回の有限ループの演奏はCore Audio callbackで検証した。演奏収録と実音の録音・聴取は未実施。[CTest](../../local/evidence/ui-fidelity/UIF-04-07/ctest-release.log) · [Segment1のSMF](../../local/evidence/ui-fidelity/UIF-04-07/segment-midi.sha256) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-04-07/s2.sha256)
