# UIF-08-27　Farm DemoでNightからPredawn、Dawnへ切り替える

原版の図21・22を目視し、Farm Demo実機資料は累計24/39点。配布版FarmMusicの `AtMarker` を既存のPlay Marker境界へ接続した。macOS Releaseの1280／900 ptで、Night → Predawn → Dawnの両切替とAll Stopを修正して受け入れた。入口のScript Designerは専用窓に対する近似。[照合結果](../../local/evidence/ui-fidelity/UIF-08-27/verification.json)

## 原版資料と配布ファイル

O。図21・22は464×285 pxの専用窓で、ポインターはそれぞれPredawnとDawnにある。本文ではNight中のBird操作に続いてPredawn、Dawn、Endを呼び、各区間に録音信号があった。両切替の正確な時刻と音の内訳は未計測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とバイト一致した。[原版の記録と図21・22](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#背景birdendall-stop) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-08-27/reference/windows-reference.sha256)

D。両ルーチンの配布Sourceは `PlayIntro+AtMarker+NoCutOff` を指定する。独立RIFF読取で、Script Contentの各aliasに対応するSGP名とGUID、100 BPM、各Segmentの `MARK/play` 内の12個のtickを確認した。同じ内容を持つMARKコンテナーが各2個あり、最初の3点は0、2,304、4,608 tickだった。修正前の1280 ptではNightは演奏したが、PredawnとDawnはそれぞれSourceの16行と21行の `AtMarker` 未定義で止まり、Nightが続いた。[修正前のMessage Window](../../local/evidence/ui-fidelity/UIF-08-27/wide-baseline-messages.txt) · [独立RIFF読取](../../local/evidence/ui-fidelity/UIF-08-27/verify.py)

## Scriptと演奏経路

D・I・L。SDK Helpの `AtMarker` は次のmarkerまたはswitch pointを使う。Mac側はScript定数を `0x40` とし、今回のようにPlay Markerがある素材を既存の境界へ接続した。値は別実装reALのScript定数表と一致する。SDK Helpでは、`NoCutoff` は通常のSegment切替で旧音を保持し、Transition flags指定時には適用できない。配布Scriptの組合せを受け付け、`PlayIntro` 時はIntroの指定を適用した。Introを指定しないPrimaryの `NoCutoff` は既存の保持設定を使う。Script DesignerとScript TrackのWAV書き出しは共通の準備処理を通る。[配布SDK Help](../../local/evidence/ui-fidelity/UIF-08-27/reference/segment.play.htm) · [Microsoft SDKのComposeフラグ](https://documentation.help/DirectMusic/dmuscomposefflags.htm) · [reALのScript定数表](https://raw.githubusercontent.com/PlayNeth/reAL/main/src/music/dmscript.c#L845) · [MacのScript再生準備](../../apps/desktop/src/playback/ScriptTrackPlayback.cpp)

## Release実機とWAVの照合

両幅で配布版21ファイルの複製を別プロセスで開き、同じFarmMusicのRoutine一覧からNight、Predawn、Dawn、All Stopを各1回実行した。PredawnとDawnは旧Primaryの発音中に予約され、`Script queued`、`Script intro`、新しいPrimaryの順に表示された。切替元の本体開始から1.800秒のPlay Markerで、同じ演奏回のまま切り替わった。オフライン計測で得た境界とCore Audioの再生位置、48 kHz／16-bitステレオWAVを照合した。[Predawnの予約](../../local/evidence/ui-fidelity/UIF-08-27/wide-predawn-queued.jpg) · [900 ptのDawnのIntro](../../local/evidence/ui-fidelity/UIF-08-27/narrow-dawn-intro.jpg) · [実行履歴](../../local/evidence/ui-fidelity/UIF-08-27/narrow-messages.txt)

| 演奏区間 | NightのIntro開始からの時刻 |
| --- | ---: |
| NightのIntro → 本体 | 0.000 → 3.600秒 |
| PredawnのIntro → 本体 | 5.400 → 9.000秒 |
| DawnのIntro → 本体 | 10.800 → 14.400秒 |

切替を行わない対照は各Play Markerの直前まで同じPCMで、実機の波形は切替する対照と停止まで左右とも最大1 LSB差だった。両幅のPCMはDawn本体の最初の1.500秒までバイト一致した。両切替で旧Primaryの音を強制保持した対照は、境界の最初のサンプルから差があり、Intro中の最大差は5,533／3,865 LSB。配布Scriptの今回の演奏はIntro中にその保持音を含まない。All StopはDawnを終了し、WAV末尾に左右とも1.79秒以上の無音を収録した。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-27/wide-predawn-dawn.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-27/narrow-predawn-dawn.wav) · [オフラインのPlay Marker境界・PCM対照](../../local/evidence/ui-fidelity/UIF-08-27/render.cpp)

両幅で通常終了し、各21入力ファイルのSHA-256・更新時刻を保持した。Debug／Release CTestは各147件成功。Script Trackの回帰で、発音中の旧SegmentからPlay Markerでの切替、Introの有無に応じた保持音の差を確認した。Script評価の回帰では相反する境界指定の拒否も確認した。原版のボタン表示、Play Markerを持たない素材でのswitch pointとフォールバック、原版の切替時刻・保持音・Windows録音との直接比較、スピーカー出力の録音・聴取は保留。次はDawn演奏中のEndを照合する。[回帰試験](../../tests/segment_ref_tests.cpp) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-27/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-27/ctest-release.log) · [計画書](../plans/macos-original-gui-refinement-plan.md)
