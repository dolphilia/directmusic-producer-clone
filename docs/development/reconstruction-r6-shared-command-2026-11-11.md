# R6-01 Style Track と共有 Command

Segment の `Edit → Insert → Track → Style` で Style ストリップを追加する。ストリップのダブルクリックまたは `Insert / Assign Style Reference` で Project 内の Style を配置する。配置位置の変更、削除、Undo／Redo、Properties の Track Groups を使える。配置はネイティブの `LIST sttr/strf` に時刻と参照を保存する。編曲済みの StylePlayer 文書は保存済みの Sequence を演奏する。

## 再現仕様

- **D／L**。Style ベースの Segment は Style と Command Track を使い、演奏時に Groove 範囲や装飾から Pattern を選ぶ。演奏中の Groove の変更は次の Pattern 選択に反映される。Control Secondary の有効区間では制御側の Command を使い、一致するパラメータがなければ Primary を参照する。[Style-based Segments](https://documentation.help/DirectMusic/stylebasedsegments.htm)・[Setting and Retrieving Track Parameters](https://library.thedatadungeon.com/directx-2006-10/directmusic/htm/settingandretrievingtrackparameters.content.htm)・[Control Segments](https://documentation.help/DirectMusic/controlsegments.htm)
- **I**。Track Groups が交差し、現在時刻までに有効な Command を持つ Track を Track Position 順で探す。Control Secondary、Primary、Style Track の所有 Segment の順で探す。Groove／Range／Repeat は次の Command まで保持し、Fill 等の装飾は選択境界で一度適用する。グループが交差する制御 Track にまだイベントがない間もフォールバックする。[DMUS_COMMAND_PARAM_2](https://documentation.help/DirectMusic/dmuscommandparam2.htm)
- **I**。現在の Pattern はその長さまで演奏する。同じ Style Track の別の Style 参照が有効になった時刻では参照先を切り替える。Pattern のイベントは所有 Segment の音楽時刻から発音フレームに変換する。Style 所有 Band と DLS を使用し、発音時の共有 Chord と Mute を適用する。範囲 WAV は先頭から Pattern 選択の履歴を進め、指定区間だけを書き出す。

ライブの Variation は各 Pattern の準備時に一度選ぶ。カーソルからの再生はその Style 参照の直前小節を基準に復元する。過去の共有 Command や複数小節 Pattern の履歴を含む保持音の復元、Pattern をまたぐ音の尾、境界前のピックアップ、Segment 側の Band による差し替え、Style Track からの外部 MIDI 送信は残っている。準備上限は一つの Style に通常 Pattern 256個、一つの再生インスタンスに同時 Style Track 8本。共有拍子のフォールバックは後続の記録を参照する。[共有拍子と Next Grid](reconstruction-r6-shared-meter-2026-11-11.md)

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各105件、core ASan／UBSan 104件が成功した。オフライン音声は49件。追加試験はグループの異なる Command、Pattern の長さ、所有 Segment のテンポ変更、制御終了後の復帰、手動／SegmentRef の Secondary、ループと Panic、callback 内の確保・解放0件、ネイティブ参照の保存・再読込、範囲 WAV と外部 Style の上書き防止を検査する。
- Release GUI で `Style Arrangement` に Style Track を追加し、先頭に `Pattern Library` を割り当てた。Properties の位置変更と Undo／Redo を確認して Project を保存した。独立 RIFF 解析で Style の GUID・相対ファイル名、Control Secondary の位置・フラグ、参照先の Start と Command の時刻を照合した。
- 保存後と別プロセスでの再読込後に、Core Audio callback で各576,000 DLS 発音フレームを確認した。Control Secondary の開始後も2小節の Low が続き、次の Pattern が Fill、その次が High となり、制御終了後は Low に戻った。両回とも起動・経路のドロップは0件だった。
- GUI で書き出した48 kHz／16-bit stereo WAV の全576,000フレームは、元 DLS PCM からの独立計算と一致した。別プロセスで書き出した288,000フレームの範囲 WAV は全区間の該当部分と一致した。Project と4文書の SHA-256 は再演奏と書き出しの前後で一致した。入力、callback ログ、検証コードは `local/evidence/r6-shared-command/` にある。

スピーカー出力の録音・聴取、物理 MIDI 機器、Windows 原版の動的比較は未実施。
