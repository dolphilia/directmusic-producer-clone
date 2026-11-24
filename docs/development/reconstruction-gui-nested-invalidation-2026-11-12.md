# GUI-04B 手動Primary切替時のSecondaryとStyle

2026-11-12（日本時間）。手動Transitionで演奏中のSegmentRefとStyle Trackを扱う。原版の3つのInvalidationを、同じサンプルレートでの手動切替に適用した。原版資料の区分はBoundaryの撮影とSDKに基づく。入れ子の再開位置、旧Primaryが予約した切替の扱いはMacで採用した規則。[原版Boundaryの観測](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md#boundary-ページ) · [DirectX 9 SDKのInvalidation](https://documentation.help/DirectMusic/documentation.pdf)

| 選択 | 切替時の動作 |
| --- | --- |
| Don't Cut Off | Primaryの発音済みの音と進行中の曲線、Styleが生成済みの音を保持する。SecondaryとそのStyleは現在位置から後続イベントを処理する |
| Don't Cut Off Secondary Segs | PrimaryとそのStyleの保持音を解放し、SecondaryとそのStyleは継続する |
| Cut Off (Regenerate Secondary Segs) | PrimaryとSecondaryの保持音を切替サンプルで解放する。SecondaryとそのStyleは演奏位置を維持し、次のイベントから発音する。Wave固有のNo Invalidateは引き続き適用する |

発音中の旧Styleは予定のNote Offまで進める。PCMが先に尽きた場合も収録中のMIDI Note Offの時刻を保持する。旧Primaryで未発音の音符と旧演奏計画のPrimary切替予約は交代時に終了する。すでに動いているSecondaryの子Secondary起動、Scriptの配送、AudioPathは保持する。Stop／Panicは保持していた発音と経路も終了させる。

子の演奏計画、経路、Scriptの参照を、現在のPrimaryとは別に保持する。callbackをまたぐ回収は既存の参照カウントとブロックの固定を使う。Renderer内で稼働するSecondaryは既存の8枠、Styleの状態は切替前後を合わせて16枠。Bridge終了と切替先の再生中の更新でも、演奏中の旧Secondaryを維持する。

## Releaseでの照合

合成Project `Manual Invalidation.pro` を開き、60 BPM・8/4のStageからLandingへNext Barで切り替えた。切替点は演奏開始から8秒。保持モードは保存済みのDestination Defaultを使い、他の2つはTransitionダイアログで選んだ。PrimaryのSequenceとStyleを左、SecondaryのSequenceとStyleを右に定位させた。

| モード | PrimaryのSequence／Styleの終了 | SecondaryのSequence／Styleの終了 | 仮想Core MIDIでのPrimary |
| --- | ---: | ---: | --- |
| Don't Cut Off | 12秒 | 12秒 | 12.00061秒のNote Off、13.00043秒のCC11 Reset |
| Don't Cut Off Secondary Segs | 8秒 | 12秒 | 8.00028秒のAll Sound OffとCC11 Reset |
| Cut Off (Regenerate Secondary Segs) | 8秒 | 8秒 | 7.99997秒のAll Sound OffとCC11 Reset |

SMFの4つの発音元を独立に読み、全モードでSecondaryの後続Sequenceが14秒で始まり15秒で終わることを確認した。48 kHzのWAVの左右で、最初の発音・解放と右側の再開が計算位置とサンプル単位で一致した。7つの入力ファイルはSHA-256が一致した。Core MIDIはPrimary Sequenceを別プロセスの仮想受信機で確認し、Styleと入れ子のMIDIは演奏SMFで照合した。

Release収録に使ったStyleの後続ノートは、音楽時刻をグリッド番号欄に設定していたためパターンの範囲外だった。切替後のStyle再発音はエンジン試験で確認した。S2用の合成Projectではグリッド番号を直し、共有時計の3文書、手動切替用の文書、切替に重なるWaveを同じ `Transport Study.pro` にまとめた。保存済みのProjectを別プロセスのReleaseで開いて720,000フレームを書き出し、Waveの終了と、14秒地点でSequenceとStyleが発音することをPCMで確認した。

試験の生成コード、照合スクリプト、WAV／SMF、仮想受信機のログは `local/evidence/gui04-nested-invalidation/` にある。最初の試行では予約の確定が第1小節を過ぎたため、後続の3回を比較に使った。統合用の作業コピーは `local/evidence/gui04-s2/input/` にある。

## 回帰と残る受入

`transport_nested_invalidation` は3モード、子のBeat予約、旧AudioPath、Script配送、Bridge、切替先の再生中更新、Panic、短いPCMに対するMIDIの保持を検査した。callback中のヒープ確保・解放は0件。Debug／Release各136件、core ASan／UBSan 135件、対象core TSan 5件を確認した。[回帰試験](../../tests/transport_tests.cpp)

次にS2の統合Projectで、編集・保存・別起動から共有時計の予約と手動切替までを通し、修正したStyleノートとWaveを含むWAV／SMF・仮想Core MIDI・範囲書き出しを照合する。音響録音・聴取と物理MIDI実機も継続項目。[GUI-04Bの受入](../plans/original-gui-fidelity-plan.md#gui-04の区切り)
