# ChordとChordmapの32グループをAppKitに直接配置

ChordとChordmapのTrack Group Assignmentから埋め込みpeerを外し、既存の共用Flagsと同じAppKit本文で32個のチェックを扱うようにした。最後のグループを解除しようとしたときは確定済みのチェック状態を表示する。既存のグループマスク、履歴、保存処理を使う。[フォーム](../../apps/desktop/src/editors/NativeTimedTrackProperties_mac.mm) · [更新と履歴](../../apps/desktop/src/editors/ProducerProperties.cpp)

受入候補は `156cc5ae87e7797cfbaa6c90037ab842f97424247ad74cca480b7eb2a3737ad6`。展開したarm64実行ファイルを照合し、標準160件、比較159件のCTestが通過した。SequenceのFlagsフォーカスを揃えた比較候補 `7ecfeea4…` も保管対象とした。[候補と保管台帳](../../local/external-storage/juce-retirement-native-chord-track-groups-2026-12-05.tsv)

- `Project2.pro` の `Segment1.sgp` で、ChordmapとChordそれぞれのTrack Group Assignmentを開いた。TabとShift＋Tab、最後のGroup 1の解除拒否、Group 32の押下と解放、Space、Undo／Redoと別起動を確認した。英語2×では両トラックとも32項目のAXと、通常時・フォーカス時・解除拒否後の本文106,288画素が先行と全画素一致した。[Chordmap](../../local/juce-retirement-dec01/appkit-native-chord-track-groups-proof.jJ7DC3/fixed-chordmap-en/) · [Chord](../../local/juce-retirement-dec01/appkit-native-chord-track-groups-proof.jJ7DC3/fixed-chord-en/)
- Chordmapの日本語1×、初回失敗後と2×→1×→2×の描画障害の復旧、診断PNGと保存を確認した。独立RIFF検査でChordmapのオフセット2,220とChordの2,004にある対象 `trkh` のマスクを `0x00000001` から `0x80000001` に更新したこと、他のバイトが同じことを確認した。両方の保存SGPは先行候補と全バイト一致した。[日本語と診断](../../local/juce-retirement-dec01/appkit-native-chord-track-groups-proof.jJ7DC3/fixed-chordmap-ja/) · [RIFF](../../local/juce-retirement-dec01/appkit-native-chord-track-groups-proof.jJ7DC3/fixed-group-riff.txt)
- 共用するSignpostのGroupとActivity、Scriptの無効なグループを再試験した。Signpostで保存した `S4 Integration.pro` の0〜6,144 tickの範囲WAVは48 kHz・192,000フレームで先行と全バイト一致した。Core Audio callbackでDLS生成、再演奏、2回のStop後のピーク0を確認した。[Signpost](../../local/juce-retirement-dec01/appkit-native-chord-track-groups-proof.jJ7DC3/regression-signpost-en/) · [Script](../../local/juce-retirement-dec01/appkit-native-chord-track-groups-proof.jJ7DC3/regression-script-en/) · [音声](../../local/juce-retirement-dec01/appkit-native-chord-track-groups-proof.jJ7DC3/audio/)

物理ディスプレイ間の移動と音響録音・聴取は統合試験へ引き継ぐ。
