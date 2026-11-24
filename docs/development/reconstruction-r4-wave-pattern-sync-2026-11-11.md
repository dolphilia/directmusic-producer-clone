# R4 Wave Track と Pattern の Variation 同期

Wave Track 窓で `Sync to Pattern` を選び、`Apply Settings` で Track 全体の設定を確定する。各イベントの `Event Variations` と Part の `Part Variations` は従来の欄で設定する。同期する Style Track と Wave Track は Track Groups を重ね、Pattern の PartRef と Wave Part の PChannel を合わせる。

## 形式と演奏

- **D**。Wave Track ヘッダー `wath` に `DMUS_WAVETRACKF_SYNC_VAR` を保存する。SDK の Pattern Track は PChannel ごとの有効な Variation をビット集合で返す。同期フラグの編集はヘッダーの他のビット、拡張と pad を保持する。[Wave Track ヘッダー](https://learn.microsoft.com/de-de/previous-versions/ms808218%28v%3Dmsdn.10%29)・[GUID_Variations](https://documentation.help/DirectMusic/guidvariations.htm)・[DirectMusic SDK の DMUS_VARIATIONS_PARAM](https://documentation.help/DirectMusic/documentation.pdf#page=1062)
- **I**。Mac 版は Segment の再生インスタンスごとに、Style Track が現在選んだ Pattern の PartRef 選択を使う。Track Groups が重なり、PChannel が一致する選択を合成し、発音開始時にイベントと Part の有効ビットと照合する。該当する選択がないときは Wave Part の Auto／手動選択を使う。別の Primary／Secondary インスタンスの選択は混ぜない。共有 Command で Pattern が変わる場合も、その Pattern が持つ選択を使う。
- **I**。発音中の Wave は Pattern が変わっても配置の終端まで進む。シーク時に配置の途中から復元するときは、移動先で選んだ Pattern と音源内の経過位置を使う。WAV の範囲指定では先頭から対象範囲まで内部再生し、先行する Pattern から継続中の Wave を再現する。音楽時刻と100 nsの配置は同じ再生位置で Pattern を参照する。
- **I**。StylePlayer の生成 Segment は `sply` 内の `spvr` にフレーズ時刻と PChannel ごとの選択を保存する。生成済み Sequence の再生や WAV からこの選択を参照できる。保存済みの選択を持たない従来の生成 Segment には Wave Part の選択を使う。従来のレシピは再生成すると選択も保存される。

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各117件、core ASan／UBSan 116件が成功した。`wave_pattern_sync` は両時刻形式、選択と発音の境界、Wave の継続、範囲書き出し、シーク、Track Groups の不一致、同じ PChannel を持つ別の再生インスタンスの分離を確認した。`style_player_arrangement` と `wave_pattern_sync` は生成時の選択保存、別読込、元 Style なしでの同期 WAV と生成の再現性を確認した。
- Release GUI で同期前に書き出した後、PChannel 5／Track Groups 4 の Wave Track で同期を有効にして保存した。独立 RIFF 照合で `wath` の同期ビットだけが変わったことを確認した。別プロセスで `Sync to Pattern` を復元し、演奏と書き出しを再確認した。
- 48 kHz の実 Core Audio callback で3小節のピークが約0.07938→0.03975→0.07938、Stop 後が0だった。同期した288,000フレームの WAV では、Variation 1→2→1 がフレーム0、96,000、192,000で切り替わった。ソース PCM から独立計算した結果と左右とも int16 誤差0で、別プロセスの書き出しと全バイト一致した。証拠は `local/evidence/r4-wave-pattern-sync/`。スピーカー出力の音響録音・聴取は未実施。
