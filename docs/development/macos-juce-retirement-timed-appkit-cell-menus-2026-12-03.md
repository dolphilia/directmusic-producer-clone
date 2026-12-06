# 縦横Timelineの時刻セルメニュー

Tempo、TimeSig、Lyric、Groove、Signpost、ChordMap参照の時刻セルメニューを共用AppKit窓から提示する。描画と診断は同じReskia面を使い、選択、挿入、Propertiesを既存のTimelineコマンドへ届ける。[時刻セルのメニュー](../../apps/desktop/src/editors/Timeline.cpp) · [縦の入力](../../apps/desktop/src/editors/VerticalSegment.inc)

先行は `175afab1…`。署名済みarm64展開実行ファイルのSHA-256は `cbdd087152b36c5a6b831ed2d904d870cebe864461785ee2a149a1c9c26d952b`、ZIPは `866c2dfce3f61dba2da27d69264f1ecaac79b9b3ea19c3f64e8b24789a5bfb38`。標準160件と比較159件のCTestが通過し、保管先のファイルハッシュとアプリ署名も確認した。[候補](../../local/juce-retirement-dec01/timeline-timed-cell-menu-signed.TuqxNv/sha256) · [保管台帳](../../local/external-storage/juce-retirement-timeline-timed-appkit-cell-menus-2026-12-03.tsv)

- 横Timelineの `Tempo Study.pro`、`Event Track Study.pro`、`S4 Integration.pro` で、右クリックからのEscとPropertiesへの移動を確認した。Tempo 96.50、TimeSigのMeasure 4、Lyricの「歌詞 A」、Groove Level 80を照合し、入力素材を保持した。日本語1×の初回障害からの復旧と、英語2×のTimeSigメニューの診断を確認した。[Tempo](../../local/juce-retirement-dec01/appkit-timed-cells-proof.3xrj_ssj/tempo-ja1-initial/) · [TimeSig](../../local/juce-retirement-dec01/appkit-timed-cells-proof.3xrj_ssj/meter-en2/) · [Lyric](../../local/juce-retirement-dec01/appkit-timed-cells-proof.3xrj_ssj/lyric-en2/) · [Groove](../../local/juce-retirement-dec01/appkit-timed-cells-proof.3xrj_ssj/groove-en2/)
- `Vertical Integration.pro` で縦TempoとTimeSigのセルに別々に挿入し、Esc、Undo／Redo、保存を先行と比較した。独立RIFF検査で両方とも3,072 tickにTempo 120または4/4を確認した。各Projectを別起動して0〜6,144 tickを書き出した。保存SGPと各192,000フレームの48 kHz・16 bitステレオWAVは、いずれも先行と全バイト一致した。SignpostとChordMap参照のメニューによる変更は継続する。[縦Tempo](../../local/juce-retirement-dec01/appkit-timed-cells-proof.3xrj_ssj/candidate-vertical-tempo-en2/) · [縦TimeSig](../../local/juce-retirement-dec01/appkit-timed-cells-proof.3xrj_ssj/candidate-vertical-meter-en2/) · [RIFFとWAV](../../local/juce-retirement-dec01/appkit-timed-cells-proof.3xrj_ssj/timed-cell-output.json)

## SignPostとChordMap参照の追試

候補 `947f7885…` の `S4 Integration.pro` で、横Timelineの空のSignPostセルに挿入し、別の作業コピーで第1小節のChordMap参照を削除した。両方とも取消し、Undo／Redo、保存、別起動を英語2×と日本語1×で確認した。日英の編集後SGPは先行と全バイト一致した。独立RIFF検査で、SignPostは0 tickにGroup Aの1件追加、ChordMap参照は0 tickから1件削除を確認した。範囲0〜6,144 tickの48 kHz・16 bitステレオWAVは192,000フレームで、各187,096フレームに信号があり、先行と全バイト一致した。[日英の操作](../../local/juce-retirement-dec01/appkit-timed-cells-proof.3xrj_ssj/) · [保存とWAVの照合](../../local/juce-retirement-dec01/appkit-timed-cells-proof.3xrj_ssj/harmony-menu-verification.json)

追試を同じ展開候補のPChannel・新規ファイルの資料とともにCT2000X8に保管した。[保管台帳](../../local/external-storage/juce-retirement-pchannel-new-file-modal-2026-12-03.tsv)
