# R6-01 Control Secondary の共有拍子

Time Signature Track がない Segment では、Control Secondary の拍子が使える間、演奏位置表示、メトロノーム、拍・小節停止、予約した Secondary と Transition をその拍子で判定する。予約と Pattern／Motif 試聴には `Next Grid` も追加した。

## 再現仕様

- **D／L**。専用の Time Signature Track がある Segment はその拍子を使う。Style Track も拍子を持つ。Performance は拍子から Grid／Beat／Measure を解決する。Control Secondary を成立させる Track は Chord／Command／Mute／Tempo で、Time Signature Track 単独では制御に入らない。[Control Segments](https://documentation.help/DirectMusic/controlsegments.htm)・[DMUS_TIMESIG_PMSG](https://documentation.help/DirectMusic/dmustimesigpmsg.htm)・[Segment Timing](https://documentation.help/DirectMusic/segmenttiming.htm)
- **I**。演奏位置表示とメトロノームは有効な拍子を持つ Segment の Start と拍子イベントから位相を求める。制御が始まっても、その Segment の最初の拍子イベントに達するまでは Primary 側の拍子を使う。制御の終了後は Primary の Style Track または既定の4/4に戻る。表示する小節番号は拍子の参照先が変わると切り替わる。編集カーソルは編集中の文書時刻を使う。
- **I**。SegmentRef の Grid／Beat／Bar は、同じ Track Groups に専用の拍子がある場合、その文書内の拍子で解決する。専用の拍子がない場合は物理時刻で起動を予約し、制御側、Primary、参照を置いた Segment の有効な拍子を順に探す。拍子の参照先が変わると、待機中の参照も次の境界を求め直す。小節や拍の途中で拍子が変わる位置は新しい境界となる。拍を整数 tick で等分できない場合も、設定した数の Grid を拍に配分する。

カーソル再生時の過去の SegmentRef は所有 Segment の拍子で復元する。過去に終了した制御の拍子や、一度通過した境界の履歴を含む厳密な復元は残っている。範囲 WAV は制御区間を含む曲の先頭からレンダリングして、待機中の参照を復元する。Count-in は開始前の文書拍子を使う。残る起動フラグと複数時計の全区間追従は別途接続する。

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各107件、core ASan／UBSan 106件が成功した。オフライン音声は51件。新しい試験では、制御側の非ゼロ Start と遅い最初の拍子、Grid／Beat／Bar、専用 Time Signature Track の優先、拍子だけの Segment、グループ、拍子をまたぐ予約、メトロノーム、境界停止、Secondary と Direct Transition の Grid 起動を検査した。callback 内の確保・解放は0件だった。
- ネイティブの保存物と範囲 WAV を使う試験では、Track Groups が一致する Grid 参照と異なる Grid 参照が別のフレームで発音し、範囲を書き出しても同じ発音を再現することを確認した。
- Release GUI で `Shared Meter Proof` を保存し、別プロセスで再読込した。2回の Core Audio 再生では、拍子切替前・制御中・終了後を含む各79回の位置観測が独立計算と一致し、各12,000フレームの DLS 発音を確認した。起動と経路のドロップは0件だった。制御中に手動の `Next Grid` を選び、Secondary が始まることも画面で確認した。
- 独立 RIFF 解析で Primary に Time Signature Track がないこと、Control Secondary の Start が192 tick、最初の拍子が384 tickの3/8、Track Groups と起動フラグを確認した。48 kHz の WAV は44,000・48,000・60,000・108,000フレームで発音し、全768,000フレームが元の DLS PCM からの計算と一致した。76,250フレームの範囲 WAV は同区間と一致した。Project と4文書の SHA-256 は再読込と書き出しの前後で一致した。入力、callback ログ、照合コードは `local/evidence/r6-shared-meter/` にある。
- Release 版の30秒負荷試験は48 kHz／256 frames、8 Sequence Track、最大64 voicesで実施した。5,625 callback と14回の編集で処理期限超過は0件、最長 callback は0.50 msだった。

スピーカー出力の録音・聴取、物理 MIDI 機器、Windows 原版の動的比較は未実施。
