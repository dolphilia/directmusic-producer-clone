# Style 文書と所有 Band

`New Files` から Style を作成し、Style 窓で名前・テンポ・拍子を編集できる。Project Tree と Style 窓から Pattern／Motif と Band を開く。既存の Band エディターと Properties を Style 所有と Motif 所有に接続した。Motif の `Copy Band` は同じ Style の Band を別の GUID でコピーする。以後、両方の Band を個別に編集できる。

Pattern 窓には Pattern、Part、Note、Motif、Variation のページがある。Pattern の小節数・拍子・Groove、Part と参照の設定、音符、32個の和声適合フラグ、Motif の繰り返し範囲を編集する。`Duplicate` は PartRef を共有したまま Pattern を複製し、`Make Part Unique` は選択した参照だけを新しい Part GUID に付け替える。削除時は対象 Pattern から参照され、残存 Pattern が使わなくなった Part を回収する。Style の Undo／Redo は文書全体に適用する。

## 根拠と保存形式

- 旧 Windows 版の実装（L）と SDK（D）から `DMST` の `styh`、`part`／`prth`、`pttn`／`ptnh`、`pref`／`prfc`、`mtfs`、`DMBD` の構造を採った。12バイトの `styh`、旧長の `ptnh`・`prfc`、可変長の `note` レコードを扱う。変更対象のフィールドを差し替え、他のチャンク・拡張バイト・パディングを保持する。[Style Form](https://documentation.help/DirectMusic/styleform.htm)・[旧 Style 契約](../../legacy/windows/docs/analysis/style-contract.md)
- Style の拍子を変えても既存 Pattern と Part の拍子は個別に保持する。Pattern の小節数変更では `rhtm` の既存小節を保持し、追加分をゼロで初期化する。Motif の開始やループ範囲を無効にする変更は拒否する（L／I）。[旧 Pattern 所有契約](../../legacy/windows/docs/analysis/pattern-ownership-contract.md)・[DMUS_IO_PATTERN](https://learn.microsoft.com/en-us/previous-versions/ms808077%28v%3Dmsdn.10%29)
- Note の `Music Value` と `Play Mode` は元の値で保持し、Variation の和声適合フラグは16進数で編集する。現在の Note 編集はフォームで行う。和声による音高変換・Variation の自動判定・Motif の演奏、ピアノロールと Variation の選択表は後続作業とする（I）。[DMUS_IO_STYLEPART](https://learn.microsoft.com/en-us/previous-versions/ms808203%28v%3Dmsdn.10%29)・[DMUS_PLAYMODE_FLAGS](https://learn.microsoft.com/en-us/previous-versions/windows/embedded/ms898032%28v%3Dmsdn.10%29)

## macOS での確認

Apple M1 Pro／macOS 15.6.1。CTest は Debug／Release 各78件、JUCE なしの ASan／UBSan は77件。`style_layout`、`style_ownership`、`style_bands` が旧長のヘッダー、未知フィールドの保持、失敗時の文書保全、共有 Part の複製と独立化、所有 Band の編集、Project 保存・読込を検査した。

Release GUI で、新規 `Mac Style` を 132.5 BPM、3/4 に設定。`Verse` の Groove を 0〜49、音符の Music Value を 67 に設定した。`Verse Copy` が同じ Part を共有することを確認し、`Make Part Unique` の Undo／Redo 後に複製側だけを 72 に変更した。Style の Band を Program 49／Pan 24 に設定し、コピーした `Motif 3` の Band を Pan 7 に変更。Motif の繰り返し 2 回、ループ 384〜1536 ticks とともに Project を保存した。

別プロセスの Release 版で、保存したテンポ、複製側の音符 72、両方の Band と各 Pan を確認した。独立 RIFF 検査は元の `Verse` と Part の全バイト、複製の GUID、Motif Band の GUID と Pan、Project 内のファイル参照を照合した。旧レイアウトを模した入力は合成データで、元の `.stp` は全バイト一致した。証拠は `local/evidence/r5-style-documents/`。今回の検証は編集・保存・復元までで、Style の発音・原版での再読込は未確認。
