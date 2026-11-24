# R4：Wave Part管理とイベントclipboard（2026-11-11）

Wave Track窓でPartを追加し、PChannel、音量、Variationマスクを編集できるようにした。Timelineは各Partを別レーンとして表示する。WaveイベントのCut／Copy／PasteはEditメニュー、ショートカット、右クリックから操作でき、Sequenceのclipboardと区別する。前段は[TimelineでのWave配置編集](reconstruction-r4-wave-strip-2026-11-11.md)。

## 文書と操作

[DMUS_IO_WAVE_PART_HEADER](https://learn.microsoft.com/en-us/previous-versions/ms808217%28v%3Dmsdn.10%29)では、PartにPChannel、音量、Variationマスクがあり、同じPChannelのPartを`dwIndex`で区別する（D）。新規Partに未使用のindexを付け、PChannel変更で衝突する場合だけ付け直す。Variationのlock・選択flagsと未知の拡張bytesは編集で保持する。参照だけを複製する操作は[旧Wave track契約](../../legacy/windows/docs/analysis/wave-track-contract.md)を参照した（L）。

- Wave Track窓のAdd Partは、選択PartのPChannel・音量・マスクを初期値として空のPartを追加する。Apply Partで値を確定。Delete Empty Partはイベントや未対応メタデータを持たないPartだけを削除する。クリップがあるPartは先に個別に編集・削除する。
- Insert at CursorはWave Track窓で選択したPartに入れる。Wave文書のInsert in PrimaryはTimelineで選択したWave Partを優先する。新規イベントはPartの最初の有効Variationに入る。現在の再生はVariation 1を選ぶため、他のマスクだけのイベントは保持されるが発音しない。
- コピーの対象は`waih`・`DMRF`・未知子を含むイベント全体。貼り付けでは開始時刻だけを変え、同じclock-timeまたはmusic-timeと、同じPChannel・Part設定・Wave Track設定を要求する。Partの識別番号は異なってよい。filename付きの参照は基準フォルダが異なる場合に拒否する。PCM自体は複製しない。
- 選択レーンの空き位置をクリックし、Pasteでカーソルへ配置する。末尾を越えると同じ履歴でSegment長を延ばす。CutとPasteはそれぞれ一回のUndo。失敗した貼り付けは文書・履歴を変更しない。clipboardはアプリ内で保持し、Projectを開き替えたときに破棄する（I）。

## 検証

Apple M1 Pro、macOS 15.6.1。Debug／Release CTest各**65件**、JUCEなしASan＋UBSan **64件**が成功。オフライン音声25件。追加した`wave_parts`は同PChannelのindex、未知データとイベントの保持、音量・経路、Variationマスク、空Part削除・Undo／Redoを検査した。`wave_clipboard`は実時間／音楽時刻、互換性の拒否、末尾延長、切り取り・貼り付けの履歴、offsetとloopが再生に届くことを検査した。

GUIで前段の作業Projectをコピーして検証した。

1. clock-timeのイベントをコピーし、music-timeのレーンへのPasteが拒否され、Projectに変更印が付かないことを確認した。同じ設定の空Part 2を追加し、カーソル2.25秒へPasteした。
2. 元の別イベントを1.875秒から切り取り、同じPartの1.5秒へPaste。中間状態を保存し、Undoを2回行うと1.875秒に戻った。
3. Part 2をPChannel 17・−6 dB・Variationマスク1に設定。同じ設定で追加した空Part 3を削除し、イベントを持つPart 2は残った。Insert at CursorでPart 2へ挿入し、Undoでその挿入だけを取り消した。Projectを保存し、Sequence音符のCopy／PasteとUndoも確認した。
4. Releaseの別起動で再読込し、先頭から再生。実Core Audio callbackでWave 72,000 frames、DLS 51,840 frames、停止後peak 0。独立RIFF照合で、最終の差分は追加Partとそのイベントのみ、中間保存物の切り取り・貼り付けでは指定時刻だけが変わったことを確認した。

48 kHz・4秒のWAVを左右**384,000 sample**照合した。追加Partの108,000〜132,000 framesはPCM・−6 dB・中央panから独立計算してint16差0。それ以外は前段の書き出しと全bytes一致した。ログと成果物は`local/evidence/r4-wave-parts/`、照合結果は`independent-audit.json`。音響録音・聴取や原版の動的比較は含まない。

残るWave範囲はPCM切り取り／貼り付け、DLS Waveとの変換、複数イベント選択、Variationの動的選択・lock・streaming等。R3 secondary／Transitionは独立して進める。R4のStyle所有BandはR5、S3の全工程回帰はR7で続ける。
