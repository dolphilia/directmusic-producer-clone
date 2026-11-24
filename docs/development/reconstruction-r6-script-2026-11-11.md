# R6-04 Script 文書とルーチン試聴

`New Files → Script` で VBScript の文書を作成する。Script 画面で Source を編集し、Container を開いて Segment の参照や埋め込みを追加する。`Initialize` は Source に書かれた初期値を評価し、`Call Routine` は選択したルーチンを呼び出す。`Set Value` は実行中の変数の値を設定する。実行時の変数と PlayingSegment はセッション内に保持し、次回の初期化では Source の値を再評価する。

## 根拠と対応範囲

- **D／L**。独立文書の `.spp`／`.spt` は DMSC として扱う。`schd`、`scve`、`scla`、埋め込み DMCN、UTF-16LE の `scsr` または外部ソースの DMRF を保持する。Script Properties で名称、言語、Load All Content、Download All Segments を編集する。未知のフラグとヘッダー拡張を保持する。ソースの入力は既存の文書履歴に入り、外部ファイルの取り込みは `Use Inline Source` から行う。[DirectX SDK の Script Form](https://documentation.help/DirectMusic/documentation.pdf)・[Windows 版の Script 文書契約](../../legacy/windows/docs/analysis/script-document-contract.md)
- **L／I**。VBScript の引数なし `Sub`、`Dim`、`Const`、`Option Explicit`、代入、`If`／`Else`、数値・文字列・論理値、`Trace`、Segment alias の `Load`／`Play`／`Stop` を扱う。`Set x = Alias.Play(...)` で再生インスタンスを保持し、`IsObject(x)`、`x.IsPlaying`、`x.Stop` を使える。キーワードと識別子は ASCII の大小を区別せず、文字列の Unicode を保持する。字句、ネスト、評価命令、再生操作数には上限がある。[DirectMusic SDK の Script インターフェース](https://documentation.help/DirectMusic/idirectmusicscript8interface.htm)・[Windows 版のルーチン試験](../../legacy/windows/tests/producer/script_runtime_tests.h)
- **D／L／I**。Windows で観測した `IsSecondary=1`、`AtBeat=16`、`AtImmediate=128` と `NoCutoff=131072` を使う。Grid と Measure は `AtGrid=8`、`AtMeasure=32` を推定して既存の Transport 境界に対応付けた。時計がないときは即時に起動する。手動の Secondary は Primary と独立して再生し、Script から起動したインスタンスだけを対象に停止できる。`NoCutoff` の対象はこの独立した再生経路の範囲とする。[Farm の定数観測記録](../../legacy/windows/docs/analysis/farm-script-constants-2026-10-08.md)・[DirectMusic SDK の Primary／Secondary](https://documentation.help/DirectMusic/playingsegments.htm)
- **I**。呼び出し時に変数の更新と操作列を作り、alias の解決と再生枠の確認を済ませてから Transport に渡す。未対応の文、フラグ、追加の Play 引数、欠落した alias は Script Messages に行番号付きで表示する。再生は既存の ToolGraph、DLS、AudioPath、時刻付き Track を経由する。ロード用の2フラグは文書に保持し、Mac の alias は必要時に解決する。JScript 等は編集と保存に対応する。Active Scripting の任意コード、`PlayIntro` を使う移行、追加の AudioPath／Transition／置換引数、Script Track の時間起動は後続の範囲とする。

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各112件、core ASan／UBSan 111件が成功した。Script の試験では UTF-16、外部ソース保持と Undo、未対応の文、行番号、変数のロールバック、別々の再生インスタンスを検査した。Transport の試験では待機中の Script Primary を取り消しても演奏中の Primary が続くことと、古い識別子で別の Primary を止めないことを確認した。
- Release で `Scene Controller` を作成し、Script 所有の Container に `Scene` を参照、`Bird` を埋め込みとして追加した。変数 Count を7から37に設定してルーチンを呼び出し、42を確認した。欠落 alias のルーチンを実行すると29行目を報告し、先行する変数代入と再生指示は適用されなかった。非対応の `MsgBox` は32行目を報告した。保存して別プロセスで開き、Count が初期値7に戻り、同じルーチンで12になることを確認した。
- 初回と再読込後に、Script から開始した Primary と次の拍で起動した Secondary が重なることを48 kHz の Core Audio callback で確認した。初回は Secondary だけを止め、再読込後は先に Primary だけを止めた。いずれも残したインスタンスが続き、両方を停止すると出力ピークは0だった。両回で `Scene cue` と `日本 Beat Cue` の時刻付き通知を確認した。
- 保存した ToolGraph は入力ベロシティ52を17に変換し、逆順なら16となる。17の DLS Region と−6 dBの Send を用いる独立計算は、再読込した Segment のステレオ WAV 96,000フレームと int16 の誤差0で一致した。Primary 単独の callback ピークは両回で0.01042205。Project と4文書の SHA-256 は再読込と書き出しの前後で一致した。検査コードとログは `local/evidence/r6-script/` にある。

S5 は参照・ToolGraph・Script・AudioPath・時刻付き通知・保存復元を一つの Project で確認した。実スピーカー出力の録音・聴取は残る。
