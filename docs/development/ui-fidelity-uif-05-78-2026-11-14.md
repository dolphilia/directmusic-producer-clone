# UIF-05-78 Project Treeのファイル行とWave子ノードからのドロップ

## 原版の観測

O。SEG-14の追試2枚を個別に目視した。SfxAlarm.wvpのファイル行とSfxSheepの子ノードからレイヤーaへドラッグした試行では項目が加わらず、Segment1の編集面を保った。ファイル行ではTransportはSegment1のまま、Propertiesはファイル情報のDesign／Runtime。子ノードを選ぶとTransportがSfxSheepになり、PropertiesにWave／Info／Compression/Streamingと51,309サンプルを表示した。[ファイル行](../../legacy/windows/docs/analysis/original-gui/figures/wavef-10-file-drop.jpg) · [Wave子ノード](../../legacy/windows/docs/analysis/original-gui/figures/wavef-11-child-drop.jpg) · [追試本文](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-followup.md#波形のドラッグと選択)

O、D。後続の比較では全32または1・2の複数表示で未追加、Variation 1だけでファイル行からSfxAlarmの追加に成功した。子ノードは単独表示の空き位置でも未追加だった。別の追試には同じく単独表示のファイル行でも追加されなかった例がある。同梱Helpは、少なくとも1つのVariationを選択し、ファイル行と子ノードの両方を使えると説明する。今回のMusic Timeは実機の成功・不成立の記録に合わせ、単独表示のファイル行を使える条件にした。原版での追加成立条件全体と、ドラッグ中のカーソルは未確定。[後続比較の本文](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-drop-overlap.md#ファイル行からの追加と-variation) · [単独表示でも成立しなかった追試](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tree-variation-drop.md#project-tree-からのドラッグ) · [同梱Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/insertingwavesinthewavetrack.htm)

## macOS Release版の変更と照合

L。UIF-05-77のローカル入力を複製し、120 pt／小節、aのSfxCow・cのSfxSheep、空のPChannel 2で比較した。修正前は全32表示でもファイル行と子ノードの両方で追加され、SGPの項目数は2→3→4件だった。Project Treeからのドラッグ元を区別し、Music TimeのWave Trackでガイド表示と解放時に同じ判定を使うようにした。Waveのファイル行は既存のファイル情報ペインを共有し、Design／Runtimeとパス・日時・サイズを表示する。[変更前のファイル行](../../local/evidence/ui-fidelity/UIF-05-78/before-file.jpg) · [変更前の子ノード](../../local/evidence/ui-fidelity/UIF-05-78/before-child.jpg) · [ドロップの判定](../../apps/desktop/src/editors/Timeline.cpp#L1564) · [ファイル情報](../../apps/desktop/src/Main.cpp#L5394)

L。1280／900 ptとも全32表示では追加されず、ファイル行でTransportはSegment1、子ノードでSfxSheepに切り替わった。編集中のSegment1とカーソルを保ち、両方のPropertiesをF11で確認した。Variation 0件のファイル行、900 ptではVariation 1・2のファイル行も追加なし。Variation 1だけでは、同じ空き位置への子ノードのドロップで追加せず、ファイル行のSfxAlarmをレイヤーaに赤で追加した。Start `4:4:3:0`、End `5:3:3:-56` を確認した。[1280 ptのファイル行](../../local/evidence/ui-fidelity/UIF-05-78/wide-file-properties.jpg) · [900 ptの子ノードとTransport](../../local/evidence/ui-fidelity/UIF-05-78/narrow-all-child-main.jpg) · [SfxSheep Properties](../../local/evidence/ui-fidelity/UIF-05-78/narrow-child-properties.jpg) · [Variation 1・2](../../local/evidence/ui-fidelity/UIF-05-78/narrow-two-file.jpg) · [Variation 1の追加](../../local/evidence/ui-fidelity/UIF-05-78/narrow-one-file.jpg)

L。Music Timeのドロップで、物理開始はSnap位置、論理開始は属する拍の先頭に設定した。両幅で保存したSGPは全バイト一致し、SfxAlarmの物理開始11,904・論理開始11,520・長さ2,248 tick、所属マスク1、レイヤーa、参照GUIDが原版の後続記録と一致した。既存2項目と各21の依存ファイルは入力とバイト一致。起動時にProjectを指定しない別プロセスからFileの履歴で再読込し、Variation 1とSfxAlarmの時刻を確認した。[保存値の設定](../../apps/desktop/src/Main.cpp#L4303) · [RIFFの独立検査](../../local/evidence/ui-fidelity/UIF-05-78/verification.json) · [別プロセスの画面](../../local/evidence/ui-fidelity/UIF-05-78/reopen-alarm.jpg) · [別プロセスの時刻](../../local/evidence/ui-fidelity/UIF-05-78/reopen-alarm-properties.jpg)

L。Clock Timeは既存の合成Projectで回帰確認した。Variation 1・2の同時表示でファイル行のChimeをaの0.500秒、子ノードのPulseをbの1.000秒に追加し、両者のマスク3と参照を保存した。Release CTestは145件成功。[Clock Timeの回帰](../../local/evidence/ui-fidelity/UIF-05-78/clock-two-drops.jpg) · [既存のMac照合](reconstruction-gui-wave-tree-2026-11-12.md) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-78/ctest-release.log)

確認した条件を修正して受入。Music Timeのファイル行・単独Variationを使う判定は原版観測に基づく近似。押下中のカーソル、既存波形の上へのドロップ、単独表示で追加されなかった条件は引き続き照合対象とする。Wave File PropertiesはMacの既存の浮動ウィンドウを使うため、サイズ・位置・日時表記が原版と異なる。Waveエディターを開かずに子ノードを選んだ場合のWave欄は読み取り表示。次は同じPartの全選択と複数項目のPropertiesを照合する。
