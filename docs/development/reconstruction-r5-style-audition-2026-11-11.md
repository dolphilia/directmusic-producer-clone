# Pattern／Motif の試聴と所有 Band の発音

以下は最初の Style 試聴を接続した時点の記録。現在のコードとスケールを使う変換は [Chord Track の実装記録](reconstruction-r5-chord-2026-11-11.md) を参照。

Pattern 窓の `Audition` は選択した Pattern を試聴し、`Loop` で周回する。Motif の `Play Motif` は `mtfs` の開始・ループ範囲・繰り返し回数を使う。`Next Beat`／`Next Bar` は Primary の拍・小節境界で起動し、予約時の Primary の再生テンポを使う。Primary の時計が動作していない場合は即時開始する。複数の Pattern／Motif は同時に演奏でき、各窓の `Stop` はその試聴だけを止める。ツールバーの即時 Stop は Style 試聴も止める。

## 選択と発音

- `Audition Variation` では Auto または 1〜32 を選ぶ。Auto は音符が属し、Part の適合ワードが非ゼロの Variation を候補にする。PartRef のロック番号が同じ場合は共通の候補から選ぶ。共通候補がなければ先頭の PartRef が決め、非対応の Part は無音になる。順次・乱数の5方式は Wave と同じ選択処理を使い、Pattern ごとの Auto 履歴は Project の作業セッション内に保持する。試聴中の周回は選択を維持する。実際のコードに対する適合判定と、生成時の seed・規則版の文書化は後続（D／I）。[PartRef の形式](https://learn.microsoft.com/fr-fr/previous-versions/ms807981%28v%3Dmsdn.10%29)・[選択モード](https://documentation.help/DirectMusic/dmusvariationttypes.htm)
- Style ノートのグリッドを Part の拍子で tick に換算し、符号付き offset を加える。短い Part は自身の長さで Pattern 内を繰り返す。固定モードと、C を基準にした固定 Key／Chord モードを試聴する。コード・スケールの音程を必要とするノートは保存し、今回の試聴では発音対象から外して通知する。旧長の PartRef は論理 Part ID を PChannel として使う（D／I）。[Style ノートの形式](https://learn.microsoft.com/en-us/previous-versions/ms808202%28v%3Dmsdn.10%29)・[Play Mode](https://learn.microsoft.com/en-us/previous-versions/ms808235%28v%3Dmsdn.10%29)
- 試聴は Motif 内の Band、または Style の先頭 Band を既定にする。`Audition Band` から他の Style 所有 Band を選べる。既存の DLS 解決と PChannel、音色、鍵盤範囲、音量、Pan、移調を使う。DLS 割当がない場合は内蔵音源を使う。選択と PCM は試聴を開始した時点の状態を使う。編集は次回の試聴開始から反映し、Pattern／Band の削除や、所有リストを変更する Undo／Redo では関係する窓と試聴を閉じる（D／L／I）。[Style Form](https://documentation.help/DirectMusic/styleform.htm)・[旧 Style 契約](../../legacy/windows/docs/analysis/style-contract.md)

## macOS での確認

Apple M1 Pro／macOS 15.6.1。CTest は Debug／Release 各80件、JUCE なしの ASan／UBSan は79件。`style_preview_timing` は 3/8・5グリッド、負 offset、Variation 32、ロック、短い Part の繰り返しを検査した。`style_preview_motif` は 48 kHz で開始192 ticks、384〜1152 ticksの2回反復と音色・Pan・移調を検査した。拍での並行起動をサンプル位置で照合し、Motif 停止後も Pattern が続くことを確認した。

Release GUI では、合成 DLS を持つ Project で Pattern の Auto を連続試聴し、Core Audio callback のピーク `0.0337372` と `0.0170062` を確認した。Primary の次小節に Motif を予約すると待機1件、開始後は Pattern と Motif の再生2件、ピーク `0.0673977`。Motif を個別停止すると Pattern のピーク `0.0170062` へ戻り、ツールバーの Stop 後は `0`。PCM の値と Band の設定から独立計算したピークと一致し、試聴前後の `.pro`・`.stp`・`.sgp`・`.dlp` は SHA-256 一致。証拠は `local/evidence/r5-style-audition/`。録音・聴取による照合と Windows 原版との動的比較は未実施。
