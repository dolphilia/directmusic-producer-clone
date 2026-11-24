# UIF-06-83 空のSignposts行と挿入の初期値

## 原版と比較入力

O。図28の空セルのメニューは Cut、Copy、Paste、Select All、Insert、Delete、Add Track(s)...、Delete Track(s)、Horiz Zoom In、Horiz Zoom Out、Properties の順で、InsertとDelete Track(s)は有効、Deleteは無効。図29は幅391・高さ200 pxのモデルレス `Signpost Group Properties`。単一の `Signpost Group` タブの中で、左の一覧が `1`、右の `Precede Signpost with Cadence` はオフ。本文では第2小節第2拍で挿入し、イベントは小節先頭、赤い位置線はクリックした拍に残る。2枚はいずれも切り出し画像。位置線と選択の照合には本文の記述を使用した。本文と画像2枚のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#signpost-の挿入cadence-トラック設定) · [図28](../../legacy/windows/docs/analysis/original-gui/figures/harm-28-signpost-empty-menu.jpg) · [図29](../../legacy/windows/docs/analysis/original-gui/figures/harm-29-signpost-insert.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-83/reference.sha256)

L。UIF-06-82のProject2を幅ごとに複製した。Segment1にChordmap1の参照、空のSignposts、既存のChordsと他トラックがある。変更前の1280 ptでは右クリックが共通メニューにつながり、ダブルクリックで挿入できることを確認した。変更前もGroup 1・Cadenceはオフだった。Propertiesには5タブ、時刻欄、CadenceのYes／No一覧があり、挿入後の位置線は `2:1:0` に移った。試行後にUndoし、変更前のコピーは4ファイルの全バイトと更新時刻が入力と一致した。[比較入力](ui-fidelity-uif-06-82-2026-11-16.md#保存値と判定) · [変更前のProperties](../../local/evidence/ui-fidelity/UIF-06-83/baseline-inserted.jpg) · [変更前の位置](../../local/evidence/ui-fidelity/UIF-06-83/baseline-closed.txt)

## メニュー、Propertiesと位置線

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×、子窓最大化で比較した。空の第2小節を第2拍付近で右クリックし、図28と同じ項目順と区切りを確認した。挿入後に同じセルを右クリックすると、操作可能な項目が `Insert` から `Delete` に切り替わった。Chordmapと同じメニュー描画と操作を再利用し、通常幅でChordmapセルのメニューと `Properties` から `Project2: Chordmap1 Major` を再確認した。[空セルのメニュー](../../local/evidence/ui-fidelity/UIF-06-83/wide-menu-detail.png) · [挿入済みセルのメニュー](../../local/evidence/ui-fidelity/UIF-06-83/wide-occupied-menu.txt) · [Chordmapの回帰確認](../../local/evidence/ui-fidelity/UIF-06-83/wide-chordmap-properties.txt) · [メニューの実装](../../apps/desktop/src/editors/Timeline.cpp#L3309)

L。メニューの `Insert` を選ぶと、既存のモデルレス窓に単一の `Signpost Group` タブが出た。両幅でGroup `1` とCadenceオフのチェックボックスを確認した。第2小節が黒地で選択され、先頭に白字の `1`、赤い位置線はクリック位置の `2:2:31`／`2:2:60` に残った。未選択のイベントでは下の背景と拍線が見える。図29の寸法を参考に、Mac版の窓はネイティブタイトルバーを含む391×200 pt、共通タブ、一覧、チェックボックスで組んだ。時刻のテキスト欄は図29に合わせて外し、イベント移動の既存処理は残した。InsとMacのOption+Return、横ズームのI／Oを入力経路に追加した。今回の挿入はメニュー、再表示はF11で検証した。[通常幅のProperties](../../local/evidence/ui-fidelity/UIF-06-83/wide-inserted.jpg) · [通常幅の選択と位置線](../../local/evidence/ui-fidelity/UIF-06-83/wide-selection-detail.png) · [狭幅の選択と位置線](../../local/evidence/ui-fidelity/UIF-06-83/narrow-selection-detail.png) · [Propertiesの実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L5311)

## 保存値と判定

L。両幅でSegment1とProject2を保存して通常終了し、`--open` を指定せず別プロセスで再開した。第2小節先頭の `1` と、セルを選んでF11を押した時のGroup 1・Cadenceオフを確認した。独立したRIFF読取では `sgnp` に3072 clocks、0起点の小節1、グループとCadenceの値 `0x00000100` の12バイトが1件入り、SGPは2514から2526バイトになった。Chordmap参照を含む他の8トラックとSignpost Trackのヘッダーは全バイト一致。PROではSegment1のファイル時刻・サイズ欄のみ更新され、CDP・Segment2は入力と全バイト・更新時刻が一致した。別起動前後で各幅の4ファイルの全バイト・更新時刻が一致した。ReleaseのCTestは145件成功。[狭幅の別起動](../../local/evidence/ui-fidelity/UIF-06-83/narrow-reopened-detail.png) · [別起動後のProperties](../../local/evidence/ui-fidelity/UIF-06-83/narrow-reopened-properties.jpg) · [保存値・PID・画像の検証](../../local/evidence/ui-fidelity/UIF-06-83/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-83/ctest-release.log)

図28・29を目視し、資料は累計18／31。メニューの並び、挿入直後のProperties、位置線と選択、保存と別起動を修正して受入。原版で有効な `Delete Track(s)` はMac版で無効のまま保留。原版のタイトルバーと文字の細部、原版生SGPとの直接比較も保留。Groupの一覧順とEnd／Enterの操作は図30・31に引き継ぐ。[資料台帳](../plans/macos-original-gui-source-register.md)
