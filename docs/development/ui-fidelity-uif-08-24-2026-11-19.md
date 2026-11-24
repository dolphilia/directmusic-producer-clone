# UIF-08-24　配布版NightのPlayIntro

前ケースで保留にした図18のNight起動を修正して受け入れた。1280／900 ptの両幅で配布版の `dmBGNight` を実行し、3.600秒のIntroからNight本体へ進み、All Stopで停止した。図18を再照合し、Farm Demo実機資料は累計20/39点。[照合結果](../../local/evidence/ui-fidelity/UIF-08-24/verification.json)

## 参照と実装

O・D。図18は原版のNight開始操作後を示し、音楽上の境界は本文でも計測されていない。前ケースの配布版は `BGNight.play(PlayIntro)` を呼び、`BGNight.sgp` が参照する `FarmGame.stp` にIntroの `Transition` がある。Patternヘッダーは1/4拍子で6小節。配布版の演奏テンポ100 BPMでは6拍が3.600秒になる。[原版の図18](../../legacy/windows/docs/analysis/original-gui/figures/farm-18-night.jpg) · [前ケースの参照照合](ui-fidelity-uif-08-23-2026-11-19.md) · [Microsoft SDKのAutoTransition](https://learn.microsoft.com/en-us/previous-versions/ms808986%28v%3Dmsdn.10%29)

I。`Segment.Play` から `PlayIntro` をPrimaryの実行要求へ渡し、対象SegmentのStartで有効なStyleからIntroを準備する。準備済みStyle Track、Groove、Band、Variationを使い、既存のBridgeから対象SegmentのStartへ進む。複数候補では、最初の該当Style Trackで開始位置のGrooveに最も近いIntroを選び、同順位は記録順とした。Introが解決できない場合は対象Segmentを直接起動する。手動ScriptとScript Trackのライブ再生、Script Trackを含む書き出しで同じ準備処理を使う。イントロ中のAll Stopは同じ起動トークンを取消す。[フラグの解釈](../../modules/project/src/script_session.cpp#L645) · [Introの準備](../../apps/desktop/src/playback/ScriptTrackPlayback.cpp#L56) · [ライブ側の接続](../../apps/desktop/src/Main.cpp#L6989) · [書き出し側の接続](../../apps/desktop/src/playback/AudioExport.cpp#L125)

## Release GUIとWAV

L。macOS 15.6.1のReleaseで配布版のFarmMusicを幅ごとに開き、Sourceを保持したまま `dmBGNight` を実行した。両幅で `Script intro: BGNight` から `Playing BGNight` に変わり、同じ起動トークンでElapsedが連続した。Night本体に入るとOffsetは先頭から進み、`dmAllStop` で無音へ戻った。2回目はIntro開始から0.699／0.757秒で停止し、最初の試行のIntroと同じPCMの先頭部分だけを収録した。本来の切替時刻を過ぎてもNightは始まらず、末尾の4秒以上は左右とも無音だった。収録後は通常のCowもSecondaryとして1回起動し、69,517 framesのWave出力と自然終了を確認した。[900 ptのIntro中](../../local/evidence/ui-fidelity/UIF-08-24/narrow-intro-playing.jpg) · [900 ptのNight本体](../../local/evidence/ui-fidelity/UIF-08-24/narrow-body-playing.jpg) · [1280 ptの呼び出し履歴](../../local/evidence/ui-fidelity/UIF-08-24/wide-messages.txt)

L・D。48 kHz／256 framesのCore AudioからMixを収録した。両幅でIntroの172,800フレームのステレオPCMが一致し、その直後のNightの3秒は、前ケースのIntroなし比較で採取したNightの冒頭3秒とバイト一致した。自然終了前にAll Stopを押した試行もWAVで照合した。配布ファイルは両幅とも通常終了後の各21ファイルでSHA-256と更新時刻が一致した。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-24/wide-night-intro.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-24/narrow-night-intro.wav) · [照合コード](../../local/evidence/ui-fidelity/UIF-08-24/verify.py)

Debug／Releaseの構成・ビルド・CTestは各147件成功した。既存のScript Track回帰に、時刻付きの `PlayIntro` でStyleのフレーズから非ゼロのStartを持つ対象へ進む試験を追加した。同じ演奏の全区間と、Introと本体の境界をまたぐ範囲WAVのPCMが一致した。[Script Trackの試験](../../tests/segment_ref_tests.cpp#L2509) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-24/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-24/ctest-release.log)

原版のIntro候補選択・移行時間・PCMとの直接比較、BGNightの音色と音響録音・聴取は保留。今回のNightのDLS出力は0。Secondary用の `PlayIntro` と他の装飾フラグは引き続き保留。次は図19のNight中のCowを照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
