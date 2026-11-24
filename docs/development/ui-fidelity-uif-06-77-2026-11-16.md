# UIF-06-77 Chordmapの網掛けと参照未設定セル

## 原版と比較入力

O。図16は第2小節の網掛けを右クリックした状態で、淡黄色の行とクリック位置の赤い線が見える。図17では第1小節のメニューでInsertが有効、Deleteが灰色。図18は `Chordmap` タブ1枚と空白の参照欄、図19は白い空の候補一覧。図21はPropertiesを閉じた後で、第1小節が黒く選択され、先頭に白い `Empty` と小節内の拍線が見える。5枚を個別に目視し、本文と画像のSHA-256を調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#chordmap-の空行と参照セル) · [図16](../../legacy/windows/docs/analysis/original-gui/figures/harm-16-map-hatched-menu.jpg) · [図17](../../legacy/windows/docs/analysis/original-gui/figures/harm-17-map-first-measure-menu.jpg) · [図18](../../legacy/windows/docs/analysis/original-gui/figures/harm-18-map-empty-reference.jpg) · [図19](../../legacy/windows/docs/analysis/original-gui/figures/harm-19-map-empty-options.jpg) · [図21](../../legacy/windows/docs/analysis/original-gui/figures/harm-21-map-empty-placeholder.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-77/reference.sha256)

L。UIF-06-76の合成Project2を複製した。macOS 15.6.1のReleaseで1280／900 pt、子窓最大化、停止中のSegment1を使った。ChordmapはTimeSigの下にあるgroup 1の空トラックで、Projectの文書は2つのSegment。変更前は片方向の斜線、3項目のセルメニュー、広いPropertiesに `Empty` と表示する既定のコンボだった。変更前の試行を破棄し、検証コピー3ファイルの全バイトと更新時刻を確認した。[比較入力](ui-fidelity-uif-06-76-2026-11-16.md#保存値と判定) · [変更前の行](../../local/evidence/ui-fidelity/UIF-06-77/baseline-second.jpg) · [変更前の参照欄](../../local/evidence/ui-fidelity/UIF-06-77/baseline-properties.jpg)

## 行の選択と候補一覧

L。両幅で第2小節の拍線を残した網掛けを右クリックすると、行が淡黄色になり、赤い位置線がクリック位置へ移動し、メニューは閉じたままだった。位置は1280 ptで `2:2:61`（3901 tick）、900 ptで `2:2:80`（3920 tick）。第1小節ではクリック位置にメニューが開き、原版の項目順・区切り・ショートカット表記、Insert有効とDelete灰色を確認した。`Delete Track(s)` はMacで無効表示とした。[1280 ptの網掛け](../../local/evidence/ui-fidelity/UIF-06-77/wide-second-detail.png) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-06-77/narrow-menu-detail.png) · [Timelineの描画](../../apps/desktop/src/editors/Timeline.cpp#L4781) · [セルのメニュー](../../apps/desktop/src/editors/Timeline.cpp#L5585)

L。Insertで391×200 ptのモデルレス `Chordmap Properties` が開き、`Chordmap` タブ1枚に空白の `Chordmap:` 欄が出た。幅222 ptの参照欄から高さ79 ptの白い一覧が開き、Escで一覧だけが閉じて参照欄へフォーカスが戻った。モデルレスを閉じると、第1小節の先頭に白い `Empty` が出た。第1小節の黒い選択に拍線が残り、第2小節からは淡黄色の網掛けが続いた。[1280 ptのProperties](../../local/evidence/ui-fidelity/UIF-06-77/wide-properties.jpg) · [900 ptの空一覧](../../local/evidence/ui-fidelity/UIF-06-77/narrow-options.jpg) · [Esc後のフォーカス](../../local/evidence/ui-fidelity/UIF-06-77/narrow-escaped.txt) · [900 ptのEmpty](../../local/evidence/ui-fidelity/UIF-06-77/narrow-placeholder-detail.png) · [参照欄の実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L5419) · [空一覧の描画](../../apps/desktop/src/appearance/ProducerLook.cpp#L226)

## 保存値と判定

L。両幅でSegmentとProjectを保存し、起動引数によるファイル指定を外して別PIDでProject2を復元した。第1小節に `Empty` が戻り、セルを選ぶと黒くなってF11で空白の参照欄が開いた。独立したRIFF読取では、Chordmap Trackの空の `LIST pftr` に `LIST pfrf` 1件が入り、その唯一の子は4バイトの `stmp=0` だった。`trkh`、`trkx`、既存8トラックと他のSegmentチャンクは全バイト一致。Segment1.sgpは24バイト増え、両幅の保存版は全バイト一致した。Project2.proの差はSegment1の保存時刻とサイズの欄に収まり、Segment2.sgpは全バイトと更新時刻が一致した。Release CTestは145件すべて成功。[別起動のEmpty](../../local/evidence/ui-fidelity/UIF-06-77/wide-relaunch-initial-detail.png) · [別起動の参照欄](../../local/evidence/ui-fidelity/UIF-06-77/wide-relaunch-properties.jpg) · [PID・RIFF・保存の照合](../../local/evidence/ui-fidelity/UIF-06-77/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-77/ctest-release.log)

図16・17・18・19・21を目視し、資料は累計5／31。小節ごとの右クリック、未挿入の空行、参照未割当の `Empty`、空一覧とEsc、保存・別起動を修正して受入。約22 pxの原版に対してMacの行高は24 ptを採用し、一覧の幅は原版画像224 pxに対し参照欄と同じ222 ptとした。タイトルバー・文字・網掛けの細部は近似。`Delete Track(s)` の有効化・実行、原版生SGPとの比較は保留。GroupとFlagsは図23・24で照合する。[資料台帳](../plans/macos-original-gui-source-register.md)
