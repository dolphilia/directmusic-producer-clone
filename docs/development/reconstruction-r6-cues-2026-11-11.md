# R6-01 Marker と Lyric の編集・再生

`Edit → Insert → Track → Marker` で Play Marker と Enter の行、`Lyric` で歌詞の行を追加する。行をダブルクリックしてイベントを作成し、ドラッグ、Delete、Undo／Redo で編集する。Properties で Marker の種類と位置、Lyric の本文、表示位置、`Belongs To`、`Delivery` を指定する。Lyric のドラッグは表示位置と `Belongs To` を同じ分だけ移動し、Properties では個別に変更できる。

Primary の再生中に Transition／Secondary で `Next Play Marker` を選ぶと、Group 1 の次の Play Marker まで待つ。ループで再び到達できる Marker も対象にする。宛先は Segment の開始位置以降にある最初の Group 1 の Enter から始まり、該当する Enter がなければ Segment の開始位置を使う。Bridge を指定した場合は先に Bridge を再生する。待機中に再生が終わると予約を取り消す。通常再生では Play Marker と Enter を通過する。

## 形式と原版資料に基づく挙動

- **D／L**。Marker Track は `LIST MARK` の `play` と `vals` に保存する。レコード長、拡張バイト、未知の兄弟チャンクを保持する。同一内容の `MARK` が重複する入力は全コピーに編集を反映する。内容が異なる場合は編集不可の理由を示し、文書を開けるようにする。[旧 Windows の Marker 契約](../../legacy/windows/docs/analysis/marker-boundary-contract.md)
- **D／L**。Lyric Track は `lyrt/lyrl/lyre` に時刻と UTF-16LE 本文を保存する。`lyrh` の物理時刻、論理時刻、配送フラグを個別に保持し、編集項目以外のヘッダーと拡張部を残す。[旧 Windows の Lyric 契約](../../legacy/windows/docs/analysis/lyric-contract.md)
- **D／I**。DirectMusic の Play Marker と Enter の役割を、Group 1 の Transport に対応付けた。Lyric は保存された物理時刻を音声フレームへ変換し、メイン画面の状態欄へ表示する。停止・位置変更・ループ周回で表示を更新する。Mac では各 `Delivery` の表示時刻を物理時刻に揃える。DirectMusic の事前配送と Marker／Lyric の範囲・clipboard 操作は未実装。[DirectX SDK の Segment Timing](https://documentation.help/DirectMusic/segmenttiming.htm)

## macOS での確認

Apple M1 Pro／macOS 15.6.1 で Debug／Release の CTest 各92件、core ASan／UBSan 91件が成功した。`cue_codec` は拡張レコード、重複 `MARK`、UTF-16LE、物理時刻と論理時刻、配送フラグ、未知チャンク、編集失敗と履歴を検査した。`transport_cues` は Marker と歌詞のフレーム位置、ループ周回での Secondary の開始、予約取消し、callback のメモリ確保・解放がないことを検査した。

- Release GUI で Play Marker を作成して第2小節から第3小節にドラッグした。歌詞 `歌詞 Ω 🎹` の物理時刻を791 tick、論理時刻を3072 tick、配送フラグを `Before Time Stamp` に設定した。Project を保存し、別プロセスで位置・本文・フラグを再確認した。独立した RIFF 解析で Source の Play Marker 6144 tick と保存した歌詞、Destination の Enter 1536 tick と2件の歌詞を照合した。
- GUI から Transition を予約した2回の演奏で、Source の歌詞が物理時刻に達した後に表示され、Destination は Enter から始まり、Enter より前の歌詞を飛ばした。48 kHz の Core Audio callback のピークを合成 DLS の PCM と独立照合した。各回とも Source 384,000 frame と Destination 288,000 frame に相当する計672,000 DLS frame を生成し、終了時に無音を確認した。個々の切替フレームはオフライン試験で確認した。保存後に採取した Project と素材の SHA-256 は再演奏後も一致した。実行ログと照合コードは `local/evidence/r6-cues/` にある。

スピーカー出力の録音・聴取と Windows 原版の動的比較は未実施。R6-01 の Mute、Param、SegmentRef 等は継続する。
