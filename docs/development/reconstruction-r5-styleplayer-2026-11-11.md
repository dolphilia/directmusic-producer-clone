# R5 StylePlayer の生成と再読込

`Add-Ins → StylePlayer…` で Style、ChordMap、必要なら和声／Command のテンプレートとなる Segment を選ぶ。Shape、Harmonic Activity、小節数、Intro／Ending、Variation、Band、Motif の開始小節と seed を指定し、`Compose` または `Compose & Play` を使う。

生成した Segment は通常の Project 文書として編集・保存できる。再読込後に生成済みの Segment を開いて同じメニューを使うと、設定が復元される。`Recompose` は同じ Segment に生成結果を書き戻し、変更があれば一度の Undo で戻せる。保存済み Sequence は StylePlayer を開かず Transport から演奏できる。

## 規則版 1

- **D／L／I**。9種の Shape から小節ごとの Groove を決める。Rising は20〜80、Falling は逆方向、Quiet は20、Loud は80。テンプレートの `cmnd` は指定時刻の Command と以後の Groove、範囲、反復方式を決める。Intro／Fill／Break／End の種類と Groove 範囲から Pattern を選び、適合候補が複数あれば Command の反復方式と seed を使う。範囲外は最も近い範囲を選び、適合する装飾がなければ通常 Pattern を使って通知する。[Style-based Segments](https://documentation.help/DirectMusic/stylebasedsegments.htm)・[ComposeSegmentFromShape](https://learn.microsoft.com/en-us/previous-versions/ms808992%28v%3Dmsdn.10%29)・[旧 Windows の StylePlayer 契約](../../legacy/windows/docs/analysis/style-player-contract.md)
- **D／I**。ChordMap とテンプレートの Group 1 の SignPost が揃えば、マーカーに到達できる接続を選ぶ。ChordMap だけでもグラフを進める。Activity 0〜3 では1／2／4／8拍に近い接続長を優先する。ChordMap の選択が空の場合はテンプレートの Chord Track、和声指定が空の場合は C major を使う。ノートの論理グリッド時刻で和声を引き、符号付き offset は発音時刻に適用する。
- **D／I**。Variation は PartRef のロックと選択履歴を使う。DirectMusic モードの適合ワードはフレーズ開始時点の SubChord を使い、長調／短調／その他、音階上の度数、ルートの位置、和音の構成音数、次のコードの分類を照合する。IMA の語は非ゼロを使用可能と見なす。既存の単体試聴の手動選択は維持した。[DMUS_IO_STYLEPART](https://learn.microsoft.com/en-us/previous-versions/ms808203%28v%3Dmsdn.10%29)・[How Music Varies During Playback](https://documentation.help/DirectMusic/howmusicvariesduringplayback.htm)
- **I**。Motif は開始小節から専用 Sequence と PChannel で重ね、Style 内の Motif 所有 Band を優先する。開始・ループ・繰り返しを Segment の範囲内に展開する。Motif を手動で重ねる既存の拍・小節予約も使える。生成時の Band 設定は Segment に保存する。Band の変更を反映するには再生成するか、生成した Segment の Band を編集する。
- **D／I**。生成物は通常の Tempo、Time Sig、Sequence、Band、Chord、Command Track と、Style の `sttr`／ChordMap の `pftr` に時刻0の `DMRF` 参照を保存する。Mac 用の `LIST sply` には規則版、seed、各設定とテンプレート参照を保存する。再生成は Project の所有文書を GUID で解決する。GUID を持たない入力にはファイル名を使い、複数の候補がある場合はエラーを表示する。[Track Form](https://documentation.help/DirectMusic/trackform.htm)・[DMUS_IO_COMMAND](https://documentation.help/DirectMusic/dmusiocommand.htm)

ここでの生成は SDK と旧実装を基にした近似。Pattern の Marker／Curve、Wave の Pattern 同期、StylePlayer 内での再生中 Band 切替、原版の補助アプリと同じ外観・起動時動作は後続。

## macOS での検証

Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各87件、core ASan／UBSan 86件が成功した。

- `style_player_arrangement` は異なる Groove 範囲の2 Pattern、Variation の進行、ChordMap と SignPost、符号付き offset、別 PChannel の Motif とループを検査した。保存データから同じ seed・規則版でバイト単位に再生成し、48 kHz のオフライン描画で左右の DLS を照合した。`style_player_commands` は長三和音から短三和音への変化に応じた Variation と、テンプレートの Fill Command による選択を確認した。
- Release GUI の `Add-Ins → StylePlayer…` で Rising の4小節を作り、seed 71、ChordMap `C to G`、テンプレート `SignPost Guide`、第3小節の `Layer Motif` を指定した。Project 保存後に別プロセスで設定を復元し、`Recompose & Play` で再生成した。通常の Transport でも先頭から再演奏し、即時停止を確認した。独立した RIFF 解析で Groove 20／40／60／80、音高60→67、Variation のタイミング、音高76の Motif、ネイティブの参照と規則版を照合した。
- 48 kHz の Core Audio callback を生成直後と再読込後に収集した。第1・第2小節の C、和声切替後の G、第3小節冒頭の Motif について、合成 DLS の振幅と Velocity から独立計算したピークに一致した。再生成前後の Segment と Project は SHA-256 が一致した。証拠は `local/evidence/r5-styleplayer/`。スピーカー出力の録音・聴取と Windows 原版の動的比較は未実施。
