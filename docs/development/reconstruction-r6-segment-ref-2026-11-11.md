# R6-01 SegmentRef の配置と Secondary 再生

2026-11-18追補。以下の「子Segmentは自身のTempoを使う」は当時の推定と実装。原版SEG-14のSSBird単独再生のMIDI値を照合し、Immediateの通常SecondaryもPrimaryの共有テンポで進むよう修正した。過去の検証結果は当時のものとして保持する。[UIF-07-224の修正と再収録](ui-fidelity-uif-07-224-2026-11-18.md)

`Edit → Insert → Track → SegmentRef` でストリップを追加する。空の位置をダブルクリックし、Project 内の Segment または Style の Motif を選ぶ。配置済みの参照をダブルクリックすると再割当できる。Properties で物理時刻、論理時刻、Play Flags を個別に指定する。ドラッグは両時刻を同じ分だけ移動する。Delete と Undo／Redo は文書の履歴を使う。

## 形式と再生

- **D／L**。ネイティブ `LIST segt/lsgl/lseg` に `sgih` と `DMRF` を持ち、Motif は `snam` を使う。新規の参照は対象の GUID を保存し、両文書に保存先があれば相対ファイル名も保存する。編集時に符号付き時刻、ヘッダー拡張、未知の兄弟チャンク、未変更の参照を保持する。不正なイベントは個別に理由を表示する。[DirectX SDK の Segment Trigger Track List](https://documentation.help/DirectMusic/segmenttriggertracklist.htm)・[Segment Item Header](https://documentation.help/DirectMusic/dmusiosegmentitemheader.htm)
- **L／I**。GUID、相対ファイル名、名前で参照を解決し、Project の編集中の版を使う。GUID の重複、ファイルとの不一致、循環、欠落は再生準備で検出する。WAV 書き出しは同じ参照を解決し、参照先のファイルや DLS 素材を出力先に指定した操作を拒否する。[旧 Windows の Segment Trigger 試験](../../legacy/windows/tests/producer/segment_trigger_tests.h)
- **D／I**。Secondary は物理時刻で起動し、Next Grid／Beat／Bar は Track Groups の拍子、Next Play Marker は同じグループの Marker に従う。子 Segment は自身の Start、Tempo、ループ、Band、Wave、Mute、Param を使う。Motif は起動時点の親のテンポと和声を使う。子の再生計画は事前に準備し、callback で親とサンプル単位に合成する。親の自然終了後も直接起動した子は自身の終端まで進み、Stop／Panic は起動済みの参照も止める。シークと親のループでは現在位置から状態を復元する。子のループ・終了では、その子が起動した参照を切り上げる。[DirectX SDK の Playing Segments](https://documentation.help/DirectMusic/playingsegments.htm)
- **I**。1つの再生計画で同時に8件まで再生し、超過は状態欄のツールチップに表示する。Primary 置換、Control Secondary、追加の整列フラグ、子からの外部 MIDI 出力と Lyric 通知、範囲 clipboard は継続する。未対応のフラグは保存し、再生準備で通知する。

## macOS での確認

Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各99件、core ASan／UBSan 98件が成功した。`segment_trigger_codec` はネイティブ形式、UTF-16LE、拡張、時刻編集・履歴と不正項目の保持を検査した。`transport_triggers` は起動フレーム、子の Start とループ、入れ子、親の自然終了、シーク、Panic、同時起動の上限、callback のメモリ確保・解放がないことを検査した。`segment_ref` は編集中の参照先、グループ別の拍境界、欠落・循環・重複、Motif、WAV と外部 DLS の保護を検査した。

- Release GUI で第4拍に子 Segment を置いて第3拍へ移動し、Undo／Redo で時刻を確認した。第7拍に Motif を置いた。別プロセスで再読込し、両イベントの時刻を照合した。独立した RIFF 解析で、親の1536／4608 tick の参照と、子の1536 tick で起動する Motif、対象の GUID と相対ファイル名を確認した。
- 保存後と別プロセスでの復元後に再生した。48 kHz の Core Audio callback で、第3拍の子 Segment、第4拍の子と Motif の合成、第7拍の Motif を確認した。子の Start より前の音符は発音せず、各回とも144,000 DLS frame を生成して終端で無音になった。起動数の超過は0件だった。
- GUI で8拍を48 kHz／16-bit stereo WAV へ書き出した。元 DLS PCM から独立計算した全384,000 frame と一致した。Project と参照素材の SHA-256 は再演奏後も一致した。ログと照合コードは `local/evidence/r6-segment-ref/` にある。

スピーカー出力の録音・聴取と Windows 原版の動的比較は未実施。R6-01 は Primary／Control の SegmentRef と残る起動条件を続ける。

後続の Primary 切替については[Primary切替の実装記録](reconstruction-r6-primary-ref-2026-11-11.md)を参照。
