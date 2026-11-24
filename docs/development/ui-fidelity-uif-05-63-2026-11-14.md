# UIF-05-63 新規Wave Trackと未割当のWave項目

## 原版の観測

O。FarmGameProjectで20小節のSegmentを作り、Add New TracksのWave Trackを選ぶ。TimeSig 4/4の下に、グループ1、PChannel 1（Oboe）のPartが展開済みで表示される。2段32個のVariation、レイヤーa、無名の行、細いGrid線がある。第2小節の波形面で右クリックするとInsertが有効。選ぶと第2小節の先頭に赤いEmptyが現れ、浮動Wave Propertiesが開く。Wave欄は空で、StartはBar／Beat／Grid／Tickの順に2／1／1／0。EndとLengthの数値欄は無効で空白。4枚を個別に目視し、操作順と初期値を調査本文で確認した。[トラック選択](../../legacy/windows/docs/analysis/original-gui/figures/wave-26-select-wave-track.jpg) · [新規Track](../../legacy/windows/docs/analysis/original-gui/figures/wave-27-empty-track.jpg) · [右クリックメニュー](../../legacy/windows/docs/analysis/original-gui/figures/wave-28-empty-insert-menu.jpg) · [未割当のEmpty](../../legacy/windows/docs/analysis/original-gui/figures/wave-29-empty-item.jpg) · [調査本文](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#新規-track-への挿入と時刻ループ編集)

D。配布版WaveStripMgr.dllのWave項目の書き出しでは、`waih` と `wvcu` の後、参照先ポインタが空の場合は参照書き出しを飛ばしてリストを閉じる。原版で未割当のまま保存したSegmentの実ファイルは今回の資料に含まれていない。I。Macでは参照を持たない `LIST wave` に長さ0の `waih` を保存する。付随する原版の `wvcu` はLoopの設計値を持つ項目で使う。未割当のWindows再読込は保留とする。[DLL照合箇所](../../local/evidence/ui-fidelity/UIF-05-63/original-empty-save-disassembly.txt) · [DLLのSHA-256](../../local/evidence/ui-fidelity/UIF-05-63/original-empty-save-disassembly.sha256)

## macOS Release版の変更と照合

L。従来はPartが折りたたまれ、ポップアップのInsert Waveで参照の指定を求めていた。Add New Tracksから作ったWave TrackをMusic Timeにし、ネイティブの表示設定がないMusic Timeの先頭Partを展開する。波形面にGrid線を描き、右クリックは既存のProducer風ポップアップの行順に揃えた。Insertは選択レイヤー・小節位置・表示中のVariationを使って未割当を作り、Wave Propertiesを直接開く。参照を持つ項目は従来どおりファイルの解決・検証を行い、Emptyは発音対象から外す。[変更前](../../local/evidence/ui-fidelity/UIF-05-63/before-menu.jpg) · [挿入と保存形式](../../modules/formats/src/wave_track.cpp) · [Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [Wave Properties](../../apps/desktop/src/editors/WaveEditor.cpp)

L。1280 ptは右クリックからInsert、900 ptは空セルを選びOption＋Returnで挿入した。両幅で32個の初期ボタン、レイヤーaと無名の行、赤いEmpty、Startの2／1／1／0、空のWave欄、無効なEndとLengthを確認した。両方の保存ファイルを独立したRIFF解析で照合し、20小節（61,440 tick）、4/4、グループ1、PChannelの保存値0、時刻3,072 tick、長さ0、参照なしを確認した。比較用PROはSegment1の参照を追加し、各幅の既存20文書は全バイト一致。900 ptは別プロセスで開き直し、同じ赤い表示とF11のPropertiesを確認した。[1280 ptのTrack](../../local/evidence/ui-fidelity/UIF-05-63/wide-track.jpg) · [1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-05-63/wide-menu.jpg) · [900 ptの復元](../../local/evidence/ui-fidelity/UIF-05-63/narrow-detail.png) · [独立検査](../../local/evidence/ui-fidelity/UIF-05-63/verification.json)

L。空の参照が再読込・クリップボードで残ること、未割当の再生クリップが0件であること、壊れたDMRFを引き続き拒否すること、参照の確定で1件になりUndoで元のバイト列に戻ることを既存のWaveテストに追加した。GUIでもSfxCowを選びApply Placementで確定し、UndoでEmptyに戻した。Release CTestは145件成功。音声の条件はオフラインの再生クリップ検査で扱った。[SfxCowを確定した画面](../../local/evidence/ui-fidelity/UIF-05-63/main-assigned-smoke.jpg) · [CTest](../../local/evidence/ui-fidelity/UIF-05-63/ctest-release.log)

新規Trackと未割当の挿入・保存・再読込を修正して受入。MacはInsに相当するOption＋Returnを採用し、Propertiesは既存の下寄せ位置と高さを使う。音楽時刻のスピン、割当直後の即時反映と表示値は次のUIF-05-64で照合する。メニューのMerge VariationsとDelete Track(s)は無効表示で保留。Macでの原版互換ファイルの生成は、原版での再読込を別途確認する。
