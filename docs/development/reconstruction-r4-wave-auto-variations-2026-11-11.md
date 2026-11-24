# Wave Part の Variation ロックと自動選択

Wave Track 窓の `Variation Lock`、`Variation Mode`、`Persist Selection` を `Apply Settings` で確定する。ロック番号と選択モードは Part、履歴引継ぎは Track の設定として保存する。既存ヘッダーの他のフラグと拡張バイトを保持する。適用は1回の Undo で戻せる。

## 選択規則

- SDK では Wave Track の再生ごとに Part の Variation を選ぶ。同じ非ゼロのロック番号を持つ Part は同じ番号を選ぶ。Track の `PERSIST_CONTROL` が選択履歴を次の再生インスタンスへ引き継ぐ（D）。[WAV-Based Segments](https://documentation.help/DirectMusic/documentation.pdf)・[Wave Part ヘッダー](https://learn.microsoft.com/en-us/previous-versions/ms808217%28v%3Dmsdn.10%29)・[Wave Track ヘッダー](https://learn.microsoft.com/en-us/previous-versions/ms808218%28v%3Dmsdn.10%29)
- `Sequential` は有効ビットを昇順に巡回する。`Random` は再選択を許し、`Random Start` は初回を乱数で選んでから昇順に巡回する。`No Repeat` は候補が複数なら前回を避け、`Random Row` は有効な全候補を選ぶまで重複を避ける（D）。[選択モードの定義](https://documentation.help/DirectMusic/dmusvariationttypes.htm)
- Mac版では、同じ Segment 内のロック番号を Track をまたいで共有する。候補はグループ内の全 Part で有効なビット。選択モードと履歴引継ぎにはファイル上で先頭の Part の設定を使う。共通ビットがない場合は先頭 Part の有効ビットから選び、そのビットが無効な Part は無音になり、再生通知にロック番号を表示する。未定義のモードは保存し、再生時は `Sequential` を使って通知する（I）。
- 起動時は `Wave Var. Auto`。選択結果は再生インスタンスとループに保持し、1〜32 の手動試聴から Auto に戻ると、そのインスタンスの自動選択を復元する。手動の再生開始は自動選択の履歴を進めない。Primary は開始成功時、Secondary と Transition は予約受付時に履歴を進める。履歴は Project を開き直すと初期化する（I）。
- 書き出しは再生中の Primary と同じ選択を取得する。停止中や別 Segment の書き出しでは次の選択をプレビューし、履歴を進めない。Track の Pattern 同期は R5 の生成と接続する。イベントのゲイン・ピッチ乱数、ストリーミング、無効化フラグの動作は未実装（I）。

## macOS での確認

Apple M1 Pro、macOS 15.6.1。CTest は Debug／Release 各75件、JUCE なしの ASan／UBSan は74件。`wave_auto_variations` は5モード、ロックの候補の共通部分、候補が交わらない場合の通知、履歴の引継ぎと初期化、保存フィールドと書き出しに渡る選択を検査した。

Release GUI で別々の Track の2つの Part にロック番号 `12` を設定し、先頭側の `Sequential` と `Persist Selection`、もう一方の `Random Row` を保存した。独立 RIFF 照合で変更を2つのロック、モード、`PERSIST_CONTROL` のフィールドに限定できていることを確認した。

最初の再生は両 Part が Variation 1。周回後も実 Core Audio callback のピークは `0.1188543`。停止後の再演奏では両 Part が Variation 2 を選び、ピークは `0.2343973`。再生中に手動 Variation 1 へ切り替えてから Auto に戻すと、Variation 2 の出力に戻った。Stop 後のピークは `0`。再生中に書き出した4秒の WAV 2本の **768,000 sample** は、音源と Part 音量から独立計算した PCM と int16 誤差 `0` で一致した。保存した Project を別プロセスで開き直した初回の出力も全バイト一致した。証拠は `local/evidence/r4-wave-auto-variations/`。音響録音・聴取と Windows 原版の動的比較は未実施。
