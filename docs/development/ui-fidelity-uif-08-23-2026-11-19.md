# UIF-08-23　Farm DemoのBird単独とNight開始

原版の図17・18を目視し、Farm Demo実機資料は累計20/39点。両幅のMacでBird単独の発音と自然終了を根拠付きの近似として受け入れた。配布版Nightの `PlayIntro` での起動は、両幅で再現した非対応のため保留した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-23/verification.json)

## 原版の観測と配布素材

O。図17は背景なしでBirdを押した後、図18はNight開始操作後。各464×285 pxで、ポインターの位置はそれぞれBird、Night。本文はBirdに発音があり、次にNightを押す前の0.7秒が左右とも無音だったと記録する。移行の長さやPatternの切替点は、この2図から判別できない。図と本文のバイト列は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版のBirdとNight](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#背景birdendall-stop) · [照合ハッシュ](../../local/evidence/ui-fidelity/UIF-08-23/reference/windows-reference.sha256)

D。前ケースの配布版 `FarmGameProject` を幅別に複製した。`FarmMusic.spp` の `dmSSBird` は `SSBird.Play(IsSecondary+AtBeat)`、`dmBGNight` の11行目は `BGNight.play(PlayIntro)`。`BGNight.sgp` のStyle Trackは先頭で `FarmGame.stp` を参照し、参照GUIDも一致した。同Styleの `Transition` の装飾値は `0x04`（Intro）。Microsoft SDKのAutoTransitionでは、無音からの移行でも行き先のStyle Trackを使うIntroの合成を定義している。[RIFFとSourceの照合コード](../../local/evidence/ui-fidelity/UIF-08-23/verify.py) · [Microsoft SDKの装飾値](https://learn.microsoft.com/en-gb/previous-versions/ms807636%28v%3Dmsdn.10%29) · [Microsoft SDKのAutoTransition](https://learn.microsoft.com/en-us/previous-versions/ms808986%28v%3Dmsdn.10%29)

## MacでのBirdとNight

L。macOS 15.6.1のReleaseを1280／900 ptで別プロセス起動し、各幅でFarmMusicのルーチンを一覧から1回ずつ呼んだ。Birdでは `Audition: Script: SSBird` が表示され、Primaryを起動せずSecondaryが1件鳴った。48 kHz／256 framesのCore Audio callbackでDLS出力92,863 framesを確認し、自然終了後はSecondary 0と出力ピーク0が1秒以上続いた。両幅のWAVで最初と最後の非ゼロ標本から切り出した127,476フレームのステレオPCMが一致した。[900 ptのBird発音中](../../local/evidence/ui-fidelity/UIF-08-23/narrow-bird-playing.jpg) · [自然終了後の計測](../../local/evidence/ui-fidelity/UIF-08-23/narrow-bird-silence.json)

I・L。続けて配布版Nightを呼ぶと、両幅のMessage Windowに `Line 11: Unsupported Segment.Play flags` が1行出た。Primaryのrunは0、`PlayFlag` は `<Empty>` のままで、PCMは増えなかった。Macは `PlayIntro` の定数を定義しており、Segment.Playの実行段階で拒否する。この移行はR6の残作業に記載されている。[1280 ptの診断](../../local/evidence/ui-fidelity/UIF-08-23/wide-script-messages.txt) · [Playのフラグ検証](../../modules/project/src/script_session.cpp#L645) · [R6のScript実装記録](reconstruction-r6-script-2026-11-11.md)

L。原因の切り分けに、別フォルダーの比較コピーで `BGNight.play(PlayIntro)` を `BGNight.play()` にした。独立RIFF読取で変更はこのSourceの1か所と確認した。両幅で `BGNight` がPrimaryとして発音し、ステータスは `Playing BGNight`、`PlayFlag` は1だった。`dmAllStop` で停止し、Message Windowに `Play BGNight (Primary)` と `Stop BGNight` が各1行出た。WAVでは比較用Nightの冒頭3秒のステレオPCMが一致し、停止後の1秒以上が左右とも無音。Nightの区間でDLS出力カウンターは増えず、音色の比較は保留とした。[比較コピーの準備](../../local/evidence/ui-fidelity/UIF-08-23/prepare_control.py) · [900 ptの比較用Night](../../local/evidence/ui-fidelity/UIF-08-23/narrow-control-night-playing.jpg) · [1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-23/wide-bird-night.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-23/narrow-bird-night.wav)

通常終了後も配布版の各21ファイルのSHA-256と更新時刻が一致した。製品コードは前ケースと同じで、Debug／Releaseの構成・ビルド・CTestは各147件成功した。配布版Nightの受入にはStyle TrackのIntroを演奏してからNight本体へ移る動作の照合が必要。原版録音の直接比較と音響録音・聴取は保留。次は配布版Nightの `PlayIntro` を扱う。[Debug CTest](../../local/evidence/ui-fidelity/UIF-08-23/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-23/ctest-release.log) · [計画書](../plans/macos-original-gui-refinement-plan.md)
