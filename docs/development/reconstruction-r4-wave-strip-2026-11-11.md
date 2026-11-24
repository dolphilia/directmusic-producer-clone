# R4：TimelineでのWave配置編集（2026-11-11）

SegmentのWave stripで、クリップ本体をドラッグして移動し、右端をドラッグして終了位置を変更できるようにした。Propertiesでは開始と長さをnative単位で入力できる。クリップをダブルクリックすると、そのクリップを選択した状態でWave Track窓が開く。Deleteで選択イベントだけを取り除く。いずれもSegmentの履歴に入る。

前段は[長時間書き出しと取消し](reconstruction-r4-audio-export-2026-11-11.md)。旧[Wave track契約](../../legacy/windows/docs/analysis/wave-track-contract.md)の時刻・配置・音源参照を引き継いだ（L）。操作中のプレビュー、端の当たり判定、Snap、Segment末尾の延長はMac版の操作仕様（I）。

後続の[Wave Part管理とイベントclipboard](reconstruction-r4-wave-parts-2026-11-11.md)で、PartごとのレーンとCut／Copy／Pasteを追加した。以下は配置編集段階の記録を保持する。

## 配置の規則

- 移動で変えるのは開始時刻だけ。長さの変更は右端を動かし、開始時刻と音源offsetを保つ。SnapはTimelineの設定を使う。Optionを押すかSnap: Noneでグリッドを無効にする。実時間のグリッドなし移動では、表示tickに丸められた分も保持する。
- music-timeの開始と長さはtick。clock-timeはTempoMapを経由して100 nsで保存する。実時間のWaveをテンポ境界の先へ移動しても秒単位の長さは変えない。音源offsetはどちらも100 ns。
- 操作中にRIFFは変更しない。マウスを離すと1回の文書コマンドになり、ドラッグ中のEscapeで取り消せる。右端を開始より手前へ動かしたときも長さは正とする。終了位置がSegment末尾を越えたら同じコマンドで末尾を延長し、Loopの明示値を保持する。
- 保存済みの参照・音源offset・loop・volume・pitch・reserved／logical time・未知拡張は保持する。Deleteはイベントだけを削除し、Wave音源や他のクリップは残る。変更のないドラッグでは文書や既存の末尾を変更しない。

## 検証

Apple M1 Pro、macOS 15.6.1。Debug／Release各**63件**、JUCEなしASan＋UBSan **62件**が成功。音声オフラインは23件。追加の`wave_timeline_edit`は120→60 BPMの境界をまたぐ時刻換算、実時間／音楽時刻、正の最小長、Segment末尾延長、Undo／Redo、未知bytesの保持、不正入力の無変更、再生プランのframe境界を検査した。

GUIでDLSとステレオWaveを含む作業Projectを編集した。

| 対象 | 操作と結果 |
| --- | --- |
| 1つ目のclock-time Wave | 0秒から0.25秒へ移動、長さ1秒から0.5秒へ短縮。2回のUndoで元に戻り、各Redoで移動と短縮を順に復元 |
| 2つ目のclock-time Wave | ダブルクリックでEvent 2とsource offset 0.5秒を確認。削除して保存した後、Undoで復元 |
| music-time Wave | 4,608→4,224 ticksへ移動し、768→384 ticksへ短縮。Propertiesで576 ticksへ変更し、Undoで384 ticksへ復元 |

保存したSegmentを独立したRIFF readerで照合し、編集前から変わったのは1つ目と3つ目の`waih`の開始・長さの4フィールドだけだった。削除版では2つ目のイベントだけがなく、他のデータは一致した。WaveとDLS音源ファイルは変更されなかった。

Releaseの別起動でProjectを開き、DLSとWaveの両方がCore Audio callbackで発音し、Stop後peak 0、再演奏で両方のframe数が増えることを確認した。0〜6,144 ticksを48 kHzの4秒WAVに書き出し、Waveの3区間（12,000〜36,000、90,000〜102,000、132,000〜144,000 frames）と移調済みDLSを独立計算し、左右**384,000 sample**で最大int16差1だった。証拠は`local/evidence/r4-wave-strip/`の`independent-audit.json`、`edited-audio-release.json`、保存物とログ。スピーカーの実音録音・聴取は未検査。

残るWave操作はイベントclipboard、Wave partの追加・管理、PCMの切り取り／貼り付け、DLS Waveとの変換、再生のvariation・streaming等。R3 secondary／Transition、R2の操作回帰、Styleと和声、R0の実音照合、R6〜R7を継続する。
