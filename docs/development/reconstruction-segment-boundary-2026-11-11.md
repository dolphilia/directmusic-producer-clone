# Segment の Boundary 設定と Default 起動

Segment を選び、Properties の `Boundary` で Immediate／Grid／Beat／Barline／Segment End、`Start at Next Play Marker`、`Timing` を編集する。Secondary と Transition の起動欄、SegmentRef の割当欄で `Default` を選ぶと、参照先に保存した設定を使う。SegmentRef は `Segment End` も直接指定できる。

## 形式と起動

- **D／L**。Segment の `segh` のオフセット20にある `dwResolution` に起動設定を保存する。Marker と Timing は個別に変更できる。未編集のビット、拡張ヘッダー、pad、トラックを保持する。SegmentRef の `sgih` では `DMUS_SEGF_DEFAULT` と `DMUS_SEGF_SEGMENTEND` を使う。参照先の既定設定から境界、Marker、対応する埋め込み AudioPath を解決する。[旧 Windows の Boundary 調査記録](../../legacy/windows/docs/analysis/ui-segment-boundary-2026-11-10.md)・[DirectMusic SDK のフラグと Segment Timing](https://documentation.help/DirectMusic/documentation.pdf)・[Segment Timing](https://documentation.help/DirectMusic/segmenttiming.htm)
- **I**。Start at Next Play Marker が有効で、参照元に該当グループの Play Marker があれば、そのうち指定時刻以降の最初の Marker を使う。該当グループに Play Marker がなければ、保存した境界を使う。すでに最後の Marker を過ぎている場合、そのパスの起動は見送る。SegmentRef は参照先の Start から演奏し、手動の Play Marker 起動は既存の Enter Marker の扱いを使う。After Prepare Time は保存し、Mac では再生計画を事前に構成してから予約する。
- **I**。SegmentRef の Segment End は再生中の Primary の最終パスの自然終了時に起動する。Primary がループする間は待機し、同じ参照の再通過では予約を増やさない。参照を発行した入れ子の Secondary が先に終わっても待機を続ける。明示 Stop／Panic と別の Primary への切替で予約を破棄する。WAV は選択した元 Segment の範囲を書き出すため、元 Segment の終端と同時に始まる演奏はその範囲の外になる。
- Align／Valid Start、複数の Primary を積む Queue、Invalidation の再現は残る。取り込んだ高度な境界のビットは保持する。手動起動した別 Secondary スロット内の SegmentRef は、そのスロット内の時計で終端を判定する。Windows Performance の準備時間・レイテンシの再現と音響録音・聴取は今回の検証範囲外。

## macOS での確認

- macOS 15.6.1／arm64。Debug／Release の CTest 各123件、core ASan／UBSan 122件が成功した。`native_default_boundary` で編集・履歴・保存、Play Marker の優先、Beat へのフォールバック、埋め込み AudioPath、WAV の発音位置を検査した。`transport_end_references` で入れ子の発行元が終了した後の予約、2回のループ後の起動、途中開始後の Primary 置換、Panic、callback 内のヒープ確保・解放0件を確認した。
- Release GUI で参照先を Barline から Beat に変更し、Play Marker と After Prepare Time を有効にして保存した。別プロセスで3項目を復元した。保存前後で変化した参照先 Segment のバイトは `dwResolution` のみ。Core Audio callback の2回の演奏は Play Marker まで無音で、各84,000 Wave frame を生成し、終端後は無音だった。手動の Direct Transition でも `Default` を選び、予約待機、参照先への切替、84,000 Wave frame、自然終了を確認した。
- GUI から書き出した48 kHz／16-bit stereo WAV は、288,000フレーム目の開始と、参照先 Start の12,000フレームのオフセットを含め、全384,000フレームが独立計算と int16 誤差0で一致した。別プロセスでの出力とも全バイト一致した。検証用 Project、入力、callback ログと照合スクリプトは `local/evidence/segment-boundary/` にある。
