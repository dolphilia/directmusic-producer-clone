# R6-02 AudioPath の編集・再生

`New Files → AudioPath` で16 PChannel のステレオ経路を作る。AudioPath の画面でポート範囲、PChannel の接続、入力／Mix-in バッファ、音量、パン、Send の宛先と減衰、効果順を編集できる。Standalone 文書は `.aup` で保存する。`Assign to Primary` または `Edit → Assign AudioPath` で Segment にコピーし、Project Tree の子項目から埋め込み設定を編集できる。

## 再現仕様

- **D／L**。DMAP の `pcsl/pcfl/pchl/pchh` と `dbfl/ddah`、DSBC の `dsbd/bsid/fxls`、DSFX の `fxhr` と Send の4バイト減衰を用いる。ポート内のバッファを優先して GUID を解決する。Predefined Stereo／Mono の設定変更時は DSBC を持つバッファを作り、PChannel ルートと Send の参照を更新する。既存の未知チャンク、レコード末尾、padding、編集対象外の効果データを保持する。[AudioPath Form](https://documentation.help/DirectMusic/audiopathform.htm)・[Buffer Configuration Form](https://documentation.help/DirectMusic/directsoundbufferconfigurationform.htm)・[Windows 版の AudioPath 契約](../../legacy/windows/docs/analysis/audio-path-contract.md)
- **D／L／I**。PChannel は指定バッファすべてに入り、未接続の PChannel の内部音声は消音する。Send は効果列の指定位置から分岐し、100分の1 dB で減衰する。各バッファの音量とパンは効果処理後の出力に適用する。Mix-in は Send を受けて処理し、自己参照と循環を編集時に拒否する。Dry と Mix-in は同じ PCM ミックスに合流する。[DirectMusic の音声経路](https://documentation.help/DirectMusic/overviewofaudiodataflow.htm)・[Windows 版での Send 順序の観測](../../legacy/windows/docs/analysis/q3-audiopath-send-2026-10-08.md)
- **D／L／I**。演奏と範囲 WAV は同じ AudioPath を使う。Segment の埋め込みコピーが優先され、なければ Transport の次回演奏用の設定を使う。SegmentRef は経路を継承し、`Use Target AudioPath` で対象の埋め込み経路を選ぶ。選択した Transport 設定は現在の Project セッションで有効。埋め込みコピーは Project に保存する。[Playing Sounds on Audiopaths](https://documentation.help/DirectMusic/playingsoundsonaudiopaths.htm)
- **I**。Waves Reverb と標準 Reverb はステレオのコム・フィルタとオールパス・フィルタを使う。Waves の挿入は Dry と Wet を出し、標準 Reverb と Environmental Reverb のバッファは Wet を出す。Waves は1秒、Environmental は1.49秒の減衰時間を選んだ。自然終了後も効果が減衰する間は処理を続ける。Stop／Panic は効果履歴を消去する。範囲 WAV は先頭から効果履歴を作り、選択した範囲で終わる。[Waves Reverb の公開パラメータ](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/ee416840%28v%3Dvs.85%29)

Windows が保存した Waves の効果状態は保持し、macOS の演奏には既定の DSP 設定を使う。3-D は空間化を省略した出力となる。未知の効果と未対応の Send は保持して通知する。Port は内部音源への経路で、DirectSound のデバイスやドライバを開く機能は未実装。バッファごとの FileOutput、Waves の詳細設定編集、AudioPath 効果の Parameter Control、元の Windows DSP との数値照合は残る。

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各109件、core ASan／UBSan 108件が成功した。オフライン音声は53件。`transport_audio_path` は PChannel の分岐、未接続の消音、音量、パン、Send の位置、自然残響、Stop／Panic、再演奏、SegmentRef の経路選択、callback のメモリ確保・解放0件を確認した。`audio_path_document` はネイティブ編集、ポート内の DSBC、履歴、保存、埋め込み優先、範囲 WAV を確認した。
- Release GUI で `Studio Send` を新規作成した。PChannel 1〜8 のルート、入力バッファの−6 dBと左パン、Stereo Mix-in、−6 dB の Send、Waves Reverb を設定し、効果順の変更と Undo／Redo を確認した。Primary に埋め込み、保存して別プロセスで再読込した。独立 RIFF 解析でルート、効果順、減衰、Standalone と埋め込みの一致を確認した。
- 初回と再読込後に各48,000フレームの DLS 発音を Core Audio callback で確認した。未接続 PChannel の時間帯は無音で、自然終了後に残響が減衰した。別プロセスの発音中の Stop と再演奏を2回確認し、両 Stop 後の callback peak は0だった。
- 全96,000フレームの GUI WAV は独立 DSP 計算と int16 最大誤差1で一致した。残響区間だけの14,000フレームも全区間 WAV の該当部分と一致した。Project と3文書の SHA-256 は再読込と書き出しの前後で一致した。入力、callback ログ、検証コードは `local/evidence/r6-audiopath/` にある。

スピーカー出力の録音・聴取、Windows 原版の動的比較は未実施。
