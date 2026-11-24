# R6-01 Mute Track の編集・再生

上位PChannelへの再割当は後続のR7候補で演奏にも適用した。[更新したRemapの仕様と照合](reconstruction-r7-mute-remap-2026-11-12.md)

`Edit → Insert → Track → Mute` で PChannel 1〜16 の拍セルが表示される。既存のイベントがある上位 PChannel も表示する。`Show PChannel` で任意の個別 PChannel を表示できる。拍セルをクリックすると、その Track Groups の拍子に従って1拍をミュートまたは解除する。隣接する同じ状態を結合する。拍の途中に変更がある場合は Option-click で個別のイベントを選び、Properties で編集する。

Properties では時刻、Source PChannel、Destination を指定する。Destination に `Mute`、`Original`、または PChannel 番号を入力する。Option-click した時刻に `Insert Mute Event` で状態の変更を追加できる。Delete は選択したイベントを削除する。文書の Undo／Redo は拍セル操作で作成・変更した境界をまとめて扱う。

## 形式と再生

- **D／L**。原版の保存記録に合わせ、空 Track は `trkh` と `trkx` を持ち、イベントは stride 付きの `mute` に保存する。画面は1始まり、ファイルは0始まりの PChannel。`0xffffffff` は消音、自分への割当は解除。Segment 終端の解除イベント、拡張 stride、未知の兄弟チャンクを保持する。不正な payload は理由を表示して保持する。[DirectX SDK の DMUS_IO_MUTE](https://documentation.help/DirectMusic/dmusiomute.htm)・[旧 Windows の Mute 契約](../../legacy/windows/docs/analysis/mute-contract.md)
- **D／L／I**。同じ Segment 内で、グループが重なる Sequence、Band、Wave のイベントに適用する。消音区間では新しい音符、Wave の開始、Band の更新、コントローラを抑える。下位 PChannel への再割当は Sequence、コントローラ、Band の音量・パン・移調に反映する。Band の patch と DLS Collection は元の PChannel に紐付くため、再割当後の音符は宛先の音色を使う。上位 PChannel への再割当値は保存し、再生では元の PChannel を使う。[旧 Windows の Mute 契約](../../legacy/windows/docs/analysis/mute-contract.md)
- **I**。同時刻で複数の Mute Track が該当するときは Track Position が小さい方を使う。発音済みの音符と Wave は従来の終了まで進み、Sequence の Note Off は Note On が使った PChannel へ送る。状態は callback の前に計算し、シーク、ループ、音声書き出しで同じ結果を使う。別の制御 Segment からの全体制御、保持中の音の即時消音、MIDI 入力エコーへの適用、Mute の範囲 clipboard は未実装。

## macOS での確認

Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各94件、core ASan／UBSan 93件が成功した。`mute_codec` は拡張レコード、予約 PChannel、PChannel 17、Track Groups、隣接拍、衝突、削除と履歴を検査した。`transport_mutes` は DLS 出力と MIDI On／Off の境界フレーム、シーク、ループ、音楽時刻と実時間の Wave、グループ分離、callback 上のメモリ確保・解放がないことを検査した。

- Release GUI で PChannel 2 の第2拍をミュートした。第3拍もミュートして連結し、Undo で解除、Redo で連結を復元した。最終版は第2拍のミュートと、第4拍だけの PChannel 1 への再割当を保存した。別プロセスで両方の Properties を確認した。独立した RIFF 解析で、768／1536 tick の消音と解除、2304／3072 tick の再割当と解除を照合した。
- GUI 保存後と別プロセスでの復元後に再生し、48 kHz の Core Audio callback で第2拍の無音と、第4拍で宛先の Band 移調に対応する DLS Region への切替を確認した。各回とも336,000 DLS frame を生成し、Segment 終端で無音になった。保存した Project と素材の SHA-256 は再演奏後も一致した。
- GUI から全8拍を48 kHz／16-bit stereo WAV へ書き出した。元 DLS の PCM から独立に期待値を計算し、全384,000 frame の int16 誤差が0であることを確認した。第2拍の48,000 frame は両 channel とも無音だった。ログと照合コードは `local/evidence/r6-mute/` にある。

スピーカー出力の録音・聴取と Windows 原版の動的比較は未実施。R6-01 の Param と SegmentRef は継続する。

後続の制御 Segment からの Mute については[共有 Mute の実装記録](reconstruction-r6-shared-mute-2026-11-11.md)を参照。
