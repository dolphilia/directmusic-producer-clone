# R6 Script Track の時刻指定起動

Segment の Timeline で `Edit → Insert → Track → Script` を選ぶ。Script ストリップをダブルクリックすると、Project にある Script とルーチンを割り当てられる。イベントの物理時刻、論理時刻、Prepare／Queue／At Time を指定する。Properties でも時刻と配送方法を変更できる。ドラッグでは物理時刻と論理時刻を同じ量だけ動かす。追加・移動・編集・削除は Segment の Undo／Redo と Project 保存に入る。

## 再現仕様

- **D／L**。DMTK の Script Track クラス、`LIST scrt/scrl/scre`、`scrh` の配送フラグ・論理時刻・物理時刻、`scrn` の UTF-16 ルーチン名、`LIST DMRF` を用いる。Track Groups、既存の Project association、ヘッダー末尾や未知チャンクを保持する。解決対象は Script のスナップショットで、Project 文書、埋め込み Container、ローカルの参照先を既存の解決経路で扱う。[DirectMusic SDK の Script Track List](https://documentation.help/DirectMusic/scripttracklist.htm)・[Windows 側の Script Track](../../legacy/windows/src/producer/script_track.cpp)
- **D／L／I**。物理時刻を配送の基準とする。At Time は物理位置のサンプルで検出し、Prepare は1秒、Queue は50 msを先行幅に選んだ。Queue は固定幅の Mac 近似。開始点とループの先頭で先行幅を切り詰め、ループ外のイベントは最終パスに送る。論理時刻は編集と報告に使う。明示的な停止や再生位置の変更で保留した通知を取り消す。参照時刻形式の Track と再生範囲外の位置は保持して診断する。[DirectMusic SDK の配送フラグ](https://documentation.help/DirectMusic/dmusioscripttrackeventheader.htm)・[DirectMusic SDK の Queue 時刻](https://documentation.help/DirectMusic/latencyandbumpertime.htm)・[旧 Windows の配送処理](../../legacy/windows/src/producer/native_script_track.cpp)
- **I**。音声コールバックは固定容量のキューにイベントを送る。VBScript 評価、ファイル解決、GUI 表示はメッセージスレッドで行う。実際の呼び出しにはコールバックとアプリの更新間隔に応じた遅延がある。Primary、Secondary、SegmentRef の再生インスタンスごとに独立した Script 状態を持ち、同じ再生のループ中は変数を維持する。再演奏は初期値から始める。失敗したルーチンは行番号を表示し、後続のイベントは演奏を続ける。キューの容量を超えた場合はカウンターと Transport のツールチップで報告する。
- **I**。WAV 書き出しは対応する Script の Play／Stop を同じ評価器・演奏処理で再現する。ルーチンは配送サンプルの直後に評価し、操作は次のサンプル以降に適用する。Grid／Beat／Measure 指定は演奏中の時計に従う。選択範囲の前も再生して変数や起動中の音を復元し、Primary 切替後は元の書き出し範囲を出力サンプルで進める。音声に影響し得るルーチンのエラーは時刻・ルーチン・診断を表示し、途中の出力を破棄する。音声を変えないルーチンでエラーが起きた場合は変数の変更を取り消して続ける。

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各114件、core ASan／UBSan 113件が成功した。オフライン音声55件。`transport_script_track` は3種類の配送位置、開始位置、ループ、入れ子の SegmentRef、プラン差し替え後の通知保持、停止、callback 中の確保・解放0件を確認した。`script_track_document` は外部 Script、物理・論理時刻、未知バイト、履歴、失敗後の変数維持、再演奏時の初期化、WAV の対象制限と既存出力の保護を確認した。
- Release GUI で `Step` を追加し、物理5376 tick、論理4992 tick、At Time を設定した。Undo／Redo 後に保存し、別プロセスの Properties で復元した。独立 RIFF 解析で6つのイベント、配送、2つの時刻、Track Groups、Script GUID とファイル名を照合した。
- 初回と再読込後の48 kHz Core Audio callback で、各11イベントの検出位置が期待する出力フレームと一致した。2回のゼロ除算はいずれも14行目を報告し、ループをまたぐ変数は1→2→3→4と進んだ。Script の Secondary 発音と個別停止、Primary 継続、Lyric 通知、自然終了を確認した。再読込後の短い再演奏は最初の通知で停止し、後続の通知と発音が残らなかった。Project と3文書のハッシュは検証前後で一致した。入力、callback のログ、照合スクリプトは `local/evidence/r6-script-track/` にある。

## WAV 書き出しの確認

- Debug／Release の CTest 各115件、core ASan／UBSan 114件が成功した。`script_track_wave` は 60 BPM の共有テンポ下で Prepare による起動待ちを取消し、Queue で指定した Beat から Secondary を重ねた。Secondary 自身の Script Track による追加発音、`IsPlaying` を使った個別停止、AtGrid の Primary 切替と切替先の Start を独立計算で照合した。途中範囲、取消し、実行中に解決した外部 Segment への上書き防止も確認した。
- Release GUI で保存済み Project を開き、全区間 0〜12288 tick と途中区間 3840〜7680 tick を 48 kHz stereo 16-bit WAV に書き出した。全区間384,000フレームを DLS PCM、PChannel のパン、ToolGraph のゲイン、AudioPath Send から独立計算し、最大 int16 誤差は0だった。Secondary は出力フレーム96,000で起動し、216,001で停止した。途中区間の120,000フレームは全区間の対応部分と一致した。出力と独立照合は `local/evidence/r6-script-track/gui/Timed Full.wav`、`gui/Timed Range.wav`、`wav-audit.py`、`wav-audit.json` にある。

S5 の実スピーカー出力の録音・聴取は未検証。
