# UIF-08-32　Farm DemoでNight中にEndを呼び、自然停止を待つ

図43〜45を目視し、Farm Demo実機資料は累計32/39点。Nightの停止と同時にEndingの予約も失われていた動作を修正した。macOSの通常幅と狭い幅で、同じBGNightを参照するStopがNight本体を止めたあと、次のPlay MarkerでEndingが始まり、追加操作なしに自然終了することを確認した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-32/verification.json)

## 原版と実装の根拠

O。図43〜45は464×285 pxの専用窓で、ポインターがNightからEndへ移り、時間経過後もEndにある。停止状態を示す表示は写っていない。本文にはNight開始の約4秒後にEndを要求し、その約9.70秒後まで左右どちらかに絶対振幅0.000001超の標本があり、録音終盤4秒は左右ともゼロとある。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とバイト一致した。元のWindows WAVは今回の環境にない。[図43](../../legacy/windows/docs/analysis/original-gui/figures/farm-43-night-before-natural-end.jpg) · [図44](../../legacy/windows/docs/analysis/original-gui/figures/farm-44-natural-end-click.jpg) · [図45](../../legacy/windows/docs/analysis/original-gui/figures/farm-45-natural-end-later.jpg) · [原版の録音条件](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#end-と停止後の音) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-08-32/reference/windows-reference.sha256)

D・I。配布版の `dmEnding` は `BGNight.Play(PlayEnd+AtMarker+NoCutOff)` に続けて `BGNight.stop(AtImmediate)` を呼ぶ。SDKは演奏中のSegmentにStyle Trackがある場合にEndを合成し、合成した移行Segmentと移行先Segmentの状態を別に返す。ScriptのSegment.Stopは対象の再生インスタンスに作用する。この区別に沿って、Macでは合成したEndingの予約に、Stop直前の演奏元の譜面から求めた次のPlay Markerの出力時刻を保持させた。明示的なTransport Stopはその予約を取り消す。Script DesignerとScript Trackを含む音声書き出しが同じ予約処理を使う。原版のNight本体の停止時刻とEndingの開始時刻は観測資料から特定できていない。[AutoTransition](https://documentation.help/DirectMusic/idirectmusiccomposer8autotransition.htm) · [Segment Timing](https://documentation.help/DirectMusic/segmenttiming.htm) · [ScriptのSegment.Stop](../../local/evidence/ui-fidelity/UIF-08-32/reference/segment.stop.htm) · [再生エンジン](../../modules/engine/src/renderer.cpp) · [書き出しへの接続](../../apps/desktop/src/playback/AudioExport.cpp)

## Releaseでの再生とPCM

L。macOS 15.6.1のReleaseを別プロセスで起動し、配布Projectの各21入力を開いた。ウィンドウは1280×828 ptと900×828 pt、画像は2560×1656 pxと1800×1656 px。Script DesignerのRoutinesでNightを開始し、Introの3.600秒を経てNight本体へ移ったあとにEndを1回呼んだ。修正前はNight本体の停止直後にEndingの予約が取り消され、収録には約1.305秒の残響だけが続いた。修正後はNightの譜面時計が止まったあとに `Script queued: BGNight Ending` が表示され、続いて `Playing BGNight Ending`、自然終了後には `No primary` へ戻った。両幅で最後まで `dmEnding` が選択され、追加の停止操作は行っていない。[修正前の実行直後](../../local/evidence/ui-fidelity/UIF-08-32/baseline/wide-after-end.jpg) · [1280 ptの予約](../../local/evidence/ui-fidelity/UIF-08-32/wide-ending-waiting.jpg) · [900 ptの再生](../../local/evidence/ui-fidelity/UIF-08-32/narrow-ending-playing.jpg) · [900 ptの自然停止](../../local/evidence/ui-fidelity/UIF-08-32/narrow-stopped.jpg) · [実行履歴](../../local/evidence/ui-fidelity/UIF-08-32/narrow-messages.txt)

| 収録で確認した項目 | 1280 pt | 900 pt |
| --- | ---: | ---: |
| Night操作からEnd操作 | 4.287秒 | 4.172秒 |
| Nightの開始からEndingの開始 | 5.400秒 | 5.400秒 |
| Endingの譜面の長さ | 7.200秒 | 7.200秒 |
| 自然終了から最後の非ゼロPCMまで | 1.231秒 | 1.231秒 |
| End操作から最後の非ゼロPCMまでの推定 | 9.543秒 | 9.659秒 |
| 最後の非ゼロPCMからWAVの末尾まで | 4.564秒 | 4.521秒 |

L・D。配布素材からBGNight本体のPlay Marker（2,304 tick、本体開始から1.800秒）を求め、Night停止とEnding起動を別々に指定してオフラインレンダーした。実際の予約を経たCore Audio callbackのステレオWAV（48 kHz、16-bit）は、停止前のNight、停止後の残響、Endingとその余韻を通じてこの対照と最大1 LSB差だった。Ending本体とその余韻は両幅でバイト一致し、DawnからのEndingとは異なるPCMだった。背景なしのEndの先行記録では左右とも全区間が無音。End操作から最後の有音標本までの値は、操作間隔とNight開始に整列したWAVから求めた推定で、原版とは有音判定の閾値と収録経路が異なる。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-32/wide-night-end.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-32/narrow-night-end.wav) · [オフライン対照](../../local/evidence/ui-fidelity/UIF-08-32/render.cpp) · [PCMの照合](../../local/evidence/ui-fidelity/UIF-08-32/verify.py) · [Dawn中のEnd](ui-fidelity-uif-08-28-2026-11-19.md) · [背景なしのEnd](ui-fidelity-uif-08-31-2026-11-19.md)

両幅で各21入力ファイルのSHA-256と更新時刻を保持し、試験用プロセスは通常終了した。Debug／Release CTestは各147件成功。回帰では、折り返し先のPlay Markerでの起動、マーカーがない場合の取消し、待機中のTransport Stopによる取消しを確認した。NightからEndingへの自然停止は修正して受入。原版の専用窓表示、内部の停止・起動時刻、Windows PCMとの直接比較、スピーカー出力の録音と聴取は保留。次は図30・46のFileメニューとExitを照合する。[回帰試験](../../tests/transport_tests.cpp) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-32/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-32/ctest-release.log)
