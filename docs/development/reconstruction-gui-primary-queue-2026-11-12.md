# GUI-04A 手動Primary Queue

2026-11-12 JST。DirectX SDKは、Primary Queueに入れたSegmentが先行するPrimaryの終了を待つと記している。原版のSEG-12では有限・InfiniteループとBarline停止を観測している。Queueの画面、複数予約と他の切替が競合した場合の扱いはMac側で決めた。[DirectX SDKの起動仕様](https://documentation.help/DirectMusic/idirectmusicperformance8playsegmentex.htm) · [原版のループと境界停止](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md)

## Macでの操作と規則

- Secondary Segment Toolbarの `Transition...` を開き、Destinationと `Append to Primary Queue` を選ぶ。Bridgeも指定できる。Status Barに予約順が表示される。Primary選択欄は、次に手動で再生するときの選択を保持する。
- 現在のPrimaryが有限ループを終えて自然終了したサンプルで先頭の予約へ移る。各予約のBridgeは1回演奏し、目的のSegmentは保存したStartから始める。切替をまたいでElapsedは進み、Offsetは現在のSegmentの位置を示す。
- 待機枠は8件。境界指定Transitionを追加すると、それより前の待機予約を取り消す。その後に追加した予約はTransition先の自然終了を待つ。自然終了時に待機中の手動Queueがあれば、それを先に処理する。Stop、Panic、再スタート、デバイスの再初期化は待機を解除する。
- キューへの追加時に演奏プランを準備する。オーディオcallbackでは準備済みのプランを受け取り、開始と状態通知を行う。ひとつのブロックで複数の短いSegmentが続く場合も、Secondaryが参照するプランをブロック終了後まで保持する。[Transportの実装](../../modules/engine/src/renderer.cpp) · [Transition画面の実装](../../apps/desktop/src/Main.cpp)

## Releaseでの照合

`Queue Study.pro` に、120 BPM・4/4で異なる音高とPChannelを持つ5本の合成Segmentを用意した。48 kHzのCore Audioで演奏し、Hostの2回の反復中にFirstとSecondを順に追加した。SecondにはBridgeを付けた。モニターで4つの演奏対象の発音と連続したTransportを確認し、`Primary Queue.mid` をSMFとして独立に読んだ。変更位置ごとに先行SegmentのNote Offと後続SegmentのNote Onが同じtickにあり、終端tickは89,856だった。

| 演奏対象 | 開始tick | Elapsed | 音高 |
| --- | ---: | ---: | ---: |
| Host（16秒を3周） | 0 | 0.0秒 | 55 |
| First（保存Startは768 ticks） | 73,728 | 48.0秒 | 62 |
| Bridge | 77,568 | 50.5秒 | 67 |
| Second | 80,640 | 52.5秒 | 69 |
| 自然終了 | 89,856 | 58.5秒 | — |

2秒のInfiniteを再生してHostを予約し、周回中に予約が待機していることを確認した。`Stop at Next Measure` を押すと待機表示が消え、Elapsed 10秒の第2小節先頭で停止した。Hostの開始は観測されなかった。入力6ファイルのSHA-256は前後で一致した。合成入力の生成コード、Core Audioの診断、SMF、独立照合スクリプトと結果は `local/evidence/gui04-primary-queue/` にある。

## 回帰と残る照合

Debug／ReleaseのCTest各132件、core ASan／UBSan 131件、core TSanのPrimary Queueとプラン公開の2件が成功した。

`transport_primary_queue` は、有限・Infinite・Bridgeのサンプル位置、先行予約と境界指定Transitionの優先順、待機枠の上限、デバイス初期化、ブロック内の参照保持、Stopとプランの同時公開、callback内のメモリ確保・解放を検査する。[Transportの回帰試験](../../tests/transport_tests.cpp)

保存されたSegment TriggerのPrimary Queueは[後続の実装記録](reconstruction-gui-trigger-queue-2026-11-12.md)に示す。GUI-04BでInvalidationと共有時計を接続し、WAVと仮想Core MIDIで保持音・停止を照合する。今回の出力証拠はReleaseのCore Audio callbackとSMF。音響録音・聴取と物理MIDIは別途確認する。[境界再生の受入条件](../plans/original-gui-fidelity-plan.md#gui-04の区切り)
