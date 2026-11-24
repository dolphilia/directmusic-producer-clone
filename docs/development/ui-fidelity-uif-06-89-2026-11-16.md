# UIF-06-89 別起動後のChordmap・Signpost・ChordとProperties

## 原版と比較入力

O。図84では、専用Project2を別起動し、Project TreeのSegment1を開くと、Chordmap行の第1小節に `Chordmap1`、Signposts行の第2小節先頭に `^F`、Chord行の同小節第2拍に `2DbM` が見える。子窓は最大化され、赤い位置線は先頭にある。図86は391×200 pxの `Chordmap Properties` で、1タブの候補欄に `Project2: Chordmap1 Major`。図87は同寸の `Signpost Group Properties` で、左にF、右に `Precede Signpost with Cadence` のオンを示す。本文には選択への追従と、図90にある `Medium High` の復元も記録されている。本文と今回の3枚のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#保存と別起動) · [図84](../../legacy/windows/docs/analysis/original-gui/figures/harm-84-segment-reopened.jpg) · [図86](../../legacy/windows/docs/analysis/original-gui/figures/harm-86-reference-reopened.jpg) · [図87](../../legacy/windows/docs/analysis/original-gui/figures/harm-87-signpost-reopened.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-89/reference.sha256)

L。UIF-06-88でChordmap参照を復元したProject2を幅ごとに複製し、専用の表示設定にあるパスを比較用コピーへ向けた。設定に保存されたズームと編集位置を引き継いだ。2回とも `--open` を省き、ケース専用の別プロセスを起動した。比較用アプリに固有の識別子と署名を付け、署名に伴う差を除くMach-OがUIF-06-88および現在のReleaseビルドと一致することを確認した。[保存済み入力](ui-fidelity-uif-06-88-2026-11-16.md#保存値と判定) · [入力ファイルのハッシュ](../../local/evidence/ui-fidelity/UIF-06-89/input-state.json)

## 3トラックの復元とPropertiesの追従

L。macOS 15.6.1、1280／900 pt、Retina 2×で確認した。起動後にProject2を展開すると、Chordmap1.cdpとSegment1.sgp、Segment2.sgpが出た。TreeからSegment1を開いた直後、両幅の通常子窓に3行が並び、3つのラベルが原版と同じ小節・拍に表示された。比較のため子窓を最大化し、同じ配置を確認した。Mac版は手動で子窓を最大化するまで通常枠で開き、保存済みの編集位置 `1:1:389`／`1:1:760` とズームを復元した。図84の先頭位置とは異なる。[通常幅を開いた直後](../../local/evidence/ui-fidelity/UIF-06-89/wide-open-overview.png) · [通常幅の最大化](../../local/evidence/ui-fidelity/UIF-06-89/wide-maximised-overview.png) · [狭幅の最大化](../../local/evidence/ui-fidelity/UIF-06-89/narrow-maximised-overview.png)

L。両幅でChordmapの参照セルを選んでF11を押すと、391×200 ptのモデルレス窓に `Project2: Chordmap1 Major` が表示された。窓を閉じずに第2小節のSignpostセル、Signpostsヘッダーと順に選ぶと、窓はF・Cadenceオン、次いでGroup 1のTrack Propertiesを表示した。Audition Settingsをクリックして `Medium High` を照合し、参照セルへ選択を戻すと同じ参照名が再表示された。表示中の窓をクリックして採取し、対象の切替にF11を押し直す必要はなかった。タイトルバーはmacOS標準を使う。[通常幅の参照](../../local/evidence/ui-fidelity/UIF-06-89/wide-reference.jpg) · [狭幅のFとCadence](../../local/evidence/ui-fidelity/UIF-06-89/narrow-signpost-properties.jpg) · [ヘッダーへ追従](../../local/evidence/ui-fidelity/UIF-06-89/narrow-track-properties.txt) · [Activity Level](../../local/evidence/ui-fidelity/UIF-06-89/narrow-activity.txt) · [参照セルへ復帰](../../local/evidence/ui-fidelity/UIF-06-89/narrow-reference-followed.txt)

## 保存値と判定

L。起動、閲覧、通常終了の前後で、各幅のPRO、CDP、2本のSGPは全バイトと更新時刻が一致した。独立したRIFF読取で、参照時刻0と `DMRF` の名前・ファイル名・CDPのGUID、 `sgnp` の3072 clocksと `0x8020`、 `pspd` の値1、Chordの3840 clocksと4サブコードのroot 13を確認した。MacのSegment1は2538バイト。原版本文は2442バイトと `jzfr` を記録し、Macの `pfrf` は `stmp` と `DMRF` を持つ。リンク先の原版SGPを作業ツリーで確認できず、バイト単位の直接比較は保留。Release CTestは145件成功した。[独立照合の結果](../../local/evidence/ui-fidelity/UIF-06-89/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-89/ctest-release.log)

図84・86・87を目視し、この資料の31／31枚の目視を完了。別起動後の3トラックの値・配置とモデルレス窓の追従は既存実装で一致として受入。図84で子窓が最大化されていた条件と編集位置の差、文字・タイトルバーなどの外観差は保留した。原版の子窓最大化の再現条件は操作記録を取得できたときに照合する。このケースのアプリコード差分はない。[資料台帳](../plans/macos-original-gui-source-register.md)
