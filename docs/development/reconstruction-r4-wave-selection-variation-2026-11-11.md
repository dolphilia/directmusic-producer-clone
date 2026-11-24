# Wave イベントの複数選択と Variation 試聴

## 操作と文書

- Timeline の Wave レーンで Shift または Command を押しながらクリックすると、Part をまたいでイベントを選択・解除できる。Select All は選択レーン内の全イベントを対象にする。複数選択中は本体をドラッグして一括移動し、単一選択では右端をドラッグして長さを変える。移動は基準イベントに一度 Snap をかけ、共通の tick 差分を各イベントの時刻方式へ変換する。Option または Snap: None では、可能な範囲で実時間の端数も保持する。
- Cut／Copy／Paste／Delete は選択全体を処理する。貼り付けでは最も早いイベントをカーソルに置き、開始位置の間隔を元の時間単位で保つ。貼り付け先は1つの Part とし、全イベントの時刻方式・PChannel・Part 設定・Track 設定が一致する場合に確定する。基準フォルダが異なる filename 参照や、設定の合わないイベントが含まれる場合は、一括で拒否する。複数移動・切り取り・貼り付け・削除は各1回の履歴に収める。
- Wave Track 窓の `Event Variations (hex)` はイベントの所属ビットを編集する。Part 側の有効ビットとイベント側の所属ビットの共通部分で発音対象を決める（D）。新規配置は選択中の Variation が Part で有効ならそのビットを使い、他の場合は Part の最初の有効ビットを使う。[Wave Part の形式](https://learn.microsoft.com/en-us/previous-versions/ms808217%28v%3Dmsdn.10%29)・[Wave イベントの形式](https://learn.microsoft.com/en-us/previous-versions/ms808216%28v%3Dmsdn.10%29)
- `Wave Var.` はアプリ起動ごとに 1 から始まる、1〜32 の手動試聴設定（I）。Primary の再生中は現在位置を維持して切り替え、Secondary と Transition は予約時の選択を使う。音声書き出しは開始時に選択と文書の版を取得する。RIFF には Part とイベントのマスクを保存する。Part の lock 識別子、選択モード、Track flags の自動動作は後続作業とする。

## macOS での確認

Apple M1 Pro／macOS 15.6.1。CTest は Debug／Release 各74件、JUCE なしの ASan／UBSan は73件。`wave_selection` は clock-time と music-time の一括編集、失敗時の RIFF 保全、貼り付け時の端数、履歴を検査した。`wave_variations` は Variation 1／32、Part の無効ビット、未選択の参照、選んだ PCM の書き出しを検査した。

Release GUI で2イベントを Shift 選択し、0.25／1.0秒付近から 0.5／1.25秒へ移動。切り取りと貼り付けで 2.5／3.25秒へ置き、1回の Undo で貼り付けを戻してから Redo した。2件目のマスクを `2` から `3` に編集し、Segment と Project を保存した。独立した RIFF 検査で、各保存物の変更が対象イベントの開始位置とマスクに限られることを確認した。

48 kHz の実 Core Audio callback で Primary を再生したまま Variation 1 から 2 へ切り替えた。出力ピークは `0.0793821` から `0.1577701` に変わり、Stop 後は `0`。GUI から各 Variation を8秒・ステレオ 16-bit PCM へ書き出し、計 **1,536,000 sample** を独立計算と照合して int16 誤差は両方 `0`。別プロセスで Project を読み直し、Variation 1 の再書き出しは GUI 出力と全バイト一致した。証拠は `local/evidence/r4-wave-selection-variation/` に置いた。音響録音・聴取と Windows 原版の動的比較は未実施。
