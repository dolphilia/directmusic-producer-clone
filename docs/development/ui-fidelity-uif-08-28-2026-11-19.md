# UIF-08-28　Farm DemoでDawn中にEndを呼ぶ

原版の図23を目視し、Farm Demo実機資料は累計25/39点。配布版FarmMusicのDawn中にEndを呼ぶ経路を実装した。macOS Releaseの1280／900 ptで、次のPlay MarkerまでDawnを続け、DawnのEndingを最後まで再生して自然停止することを確認し、この操作を修正して受け入れた。入口のScript Designerは専用窓に対する近似。[照合結果](../../local/evidence/ui-fidelity/UIF-08-28/verification.json)

## 原版と配布ファイル

O。図23は464×285 pxのFarm Demo専用窓で、ポインターはEnd上にある。原版のDawn中の試行ではEndの要求後5秒を過ぎても録音に音があり、約8.8秒後にNightを再開した。DawnからのEndが単独で自然停止する時刻は原版で未観測。ここではDawn中の試行を対象とした。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のバイト列と一致した。[原版の図23](../../legacy/windows/docs/analysis/original-gui/figures/farm-23-end-after-dawn.jpg) · [原版のEndの観測](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#end-と停止後の音) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-08-28/reference/windows-reference.sha256)

D・L。配布Scriptの `dmEnding` は `BGNight.Play(PlayEnd+AtMarker+NoCutOff)` の直後に `BGNight.stop(AtImmediate)` を実行する。RIFFから `BGDawn.sgp` のStyle参照名とGUID、同じ値を持つ2個のPlay Marker配列、`FarmGame.stp` の `Ending` を照合した。Endingは1/4拍子で12小節、9,216 tick。Dawnの冒頭には0、2,304、4,608 tickのPlay Markerがある。修正前の1280 ptでは、Dawnの途中でEndを押すと41行の `PlayEnd` 未定義が表示され、Dawnが続いた。[修正前のMessage Window](../../local/evidence/ui-fidelity/UIF-08-28/wide-baseline-messages.txt) · [独立RIFF読取](../../local/evidence/ui-fidelity/UIF-08-28/verify.py)

## ScriptからEndingを再生する処理

D・I・L。SDKでは作曲済みの移行Segmentと移行先Segmentが別々に予約される。Macでは `PlayEnd` で現在の材料を参照し、境界位置でのStyle、Groove、和声、Bandを使ってEnd Patternを一度再生する。同じルーチンで直後に同じ移行先を止める場合は、発行前に移行先を取り除き、Endingを独立したPrimaryとして予約する。このケースの停止対象はBGNightで、再生中のBGDawnはPlay Markerまで進む。Transition指定時の `NoCutoff` は前ケースと同じく適用しない。移行先を止める指定がない場合は、Endingの次にその本体を再生する。Script DesignerとScript TrackのWAV書き出しで同じ準備処理を使う。[Microsoft SDKの移行Segment](https://documentation.help/DirectMusic/usingtransitions.htm) · [配布SDK HelpのSegment.Play](../../local/evidence/ui-fidelity/UIF-08-28/reference/segment.play.htm) · [Segment.Stop](../../local/evidence/ui-fidelity/UIF-08-28/reference/segment.stop.htm) · [実装](../../apps/desktop/src/playback/ScriptTrackPlayback.cpp)

## Release実機と左右PCM

L。幅ごとの別プロセスで配布版21ファイルを開き、Night → Predawn → Dawnと進んだ後、Endを1回呼んだ。Dawn本体の0.869／1.019秒の時点で予約状態を採取し、発音中のBGDawnと `Script queued: BGDawn Ending` を同時に確認した。Dawn本体の1.800秒（2,304 tick）で `Playing BGDawn Ending` に変わり、Ending自身の5秒を過ぎても発音があった。7.200秒で自然終了し、Message Windowに `Play BGDawn Ending (Primary)` と `Stop BGNight` が各1件残った。End後の停止操作は行っていない。[1280 ptの予約](../../local/evidence/ui-fidelity/UIF-08-28/wide-ending-queued.jpg) · [900 ptのEnding](../../local/evidence/ui-fidelity/UIF-08-28/narrow-ending-playing.jpg) · [900 ptの実行履歴](../../local/evidence/ui-fidelity/UIF-08-28/narrow-messages.txt)

L・D。48 kHz／16-bitステレオWAVを、配布ファイルからのオフライン演奏およびEndを要求しないDawn対照と照合した。Nightの最初から777,600フレーム（16.200秒）のPlay Marker直前まで、オフラインの両条件のPCMは一致した。境界からEndingの出力に変わり、345,600フレーム後に演奏が自然終了した。収録上の余韻はその後55,440フレーム（1.155秒）まで残り、以後は両幅で左右とも1.919秒以上無音。実機とオフラインは発音全区間で左右とも最大1 LSB差、実機同士はEndingと余韻がバイト一致した。Dawn本体の最初の1.500秒までは前ケースのPCMとも一致した。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-28/wide-dawn-ending.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-28/narrow-dawn-ending.wav) · [比較用レンダー](../../local/evidence/ui-fidelity/UIF-08-28/render.cpp)

両プロセスは通常終了し、各21入力ファイルのSHA-256と更新時刻を保持。Debug／ReleaseのCTestは各147件成功。合成Script TrackではPlay Markerから旧StyleのEnding全体が鳴ること、同じPlayの移行先を止めた場合の無音と、Stop指定がない場合の移行先本体を照合した。原版の自然停止時刻・音の内訳、専用窓の表示、Windows録音との直接比較とスピーカー出力の録音・聴取は保留。背景なしのEnd、移行先と再生中のaliasがどちらもBGNightの条件、別の呼び出しで移行先だけを止める条件は今回の受入範囲外。次は図24のNight再開を照合する。[回帰試験](../../tests/segment_ref_tests.cpp) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-28/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-28/ctest-release.log)
