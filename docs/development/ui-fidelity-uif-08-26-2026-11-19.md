# UIF-08-26　Farm DemoでNight中にBirdを重ねる

原版の図20を目視し、Farm Demo実機資料は累計22/39点。macOS Releaseの1280／900 ptで、配布版FarmMusicのNight本体にBirdを1回重ねた。次の拍での起動、Secondaryの自然終了、同じNightの継続、All Stop後の無音を確認し、Script Designer経由を根拠付きの近似として受け入れた。[照合結果](../../local/evidence/ui-fidelity/UIF-08-26/verification.json)

## 原版の観測

O。図20は、Nightの演奏中にBirdを押した後の464×285 pxのFarm Demo専用窓。ポインターはBirdのボタン上にある。本文には押下後も録音に音が続いたとある。混合録音からBird単独の波形を特定する比較と、押下から発音までの時刻の計測は未達。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のバイト列と一致した。[原版の本文と図20](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#背景birdendall-stop) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-08-26/reference/windows-reference.sha256)

## Macでの再生と停止

L。UIF-08-25の配布版21ファイルを幅ごとに複製し、macOS 15.6.1で同じReleaseを別プロセスで起動した。各幅でBird単独、Night単独、Night中のBirdを同じ48 kHz／16-bitステレオWAVへ収録した。Bird単独は自然終了後に無音へ戻った。Night単独と重ね合わせの両方で `dmBGNight` の3.600秒のIntroを経てNight本体に入った。重ね合わせではNight本体開始から約1.3秒で `dmSSBird` を1回呼び、Core Audioの診断で1.493／1.499秒時点の予約1件・再生0件と、2.107秒時点の予約0件・再生1件を確認した。ステータスには `Playing BGNight` と `Audition: Script: SSBird` が同時に表示された。Message Windowにも、各試行で呼んだルーチンが1件ずつ残った。[1280 ptの重ね合わせ](../../local/evidence/ui-fidelity/UIF-08-26/wide-mix-bird-playing.jpg) · [900 ptの重ね合わせ](../../local/evidence/ui-fidelity/UIF-08-26/narrow-mix-bird-playing.jpg) · [900 ptの呼び出し履歴](../../local/evidence/ui-fidelity/UIF-08-26/narrow-message-window.txt)

L・D。単独時と重ね合わせの双方でBirdは92,863フレームのDLS出力を生成した。重ね合わせの自然終了後は、同じNightの起動トークンと再生回数でOffsetと発音が続いた。WAVではBirdによる差分が消えた後の2.187／2.193秒間が、All StopまでNight単独とバイト一致した。All Stop後はPrimaryとSecondaryがともに0件となり、左右とも1.67秒以上の無音を記録した。[1280 ptのBird終了後](../../local/evidence/ui-fidelity/UIF-08-26/wide-mix-night-only.txt) · [1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-26/wide-night-bird.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-26/narrow-night-bird.wav)

## 拍境界とBirdの波形

L・D。配布版のSourceは `SSBird.Play(IsSecondary+AtBeat)` を指定する。配布版ScriptとSegmentを読み込むオフラインの計測で、PrimaryのBeat信号とSecondaryの起動が同じサンプルにあり、Night本体開始から86,400フレーム（1.800秒）だった。DLS処理の最初は起動から14,400フレーム後の2.100秒。両幅のCore Audio診断でも、最初の発音を含む観測の時刻とDLSフレーム増分から、DLS処理の開始は本体の100,800フレーム目（2.100秒）と求まった。[オフラインの計測コード](../../local/evidence/ui-fidelity/UIF-08-26/trace.cpp) · [拍とDLS処理の計測値](../../local/evidence/ui-fidelity/UIF-08-26/trace.json)

L・D。Bird単独の127,476フレームはUIF-08-23の単独PCMとバイト一致した。NightのIntroと本体5秒のPCMもUIF-08-25と一致した。Night単独をMixから差し引いた波形は両幅でバイト一致し、Nightの時計を受けた状態でオフライン出力したBirdの波形と、位置をずらさず左右とも最大1 LSB差で一致した。正規化内積は左右とも0.9999994以上。停止中のBird単独とMix差分を一定の位置だけで揃えた比較では、この精度には達しなかった。[PCMと実機診断の照合コード](../../local/evidence/ui-fidelity/UIF-08-26/verify.py) · [Bird単独の先行記録](ui-fidelity-uif-08-23-2026-11-19.md)

両幅の通常終了後に、各21ファイルのSHA-256と更新時刻が起動前と一致した。製品コードの変更はなく、Debug／Releaseの構成・ビルド・CTestは各147件成功。原版のボタン表示、原版でのBird起動時刻、Windows録音との直接比較、スピーカー出力の録音・聴取は保留。次は図21・22のPredawnとDawnへの切替を照合する。[Debug CTest](../../local/evidence/ui-fidelity/UIF-08-26/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-26/ctest-release.log) · [計画書](../plans/macos-original-gui-refinement-plan.md)
