# R6-01 Control Secondary の共有 Mute

Mute Track を持つ Segment を Timeline の SegmentRef で `Control Secondary` に指定する。起動区間中は、Track Groups と元の PChannel が該当する発音に、制御 Segment の消音・再割当・Original の状態を適用する。

## 再現仕様

- **D／L**。DirectMusic の Track は `GUID_MuteParam` を取得し、演奏中の制御 Segment の消音・再割当を参照できる。原版の保存記録と旧実装は `0xffffffff` の消音、元の PChannel への再割当による解除、下位 PChannel への再割当を示す。[DirectX SDK の Control Segments](https://documentation.help/DirectMusic/controlsegments.htm)・[DMUS_IO_MUTE](https://documentation.help/DirectMusic/dmusiomute.htm)・[旧 Windows の Mute 契約](../../legacy/windows/docs/analysis/mute-contract.md)
- **I**。最新の有効な Control Secondary に同じグループ・PChannel の状態があれば使う。該当する状態がない場合は、Primary、イベントを持つ Segment の順に Mute を参照する。制御区間の終了後は、その時点で有効な制御 Segment または各 Segment の Mute に戻る。明示的な Original は制御側の状態として扱い、親の消音を解除できる。
- **L／I**。Sequence の Note On、Wave の開始、Controller、Band の更新に適用する。再割当後の音符は宛先の DLS、Band 移調と Velocity Tool を使い、Band の patch は元の PChannel に紐付く。発音済みの音符と Wave は継続し、Note Off は発音時の宛先に送る。元チャンネル・Track Groups・音高で対応付けられる生 MIDI の Note On／Off も、発音時の宛先を引き継ぐ。実時間の Wave は実際に起動したサンプルで Mute を確認する。
- **I**。手動起動した Secondary は、Primary の callback から各サンプルの Mute 状態を受け取る。予約した Primary 切替をまたぐ callback では、参照される両演奏計画を Secondary の処理が終わるまで保持する。WAV の範囲書き出しは、範囲開始前も含めて同じ発音順序を処理する。

カーソル再生と再生中の文書差し替えでは、開始位置より前の保持音を各 Segment 自身のチェックポイントから復元する。過去の共有 Mute を含む保持音の完全な復元、MIDI 入力のエコーへの共有 Mute、Secondary から外部 MIDI 機器への出力は継続作業。R6-01 は共有 Chord／Command、拍子のフォールバック、追加の起動条件を続ける。

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各102件と core ASan／UBSan 101件が成功した。`transport_shared_mute` はグループ分離、親の消音を上書きする再割当と Original、DLS／Velocity Tool、Wave の消音、発音済みの Sequence と生 MIDI の Note Off、手動 Secondary、予約切替後の参照寿命を検査した。callback 中の確保・解放は0件だった。
- Release GUI で `Shared Mute Arrangement` の第2拍に `Mute Cue` を配置し、Project を保存した。独立した RIFF 解析で Play Flags `0x280`、768 tick、参照先の GUID・相対ファイル名、親子の Mute レコードを確認した。保存後と別プロセスでの再読込後に、制御区間の前後、無音、再割当先と元の DLS を Core Audio callback で照合した。各回の DLS 発音は240,000フレームで、起動・経路の超過は0件だった。
- 別プロセスの仮想 Core MIDI 受信先で各回10件の Note On／Off を照合した。消音中の新規 Note On は出力されず、すでに保持していた音の Note Off と再割当された音の Note Off はそれぞれ発音時の宛先に届いた。最初の Note On を起点とした期待時刻との差は最大1.01 msだった。
- GUI で書き出した48 kHz／16-bit stereo WAV の全384,000フレームを、元 DLS PCM からの独立計算と照合し、int16 誤差は0だった。再読込したプロセスで書き出した216,000フレームは全体の同区間と一致した。Project と3文書の SHA-256 は再演奏と書き出し後も一致した。入力、callback・仮想 MIDI のログ、照合コードは `local/evidence/r6-shared-mute/` にある。
- Release の30秒負荷試験は48 kHz／256フレーム・64音で実施した。14回の再生中編集が成功し、callback 処理超過は0回、最長0.502 msだった。

スピーカー出力の録音・聴取、物理 MIDI 機器、Windows 原版の動的比較は未実施。

後続の共有 Chord については[共有 Chord の実装記録](reconstruction-r6-shared-chord-2026-11-11.md)を参照。
