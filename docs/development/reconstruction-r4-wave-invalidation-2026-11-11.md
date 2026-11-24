# R4 Wave のループ継続と無効化

Wave Track 窓でイベントを選び、`Ignore Segment Loops` と `No Invalidate` を `Apply Placement` で確定する。Undo／Redo、Project 保存と復元に含まれる。

## 形式と演奏

- **D／L**。イベントヘッダー `waih` の `dwFlags` に `DMUS_WAVEF_IGNORELOOPS`（`0x20`）と `DMUS_WAVEF_NOINVALIDATE`（`0x04`）を保存する。既存のフラグ、論理時刻、参照、拡張バイトと pad を保持する。旧 Windows の Wave 編集も既存フラグを保持していた。[DirectMusic の Wave イベントヘッダー](https://documentation.help/DirectMusic/dmusiowaveitemheader.htm)・[旧 Windows の Wave Track](../../legacy/windows/src/producer/wave_track.cpp)
- **I**。`Ignore Segment Loops` は所有 Segment の周回で、発音済みの Wave を元の PCM 位置と終了時刻から継続する。同じ再生の同じ配置が鳴っている間は、次の周回で重ねて起動しない。`No Invalidate` は周回に加え、Primary の置換や再生中の計画更新で継続する。保護された Wave が発音していた PChannel の音量・パン・エクスプレッションと AudioPath を引き継ぐ。元の PCM が尽きるか配置が終わると発音を終える。
- **I**。100 ns の配置は出力サンプルで長さを進める。音楽時刻の配置は元のテンポ地図で進め、共有テンポが有効な場合はその速度を適用する。独立した再生インスタンスは独立して発音する。明示的な Stop／Panic と再生位置の再指定は継続を打ち切る。切替前の Script 再生 token を停止した場合は、その token の Wave を停止する。Renderer ごとの継続 Wave 上限は64。AudioPath の残響と元の計画は発音・残響の終了まで保持する。

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各119件、core ASan／UBSan 118件が成功した。`transport_wave_invalidation` はサンプル位相、ループ開始の再発音抑制、共有テンポ、SegmentRef の独立ループ、旧 AudioPath の維持、個別停止と Panic、ライブ更新、callback 中の確保・解放0件を確認した。`wave_invalidation` は対象ビットだけの編集、履歴・保存復元、Primary の置換と途中範囲の WAV を照合した。
- Release GUI で2つのフラグを有効にして保存した。保存前後の差分は `waih` の `0x24` のみ。別プロセスで両フラグを復元した。48 kHz の実 Core Audio callback で、2回の周回をまたいで4段階の既知 PCM が順に鳴り、Primary が無音の別 Segment に切り替わった後も最後の段階が続き、元の配置の終了後に無音になったことを確認した。
- フラグ設定前の WAV ではフレーム72,000の Primary 切替で旧 Wave が終わった。設定後は192,000フレームすべてが元 PCM からの独立計算と int16 誤差0で一致し、別プロセスの出力とも全バイト一致した。Project、WAV、callback の記録と独立照合は `local/evidence/r4-wave-invalidation/` にある。音響録音・聴取は未実施。
