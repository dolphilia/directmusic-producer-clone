# UIF-06-71 Chordの半音上げ・Flats・第4段の白鍵

## 原版の資料と比較入力

O。図38は第2小節第2拍のChordの上スピンを1回押した状態で、Sharpsのまま `2C#` になり、各段の赤い鍵が半音上へ移る。図39はFlatsを選んで `2Db` になった状態で、名前は `M`。図40では左鍵盤の第4段の白鍵だけが1つ赤く増える。本文の保存結果は3840 tick、4段のrootが13、第1〜3段が `0x91`、第4段が `0x99`。本文と3図を個別に確認し、調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md#chordscale-と-chord-inversion) · [図38](../../legacy/windows/docs/analysis/original-gui/figures/harm-38-chord-root-up.jpg) · [図39](../../legacy/windows/docs/analysis/original-gui/figures/harm-39-chord-flats.jpg) · [図40](../../legacy/windows/docs/analysis/original-gui/figures/harm-40-chord-key-toggle.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-71/reference.sha256)

L・I。原版の生SGPは前ケースで不在を確認したため、UIF-06-70で保存した合成Project2を両幅で複製した。macOS 15.6.1のReleaseで、1280／900 pt、停止中のSegment1、子窓最大化とSequence 3行の折り畳みを再現した。図40の白鍵を、原版本文のパターン差 `0x91` → `0x99` とroot 13からE2に対応させた。[前ケースの保存値](ui-fidelity-uif-06-70-2026-11-15.md#保存別起動と判定)

## 画面と操作

L。修正前も半音上げと白鍵の編集はできた。ルート欄には `2C♯`・`2D♭` が出て、選択鍵の赤は暗めだった。ルート欄の表記を原版の `2C#`・`2Db` に合わせ、Chord/Scaleの4段で選択鍵を明るい赤に変更した。鍵のアクセシビリティ名には引き続き音楽記号を使う。[修正前のFlats](../../local/evidence/ui-fidelity/UIF-06-71/wide-baseline-flats.jpg) · [鍵の配色](../../apps/desktop/src/editors/ProducerProperties.cpp#L2099) · [ルートの表記](../../apps/desktop/src/editors/ProducerProperties.cpp#L4780)

L。両幅で第2小節第2拍を選び、F11で2C・M・Sharpsの初期状態を確認した。上スピンを1回クリックすると `2C#` と4段のルート・構成音が半音移動した。Flatsに切り替えると `2Db` になり、名前Mと選択鍵の音高は保持された。第4段のE2をクリックするとその鍵が赤くなり、第1〜3段のE2はオフのまま。修正後の両幅の採取画像で同じ鍵の赤を確認した。[半音上げ](../../local/evidence/ui-fidelity/UIF-06-71/wide-root-up.jpg) · [Flats](../../local/evidence/ui-fidelity/UIF-06-71/wide-flats.jpg) · [900 ptの白鍵編集](../../local/evidence/ui-fidelity/UIF-06-71/narrow-key-toggle.jpg)

## 保存、別起動と判定

L。独立したRIFF読取で、両幅ともグループ1の同じ1件が3840 tick、0起点の小節1・拍1、名前Mで保存された。4段のroot 12→13とscale root 0→1、第4段のパターン `0x91` → `0x99` で合計9バイトだけ変わった。他の8トラック、ChordのTrack Key、Segment2.sgpは全バイト一致した。Project2.proの差はSegment1参照の更新時刻とサイズの欄に限られた。両幅の最終SGPは全バイト一致し、Release CTestは145件すべて成功。[独立したRIFFとプロセスの照合](../../local/evidence/ui-fidelity/UIF-06-71/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-71/ctest-release.log)

L。別起動でも移調と第4段の鍵が復元された。現行MacのFlatsは画面内の設定で、別起動直後はSharpsの `2C#` に戻った。同じ画面でFlatsを選び直すと `2Db` に変わり、Treeに未保存マークは付かなかった。[別起動直後](../../local/evidence/ui-fidelity/UIF-06-71/narrow-reopened-properties.jpg) · [Flatsを選び直した画面](../../local/evidence/ui-fidelity/UIF-06-71/narrow-reopened-flats.jpg)

図38〜40を目視し、累計7／22。半音上げ、画面内のFlats切替、第4段だけの編集と保存は修正して受入。別起動時のFlatsの復元、上スピン直後のルート欄の青い選択、前ケースで記録した補助ボタンと外観の細部、原版生SGPとの直接比較は保留。[資料台帳](../plans/macos-original-gui-source-register.md)
