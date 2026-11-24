# GUI-04 Style TrackとSegmentRefのMIDI収録

2026-11-12。R3-05の演奏MIDI収録を、Style Trackが生成するPatternとSegmentRefの内部Secondaryへ接続した。ルーティングと和声解決を通った発音を取得し、MIDIの発音元をレンダラー内の演奏ごとに区別する。[先行した演奏MIDI収録](reconstruction-gui-midi-capture-2026-11-12.md)

- 生成Patternの切替、子Segmentのループ・終了、親Segmentの停止で、対象の発音元の保持音とサステインを閉じる。発音後にMuteや再割当が変わっても、Note Offは実際のNote Onと同じPChannel・音高に出す。途中開始で復元した子Segmentの保持音は、カウントインが終わった時点から収録する。[レンダラー](../../modules/engine/src/renderer.cpp)
- Primaryの自然終了後も内部Secondaryが続く場合は、最初に起動した演奏中の内部Secondaryのテンポと拍子へ切り替え、最後の演奏が止まったときに確定する。重なって演奏する各発音元は別のSMFトラックへ保存する。同じMIDI Port・チャンネルで重なる音を外部再生した際の扱いは、受信側の音源に従う。[SMFの収録処理](../../apps/desktop/src/playback/MidiPerformanceCapture.cpp)

## Releaseでの照合

検証用にローカルで再署名したRelease版で `Nested MIDI.pro` を開き、Wave/MIDI Export ToolbarからMIDI収録を待機させた。48 kHzのMacBook Pro内蔵出力で演奏を開始し、Primaryの自然終了後も画面の `SegmentRef x1` と `Capturing MIDI` が続き、子Segmentの終了後に `Captured Nested Performance.mid` に切り替わることを確認した。

| 発音元 | 独立読取したSMFの結果 |
| --- | --- |
| PrimaryのSequence | PChannel 33の音高60を0で開始し、6,144 ticksまで保持。下の2つの演奏と同じPChannel・音高で別トラック |
| Style Trackの生成Pattern | 0／3,072 ticksで発音。3,072 ticksでは前の音のNote Offに続いて次のNote On。6,144 ticksで終了 |
| ループするSegmentRef | 384〜1,152、1,152〜1,920 ticks。ループ境界と終了でNote OffとCC64解除を記録 |
| Primaryより長く続くSegmentRef | 5,376〜7,296 ticks。Primaryが4.000秒で終了した6,144 ticksで120 BPM・4/4から60 BPM・3/4に切り替わり、SMFの終了は換算5.500秒 |

SMFは768 PPQのFormat 1で、指揮用トラック1つと演奏トラック4つ。合成Projectと子文書5ファイルのSHA-256は一致した。素材生成、Core Audioの時系列、SMF、独立検査の `check.py` と `audit.json` は `local/evidence/gui04-nested-midi/` にある。

Debug／ReleaseのCTest各131件、core ASan／UBSan 130件、`midi_performance_capture` のcore TSanが成功した。同ケースで、同一PChannel・音高の独立停止、再割当後にMuteされた生MIDIのNote Off、カウントイン後の子Segmentの保持音復元、Primaryの自然終了後の時計切替を検査する。範囲WAVと文書SMFの既存試験も成功した。今回の実出力確認はCore Audio callbackと収録SMFまで。物理MIDI機器と音響録音・聴取の確認は残る。[回帰試験](../../tests/midi_file_tests.cpp)
