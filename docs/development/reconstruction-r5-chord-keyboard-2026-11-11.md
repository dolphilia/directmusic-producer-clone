# R5 Chord 鍵盤と S4 統合検証

Segment で Chord を選択すると、Properties に Level 1〜4 の Chord Structure と Scale が表示される。赤い鍵は選択中の音、Scale の青い鍵は和音に含まれるスケール外の音を示す。鍵盤をクリックするか、フォーカス後に矢印と Return で音を切り替える。Root の上下ボタンは全 Level の Chord Root と Scale Root を半音単位で動かす。Sharps／Flats は画面上の音名を切り替える。

- **D／L／I**。Chord の鍵盤は4オクターブを表示し、選択した音の最低位置からルートと24-bit マスクを組み直す。Scale は1オクターブの pitch class で表示し、解除時は両オクターブの該当ビットを落とし、追加時は下側のビットを立てる。鍵盤による1 Level の編集では共有 SubChord を分離する。既存の数値欄と Chord Track の group／Key も利用できる。[DMUS_IO_SUBCHORD](https://learn.microsoft.com/en-us/previous-versions/ms808205%28v%3Dmsdn.10%29)・[旧 Windows のコードとスケール編集](../../legacy/windows/docs/analysis/ui-chord-scale-2026-10-10.md)
- **D／I**。ChordMap でも Key Scale、節点、パレット、SignPost の選択中 Layer を鍵盤で編集できる。パレットのルートは固定し、共有されている SubChord は既存の複製方式で編集対象だけを差し替える。SignPost へ向かう進行で節点の和声を変えるときは、その SignPost の定義も対応する和声へ揃える。[DMUS_IO_CHORDMAP_SUBCHORD](https://documentation.help/DirectMusic/dmusiochordmapsubchord.htm)・[ChordMap と SignPost の実装記録](reconstruction-r5-chordmap-2026-11-11.md)

## macOS の受入結果

Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各89件、core ASan／UBSan 88件が成功した。`harmony_keyboard` は最低音の追加・除去、24-bit 範囲と固定ルート、Scale の2オクターブ、共有 Level の分離と全体の移調、Undo／Redo、保存後に異なる音高で発音する2 Level を検査した。

1. 前段で Release GUI を使い、Pattern の複製・Part 共有、独立化、ピアノロールと Variation 選択表、Groove の設定を済ませた Project を複製して使った。共有時の音符と独立化後の編集値は保存した RIFF で確認した。[Pattern 編集の実装記録](reconstruction-r5-pattern-roll-2026-11-11.md)
2. `SignPost Guide` の冒頭に Chord を置き、Level 1 に C♯を追加し、同じ Level の Scale から B を外した。全 Level を G に移調し、別プロセスで Level 1 だけに G♯が入り、Scale の F♯が外れていることを確認した。Flats に切り替えると同じ選択状態を A♭／G♭で表示した。RIFF では Level 1 と Level 2〜4 のマスクが独立し、両方のルートが7だった。
3. `Quiet` の Variation 2 を G の和声でループ試聴し、Style 所有 Band の音量を127から80へ変更して再試聴した。48 kHz の Core Audio callback で同じ G4 のピークが `0.05945734` から `0.03748011` へ変わり、DLS PCM、Velocity、音量からの独立計算に一致した。
4. ChordMap の Key Scale と、G 節点・対応する SignPost の Layer 1 へ B♭を追加した。seed 71、Rising、4小節の StylePlayer で再生成し、Chord Track の新しい Scale、Band 音量、ピアノロールで編集済みの Sequence、別 PChannel の Motif を RIFF から独立照合した。節点と SignPost の変更後も、パレットは元の Scale を保持していた。
5. 生成した Segment の演奏中に `Layer Motif` を別途重ね、Motif の Stop でその音だけを止めた。停止後の callback でも Primary は位置を進め、予測した C の音を出した。別プロセスで同じ設定を復元し、再生成と全4小節の再演奏を確認した。Style、ChordMap、Segment、DLS、Project は再生成前後の SHA-256 が一致した。

証拠は `local/evidence/r5-chord-keyboard/`。R5 と S4 の受入を確認した。スピーカー出力の録音・聴取と Windows 原版との動的比較は未実施。反転点は数値編集に対応し、音高変換への反映と原版の Inversion 画面は残差として扱う。時間付き Command の Timeline 編集は R6-01、Wave の Pattern 同期は R4 に残る。
