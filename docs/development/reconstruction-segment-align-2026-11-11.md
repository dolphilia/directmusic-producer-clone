# Segment の Align と Valid Start

Segment Properties の `Boundary` で `Align to Beat`、`Align to Barline`、`Align to Segment` を選び、`Valid Start` を設定する。手動 Secondary と Transition の `Default` は参照先の設定を使う。SegmentRef の割当では `Default` と、配置ごとの Align／Valid Start を選べる。

## 保存と演奏

- **D／L**。Align と基準の Beat／Measure／Segment End、Valid Start の Tick／Grid／Beat／Measure をネイティブの `segh.dwResolution` または `sgih.dwPlayFlags` に保存する。Valid Start のビットがない状態は `By Boundary` と表示する。Segment Properties で Align を選ぶと Play Marker のチェックを解除し、Align を外すと Valid Start のビットを解除する。既存データに Align と Marker が併存する場合は、起動時に直前の Play Marker を優先する。[旧 Windows の Boundary 調査記録](../../legacy/windows/docs/analysis/ui-segment-boundary-2026-11-10.md)・[DirectMusic SDK の Segment Timing](https://documentation.help/DirectMusic/segmenttiming.htm)
- **D／I**。現在位置から直前の拍／小節、または参照元の保存済み Start までの距離を、参照先の Start に加える。参照先の拍子と Valid Start から進入位置を決め、該当グループにそれより早い有効な Enter Marker があれば使う。参照先の時間軸で待つ tick 数を元の時計に換算する。`By Boundary` で先行する Enter Marker が見つからない拍／小節指定は、参照元の次の境界で参照先 Start から演奏する。
- **I**。SegmentRef は準備時に所有 Segment の時刻・Track Groups に対応する拍子から進入位置を解決する。手動起動は callback の実際の Primary 位置と、有効なら Control Secondary の拍子で計算する。Align で重ねた Secondary の音楽時刻は、重なっている間は Primary 側の有効テンポを使う。WAV の途中範囲は先行区間から計算し、Wave の実時間と音楽時刻を保持する。
- SegmentRef の事前解決は、演奏途中で入れ替わった Control Secondary の拍子による再整列を含まない。Motif の Variation Switch Point は Enter Marker として未接続。Bridge を選んだ手動 Transition は解決した時刻に Bridge を始め、Bridge 終了後に解決済みの位置から参照先を演奏する。この組合せの原版比較、任意シーク時の共有時計履歴の復元、Queue と Invalidation は残る。

## macOS での確認

- macOS 15.6.1／arm64。Debug／Release の CTest 各125件、core ASan／UBSan 124件が成功した。`native_aligned_boundary` はネイティブの保存・履歴・再読込、Align to Segment、Play Marker、参照先の Grid／Beat、Track Groups、WAV の途中範囲を検証した。`transport_aligned_launches` は Direct Transition、手動 Secondary、Control Secondary の拍子、起動後のテンポ変化、予約取消し、callback 内のヒープ確保・解放0件を確認した。
- Release GUI で Align to Barline／Valid Start Beat を設定し、別プロセスで復元した。保存前後の参照先 Segment は `dwResolution` だけが変化した。2回の Core Audio 再生で各75,500 Wave frame を確認し、手動 Secondary の `Default` も演奏中に起動できた。
- 48 kHz／16-bit stereo WAV は発音開始が158,500フレーム目、参照先の PCM 開始が137,000フレーム目となり、全384,000フレームが独立計算と int16 誤差0で一致した。別プロセスの出力とも全バイト一致した。検証用 Project、WAV、callback ログ、照合スクリプトは `local/evidence/segment-align/` にある。音響録音・聴取は未実施。
- Release 版の10秒負荷回帰は48 kHz／256 frames、8 Sequence Track、最大64 voicesで実施した。1,875 callback と再生中の編集4回で処理期限超過は0件、最長 callback は0.55 msだった。
