# R6-01 Command Track の編集と演奏

`Edit → Insert → Track → Command` で Groove ストリップを追加する。空いた拍をダブルクリックすると Command が入り、ドラッグすると拍頭へ移動する。Properties で拍位置、Command Type、Groove Level、Groove Range、Repeat Mode を編集する。Track タブで Track Groups を指定できる。Delete と Undo／Redo は Segment の履歴を使う。

Command がある Segment を StylePlayer のテンプレートに指定すると、Group 1 の Command Track のうち Track Position が最小のものを使う。Groove と装飾が選択する Pattern に反映され、生成結果は通常の Sequence と Command Track に保存される。編集中の Command を反映するには StylePlayer で再生成する。

## 形式と挙動

- **D／L**。Command Track は `cmnd` のレコード長に従い、時刻、0基準の小節・拍、種類、Groove、Range、Repeat を読む。新規 Track のレコードは12 byte。既存 Track は元のレコード長、未知の値、拡張バイト、ヘッダー、兄弟チャンクを保持する。項目だけの変更では保存済みの小節と拍を保持する。未知の値を含む Command は生成時に省き、通知する。`cmnd` の欠落・重複・不正レコード長は編集不可として理由を表示し、Segment の残りを読み込める。[DMUS_IO_COMMAND](https://learn.microsoft.com/en-us/previous-versions/ms807908%28v%3Dmsdn.10%29)・[旧 Windows の Command Track 契約](../../legacy/windows/docs/analysis/command-track-contract.md)
- **D／I**。新規と時刻移動は Command Track と同じ group の拍子を使い、拍頭に揃える。同一拍への追加は既存イベントを選び、ドラッグでの衝突は拒否する。Command Type の6種と Repeat Mode の6種を表示する。Range の奇数値では1を引いた幅で Groove を選ぶ。[DMUS_COMMANDT_TYPES](https://learn.microsoft.com/en-us/previous-versions/ms807546%28v%3Dmsdn.10%29)・[DMUS_PATTERNT_TYPES](https://documentation.help/DirectMusic/dmuspatternttypes.htm)

## macOS での確認

Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各90件、core ASan／UBSan 89件が成功した。`command_codec` は group 別拍子、負の保存時刻、未知の Repeat、16 byte の拡張レコード、移動と履歴、衝突、破損時の文書保持を検査した。`style_player_commands` は編集 API で置いた Fill と、和声に応じた Variation が生成結果に反映されることを検査した。

- Release GUI で先頭に Groove 24／Sequential、第2小節に Fill 75／Sequential、第3小節に Groove 75／Range 4／Repeat を置いた。Fill は第2小節第1拍から第3拍へドラッグした。移動の Undo／Redo と、削除後の Undo を確認して Project を保存した。
- `Command Guide` をテンプレートに指定し、seed 2026 で4小節を生成した。独立した RIFF 解析で、時刻0と3072に Low（MIDI 60）、4608に Fill（MIDI 76）、6144と9216に High（MIDI 67）があることを確認した。別プロセスで Command Properties と seed を復元し、再生成した Segment と Project の SHA-256 が一致した。
- 初回と別プロセスでの再演奏を48 kHzの Core Audio callback で照合した。3区間の DLS ピークは PCM からの独立計算と一致し、16秒の演奏で768,000 DLS frame を生成し、終端で無音になった。証拠は `local/evidence/r6-command/`。スピーカー出力の録音・聴取と Windows 原版の動的比較は未実施。

R6-01 では Marker、Lyric、Mute、Param、SegmentRef 等の Timeline と演奏側の接続が残る。
