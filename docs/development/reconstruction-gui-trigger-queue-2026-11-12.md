# GUI-04A 文書に保存したPrimary Queue

2026-11-12 JST。DirectX SDKでは、PrimaryのQueueは先行するPrimaryの終了を待ち、SecondaryのQueueには先行する再生インスタンスを `pFrom` で渡す。Segment Triggerの保存形式には、参照先、時刻、フラグ、Motif名がある。先行するSecondaryのインスタンスを指定する欄がないため、Segment TriggerではPrimaryでQueueを選べる。既存のSecondary＋Queueや、SecondaryのDefaultがQueueに解決される場合は保存値を保持し、必要な先行インスタンスが指定できない旨を通知する。[DirectX SDKの起動仕様](https://documentation.help/DirectMusic/idirectmusicperformance8playsegmentex.htm) · [原版HelpのSegment Trigger画面](../../legacy/windows/docs/analysis/original-gui/seg-14-control-triggers-script.md) · [Segment Triggerの形式実装](../../modules/formats/src/segment_trigger.cpp)

## Macでの規則

- TimelineのSegment Triggerをダブルクリックし、RoleをPrimary、Boundaryを `Primary Queue` にする。Play Flagsは `0x100` で保存する。参照先SegmentのBoundaryを `Primary Queue` にして、Triggerや手動Transitionで `Default` を選ぶ経路も接続した。
- Triggerの時刻で予約し、現在のPrimaryが有限ループを終えたサンプルから先着順に再生する。各参照先のStartを使う。起動元のSecondaryが先に自然終了しても予約は残る。周回中に同じ配置を再度通過した場合は、その配置が待機中なら追加を省く。別の配置は同じ参照先でも順に再生する。
- 手動Transitionと文書の直接切替は以前の文書内予約を取り消す。自然終了の同じサンプルに手動Queueまたは通常のPrimary Segment Endがある場合は、それらを優先する。Stop・Panicで予約を取り消す。再生プランを編集で再構成した場合は現在位置から予約を復元する。復元は現Primaryと現在も演奏中のSecondaryの範囲に限る。
- 予約に使う領域は再生プランの準備時に確保し、callbackでは待機中の配置の判定とFIFOの出し入れを行う。[再生の実装](../../modules/engine/src/renderer.cpp) · [文書からの再生準備](../../apps/desktop/src/playback/SegmentPlayback.cpp)

## Releaseでの編集・保存・再演奏

合成Project `Authored Queue Study.pro` で、最初の配置を `Segment End` から `Primary Queue` に変更した。保存したSGPは最初の `sgih` のPlay Flagsだけが `0x00800000` から `0x100` に変わった。2つ目の `sgih` はDefaultの `0x4000`、参照先 `Second Phrase` の `segh` はQueueと既存ビットを含む `0x120` を保持した。

別プロセスでProjectを開き、48 kHzのCore Audioで `Queue Score` を先頭から再生した。元Segmentの2回の折り返し後、`First Phrase` のStart 768 ticksから演奏し、自然終了後に `Second Phrase` へ切り替わった。SMFを独立に読み、切替tickで前のNote Offと次のNote Onが同じ時刻にあることを確認した。16-bitステレオWAVの左チャンネルから音高と発音順を確認した。

| 演奏対象 | SMF開始tick | Elapsed | 音高 |
| --- | ---: | ---: | ---: |
| Queue Score | 0 | 0秒 | 55 |
| First Phrase | 12,288 | 8.0秒 | 62 |
| Second Phrase | 14,592 | 9.5秒 | 69 |
| 自然終了 | 17,664 | 11.5秒 | — |

演奏WAVは837,632フレーム。再生前の無音、3種類の音高、終了後の無音を独立に読み戻した。保存後のProjectとSGP 3本のSHA-256は再読込と収録の前後で一致した。合成入力、実行ログ、WAV、SMFと独立照合は `local/evidence/gui04-trigger-queue/` にある。

## 回帰と残る照合

Debug／ReleaseのCTest各133件、core ASan／UBSan 132件、対象のcore TSan 3件が成功した。

`native_queued_boundary` は保存・再読込、明示／Default、終了したSecondaryが出した予約、サンプル境界、有限ループの重複抑制、Infinite、Stop at Segment EndとPanic、Secondaryの先行インスタンス未指定時の通知を検査する。GUIの音声証拠はCore Audio callbackと収録ファイル。Invalidation、共有時計の切替、仮想Core MIDIでの統合照合と音響録音・聴取は継続する。[回帰試験](../../tests/segment_ref_tests.cpp) · [境界再生の受入条件](../plans/original-gui-fidelity-plan.md#gui-04の区切り)
