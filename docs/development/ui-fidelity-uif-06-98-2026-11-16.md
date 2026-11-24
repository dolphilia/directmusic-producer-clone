# UIF-06-98 Style1を参照するSegment2へのChord生成

## 原版と比較入力

O。図40ではSignpostsの次がStylesで、第2小節のFが濃く選択されている。図42ではSignpostsとStylesの間に `1: Chords (Key…` の行が入り、第2小節第1拍に `2CM` が現れる。Fの濃い選択帯は消え、Signposts行の淡い黄色、位置線、 `Style1`、 `121.00`、 `Band1` を保持している。両図を個別に目視し、本文と両図のSHA-256が調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致することを確認した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-compose-chords.md#style-を使った場合) · [図40](../../legacy/windows/docs/analysis/original-gui/figures/compose-40-style-before.jpg) · [図42](../../legacy/windows/docs/analysis/original-gui/figures/compose-42-generate-style.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-98/reference.sha256)

L。UIF-06-97の保存済みProject2を幅別に複製した。Segment2にChord TrackとPattern Trackはなく、時刻0のChordmap1とStyle1、時刻3072のF・Cadenceオフがある。Chordmap1は空のChord PathとFの候補 `2CM` 1件を持つ。変更前の通常幅でもCompose Chordsを1回押すと行と `2CM` が生成された。生成後のSignpostsは灰色で、Chord見出しは `1: Chords` だった。変更前の試行を取り消して終了し、入力5ファイルの全バイトと更新時刻を保持した。[比較入力](ui-fidelity-uif-06-97-2026-11-16.md#保存値と判定) · [変更前の生成結果](../../local/evidence/ui-fidelity/UIF-06-98/baseline-generated-crop.png)

## 生成直後の配置と選択

L・I。Compose Chordsの成功時にSignpostイベントの選択を解除し、実行したSignposts行の淡黄色を残すようにした。色はTimeline上の一時的な表示。内蔵PatternのないChord Trackの見出しに保存済みのKey Rootを使う `Key of …` を付けた。原版から読める範囲は `1: Chords (Key…` のため、後半の表記にはMac側の判断を含む。[選択解除と行表示](../../apps/desktop/src/editors/Timeline.cpp#L6632) · [見出しの実装](../../apps/desktop/src/editors/Timeline.cpp#L4698)

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×で、Fを選んでSignpostsヘッダーのCompose Chordsを1回押した。確認画面を介さず、SignpostsとStylesの間にChords行が現れ、第2小節第1拍に `2CM` が表示された。Fの濃い選択帯が消えて淡い黄色が残り、赤い位置線と位置表示はクリック前後で同じだった。内蔵Patternを持つSegment1の比較コピーでも、 `(M) Chords` の見出しとPatternの1音を保持して `2CM` を生成し、同じ選択解除と淡い黄色を確認した。試行後に取り消し、比較コピーは入力のまま終了した。[両幅の画面比較](../../local/evidence/ui-fidelity/UIF-06-98/timeline-comparison.png) · [内蔵Patternでの回帰確認](../../local/evidence/ui-fidelity/UIF-06-98/pattern-generated-crop.png)

## 保存値と判定

L。両幅でSegment2とProjectを保存した。独立したRIFF読取ではGroup 1のChord Trackが1本増え、第2小節第1拍の3072 clocksに名前Mの1件と4つのroot 12を確認した。Chord TrackのKeyはCDPのKeyと一致し、新しいChord Trackは両幅で全バイト一致した。既存6トラックとSegmentの他チャンクの全バイトは同じで、F・Cadenceオフ、ChordMap／Styleの参照、Tempo 121.00とBand1を保持した。Project2.proの差はSegment2の時刻とサイズ欄で、他の3文書の全バイトと更新時刻を保持した。[独立照合](../../local/evidence/ui-fidelity/UIF-06-98/verification.json)

L。両幅を別プロセスで開き直し、Chords行と `2CM`、Chord Propertiesの `2C` と `M` を確認した。別起動前後で各5ファイルの全バイトと更新時刻が一致した。Release CTestは `chord_map_compose` と `segment_composition` を含む145件が成功した。[通常幅の別起動](../../local/evidence/ui-fidelity/UIF-06-98/wide-reopened-crop.png) · [狭幅のChord Properties](../../local/evidence/ui-fidelity/UIF-06-98/narrow-reopened-chord.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-98/ctest-release.log)

図40・42を目視し、資料は15／17枚。Style1からの生成、配置、選択表示、保存値と別起動を修正して受入。原版見出しの後半の表記、枠と文字の細部、原版生SGPと実音の直接照合は保留。次のUndo／RedoはUIF-06-97の生成前コピーから同じセッションで行い、本ケースの生成後と照合する。[通常幅の生成後Project](../../local/evidence/ui-fidelity/UIF-06-98/wide/Project2.pro) · [狭幅の生成後Project](../../local/evidence/ui-fidelity/UIF-06-98/narrow/Project2.pro) · [資料台帳](../plans/macos-original-gui-source-register.md)
