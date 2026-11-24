# UIF-06-97 Style1を参照するSegment2でSignpostをFに設定する

## 原版と比較入力

O。図35は第2小節の空のSignpostsセルに追従した391×200 pxのモデルレス窓。単一の `Signpost Group` タブに `None` と灰色の `Precede Signpost with Cadence` がある。本文によると、Insert後はグループ1になりCadenceが有効になる。一覧をEnd → Enterで確定した図39では、Fが青く選択されCadenceはオフ。両図を個別に目視し、本文と両図のSHA-256が調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致することを確認した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-compose-chords.md#style-を使った場合) · [図35](../../legacy/windows/docs/analysis/original-gui/figures/compose-35-signpost-cell.jpg) · [図39](../../legacy/windows/docs/analysis/original-gui/figures/compose-39-group-committed.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-97/reference.sha256)

L。UIF-06-96のProject2を幅別に複製した。Segment2は時刻0でChordmap1とStyle1を参照し、空のSignpost Track、Tempo 121.00、Band1を持つ。変更前の通常幅ではChordmap Propertiesを開いた後に空の第2小節を選ぶと、トラック全体の `Signpost Track Properties` が出た。閲覧後も比較入力5ファイルは全バイトと更新時刻が一致した。[比較入力](ui-fidelity-uif-06-96-2026-11-16.md#保存値と判定) · [変更前のウィンドウ](../../local/evidence/ui-fidelity/UIF-06-97/baseline-empty-properties.jpg)

## 選択への追従とFの確定

L・I。Signpostsの見出しと小節セルを区別した。空セルも `Signpost Group Properties` に結び付け、`None` と無効のCadenceを表示する。空セルへのグループ指定は挿入から始める方式とし、空セルではグループ欄も読み取り表示にした。挿入済みのセルでは両方を変更できる。見出しは従来の `Signpost Track Properties` を開く。[選択の実装](../../apps/desktop/src/editors/Timeline.cpp#L5656) · [Propertiesの切替](../../apps/desktop/src/editors/ProducerProperties.cpp#L4466) · [空セルの表示](../../apps/desktop/src/editors/ProducerProperties.cpp#L5463)

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×で確認した。Chordmap Propertiesを表示したまま第2小節のSignpostsセルを選ぶと、モデルレス窓が391×200 ptのSignpost Group Propertiesに切り替わり、`None` と無効なCadenceが出た。通常幅はOption+Return、狭幅はセルメニューのInsertでグループ1を挿入し、Cadenceがオフのまま操作可能になることを確認した。物理Insertキーは検証環境から送出できなかった。両幅で一覧を開き、EndでFへ移動してReturnで確定した。Cadenceはオフのままで、Timelineの第2小節先頭は `F` になった。通常幅では見出しに切り替えると3タブが出て、第3小節の空セルの `None` を経て第2小節のFに戻れた。[空セルからFの復元まで](../../local/evidence/ui-fidelity/UIF-06-97/properties-comparison.png) · [通常幅の見出し](../../local/evidence/ui-fidelity/UIF-06-97/wide-track-properties.txt) · [狭幅のEnd](../../local/evidence/ui-fidelity/UIF-06-97/narrow-list-end.jpg) · [確定直後](../../local/evidence/ui-fidelity/UIF-06-97/narrow-f-properties.jpg) · [Timelineの比較](../../local/evidence/ui-fidelity/UIF-06-97/timeline-comparison.png)

## 保存値と判定

L。両幅で初期グループ1と最終のFを保存した。独立したRIFF読取で、`sgnp` に3072 clocks、0起点の小節1のレコード1件を確認した。グループマスクは1の `0x100` からFの `0x20` に変わり、Cadenceビットは両方でオフ。既存の他5トラックとSignpost TrackのGroup 1を全バイト保持した。Chordmap1とStyle1の参照、Tempo 121.00、Band1を保持し、Chord TrackとPattern Trackは作成されていない。Project2.proの差はSegment2のファイル時刻とサイズ欄だった。[独立照合](../../local/evidence/ui-fidelity/UIF-06-97/verification.json)

L。両幅を別プロセスで開き直し、第2小節の `F` とF11からのCadenceオフを確認した。各5ファイルの全バイトと更新時刻は別起動前後で一致した。Release CTestは `signpost_track` と `chord_map_compose` を含む145件が成功した。[通常幅の別起動](../../local/evidence/ui-fidelity/UIF-06-97/wide-reopened-crop.png) · [狭幅のProperties](../../local/evidence/ui-fidelity/UIF-06-97/narrow-reopened-properties.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-97/ctest-release.log)

図35・39を目視し、資料は13／17枚。モデルレスの追従、空セルからFの確定、保存と別起動を修正して受入。空セルのグループ欄の原版での操作、物理Insertキー、枠と文字の細部、原版生SGPとの直接比較は保留。次は保存したSegment2でCompose Chordsを実行し、追加されるChord Trackを照合する。[通常幅のProject](../../local/evidence/ui-fidelity/UIF-06-97/wide/Project2.pro) · [狭幅のProject](../../local/evidence/ui-fidelity/UIF-06-97/narrow/Project2.pro) · [資料台帳](../plans/macos-original-gui-source-register.md)
