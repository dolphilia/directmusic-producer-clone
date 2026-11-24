# GUI-04B SegmentのInvalidation

2026-11-12 JST。原版のBoundaryページと静的解析に対応する3つの選択肢を、Segment Properties、Segment Trigger、手動Transitionへ追加した。Segmentの `segh` とTriggerの `sgih` には従来のビットを使い、Default起動時は参照先の設定を読む。相反する2ビットを含む既存文書は保存値を保持する。[原版のBoundary観測](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md#boundary-ページ) · [原版のフラグ解析](../../legacy/windows/docs/analysis/ui-segment-boundary-2026-11-10.md) · [DirectX SDKのフラグ仕様](https://documentation.help/DirectMusic/documentation.pdf)

| 選択 | ビット | Macの動作 |
| --- | --- | --- |
| Don't Cut Off | `0x00008000` | 切替前のPrimaryで発音済みのSequence音とWave、開始済みのCC曲線を元の位置から継続する。独立したSecondary枠は継続する |
| Don't Cut Off Secondary Segs | `0x10000000` | Primaryの発音を切替点で解放し、Secondaryの発音を保つ |
| Cut Off (Regenerate Secondary Segs) | `0x00000000` | PrimaryとSecondaryの保持音を解放する。独立した枠と、文書内のPrimary切替で残るSecondaryは同じ位置から後続イベントを処理する |

同じ演奏計画内のPrimary切替とControl Secondaryの開始に適用する。手動の切替でも、現在のPrimaryの保持音と独立したSecondary枠に適用する。Cutでは実行中の曲線に設定されたReset値を送り、Wave固有の `No Invalidate` は保持する。明示的な停止やPanicは継続音も終了する。

開始済みの音を続けるために、元のサンプラー、AudioPath、MIDIの解放に必要な状態を保持する。Rendererごとに継続中の旧Primaryは4件、各旧Primaryが保持するMIDI Noteは256件まで。上限に達した切替では旧PrimaryのSequenceとMIDIを解放し、件数を診断へ残す。継続状態の準備・破棄にcallback内でヒープ確保・解放を行わない。

## Releaseでの照合

合成Project `Invalidation Study.pro` で参照先 `Silent Destination` のBoundaryを `Don't Cut Off` にして保存した。`segh` の変更は `0x8000` の追加だけだった。別プロセスで読み戻し、48 kHzのCore Audioで、同じ音符・CCを持つ3つのSegmentから同じ無音Segmentへ切り替えた。切替点は1.0秒。保持モードは保存されたDefault、他の2モードはTriggerの明示値を使った。

| モード | Primary Note Off | Secondary Note Off | CC11 Reset | 仮想Core MIDIで受信したPrimaryの終了 |
| --- | ---: | ---: | ---: | ---: |
| Don't Cut Off | 4,608 tick | 4,608 tick | 3,840 tick | 3.000秒のNote Off |
| Don't Cut Off Secondary Segs | 1,536 tick | 4,608 tick | 1,536 tick | 1.000秒のAll Sound Off |
| Cut Off (Regenerate Secondary Segs) | 1,536 tick | 1,536 tick | 1,536 tick | 0.999秒のAll Sound Off |

3本のSMFを独立に読み、旧Primaryの後続Note Onが発生せず、Secondaryの後続音は全モードで2秒地点に始まることを確認した。WAVのPCMでは切替直後のPrimary・Secondaryの音高成分を照合した。全体打ち切りは1〜2秒が無音で、その後にSecondaryが再び鳴った。別プロセスの仮想Core MIDI受信機でPrimaryのNote OffまたはAll Sound OffとCC11 Resetの時刻を確認した。保存後のProjectとSGP 5本は演奏・収録後もSHA-256が一致した。検証素材と照合手順は `local/evidence/gui04-invalidation/` にある。

## 回帰と残る照合

Debug／ReleaseのCTest各134件、core ASan／UBSan 133件、対象のcore TSan 3件が成功した。`transport_segment_invalidation` はSequence・CC・Waveの切替サンプル、内部Secondaryと独立枠の切り分け、Stop、別プランの寿命、callback内の確保・解放を検査する。`native_default_boundary` は保存値、Undo、両ビットがある場合の保持、Defaultでの読取を検査した。[Transportの回帰試験](../../tests/transport_tests.cpp) · [文書の回帰試験](../../tests/segment_ref_tests.cpp)

手動切替で旧計画に属する入れ子のSecondary、Style Trackの生成音、独立枠からのControl切替は継続して照合する。仮想MIDIは別PChannelの素材でPrimaryを検証した。物理MIDI機器、音響録音・聴取、共有時計の切替、S2の統合は残る。[境界再生の受入条件](../plans/original-gui-fidelity-plan.md#gui-04の区切り)
