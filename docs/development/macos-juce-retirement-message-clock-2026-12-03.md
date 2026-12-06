# Message WindowとClock Time警告のAppKit所有

ScriptのMessage Windowと、SegmentのLoopで負のClock Timeを入力したときの警告をAppKit窓に移した。Scriptの履歴、選択、Clearと、警告後の時刻入力へのフォーカス復帰は既存の処理を使う。本文と操作面はReskiaで描画する。[Message Window](../../apps/desktop/src/editors/ScriptMessageWindow.cpp) · [Clock Time警告](../../apps/desktop/src/editors/ProducerProperties.cpp)

先行は `8802dfe0…`。署名展開候補の実行ファイルは `2da124b2c2a1fe072e7e57eaf7ff08e946b02c29e00d9363e16f536a3510ccfe`、ZIPは `f7eb5a1249a926fb163e7ac7e3c67b17267cb0fc1b369b137a9eaaaee8fe38f9`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料321ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-message-clock-2026-12-03.tsv)

- 英語2×でスクリプトの未対応Routineと後続の正常な通知を表示し、選択行を含む専用診断PNGを採取した。日本語1×ではMessage Windowの本文と行の初回失敗から復旧し、長い一覧のスクロール、選択とClear、Command＋W後のRoutinesへの復帰を確認した。先行の英語2×でも同じ一覧操作を通し、全ケースでProject素材を保持した。
- 英語2×と日本語1×でClock Time Endへ−1を入力し、警告後に入力へ戻った。Escで5,000 msを復元した。候補はReturn、先行はOKの押下で警告を閉じた。英語2×で診断PNG、日本語1×で初回失敗からの復旧を確認した。試験後に2×へ戻した。
- 英語で有効な5,000.5 msを確定・保存し、別起動で読み直した。先行との保存SGPは全バイト一致し、SHA-256は `20499b1c68355708e32cc131d37289ac781a338598a36ff4b500106103158210`。
