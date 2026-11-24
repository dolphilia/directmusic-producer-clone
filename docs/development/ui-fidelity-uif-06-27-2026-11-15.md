# UIF-06-27 ChordのKeep Constant

## 原版の操作と保存値

O。図32〜35を個別に目視した。すべて1280×752 px。SSBirdの第1小節の `1CM7` で右クリックすると、`Keep Constant` の `MIDI Notes (M)` にチェックがあり、ヘッダーは `(M) Chords`。Chord Propertiesの `Chord/Scale` でルートの上スピンを押すと `1C♯M7` に変わり、PChannel 12のノートはC5の行に残る。UndoでCに戻した後に `Functionality (F)` を選ぶとヘッダーは `(F) Chords`。同じスピン操作で目印は一段上へ動く。原版本文では両モードの4サブコードのrootが0→1。Mで56件の `wMusicValue` が変わり、Fではノートレコードが基準と一致する。本文と4図をコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のSHA-256と照合した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md#chord-の-keep-constant) · [図32](../../legacy/windows/docs/analysis/original-gui/figures/partf-32-keep-menu.jpg) · [図33](../../legacy/windows/docs/analysis/original-gui/figures/partf-33-keep-midi.jpg) · [図34](../../legacy/windows/docs/analysis/original-gui/figures/partf-34-keep-functionality-mode.jpg) · [図35](../../legacy/windows/docs/analysis/original-gui/figures/partf-35-keep-functionality.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-27/reference.sha256)

D。同梱HelpのMはChord変更時にMIDI音高を保持する。FはChordとScaleの関係を保持し、音高は変更後の和声に従う。[Keep ConstantのHelp](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/keepconstantoption.htm)

## macOS Release版の実装と照合

L。UIF-06-25のVariation 3保存版を幅ごとに複製した。修正前は `(M) Chords` の文字とルート変更の入口があり、パターンロールは固定Cで音高を求めていた。修正版ではグループが交差するPatternを持つChord行に `Keep Constant` を追加し、チェックとヘッダーを連動させた。`Chord Properties` の `Chord/Scale` で、名前と上下スピン、Sharps／Flats、上から4・3・2・1の鍵盤をまとめた。Timeline上のノートの表示と入力は該当時刻のChordとSubChord Levelを参照する。MはChord変更とMusic Valueの補正を一つのUndo操作にまとめる。I。M／Fの選択は文書パスとトラックに対応するMacの表示設定に記録する。今回の独立PartのGUIDは保持した。共有Partで参照ごとに必要なMusic Valueが異なる場合は既存のリンク解除処理で分離する。[修正前のProperties](../../local/evidence/ui-fidelity/UIF-06-27/baseline-chord-properties.jpg) · [選択メニュー](../../apps/desktop/src/editors/Timeline.cpp#L6889) · [Music Valueの補正](../../modules/formats/src/chord.cpp#L227) · [共有Partの回帰試験](../../tests/segment_edit_tests.cpp#L572)

L。1280／900 ptとも小節幅を約59 ptに合わせ、Mの初期チェックを確認した。上スピンで `1C♯M7` に変更しても12のC5の画素位置は同じだった。Chord行へ戻ってUndoするとCに戻り、保存したSGPは元と全バイト一致。続けてFを1280 ptではクリック、900 ptではサブメニューの矢印とReturnで選んだ。Fを選んだ時点ではCとノート位置を保持し、上スピンの後で11 pt上へ移った。900 ptではFでのUndo／Redoも行った。M／Fの4保存版を別起動し、チェック、Chordとノート位置を確認した。[初期チェック](../../local/evidence/ui-fidelity/UIF-06-27/wide-menu-m.jpg) · [MでC♯に変更](../../local/evidence/ui-fidelity/UIF-06-27/wide-midi.jpg) · [F選択直後](../../local/evidence/ui-fidelity/UIF-06-27/narrow-mode-f.jpg) · [FでC♯に変更](../../local/evidence/ui-fidelity/UIF-06-27/narrow-functionality.jpg) · [Fの別起動とProperties](../../local/evidence/ui-fidelity/UIF-06-27/wide-f-final-properties.jpg) · [画面状態](../../local/evidence/ui-fidelity/UIF-06-27/accessibility.json)

L。両モードの4サブコードのChord RootとScale Rootは0→1。SGPの差はMでサブコードの8バイトと、全56音のMusic Value各1バイト。Fではサブコードの8バイト。ノートの時刻・長さ・Variation、PChannel 11・12・10の参照順とPart GUID、曲線、他20ファイルを保持した。PROの差はSSBirdのファイル更新情報。基準、Undo後、M、Fの4条件をRIFFのバイト単位で照合した。[保存と画素の検証](../../local/evidence/ui-fidelity/UIF-06-27/verification.json)

L。両幅の別起動で `Play From Start` からMIDIを収録し、PChannel 12の1,728～1,919 tickがMでキー72、Fで73と確認した。MのSMFはUIF-06-26のCの収録と全バイト一致。48 kHzのCore Audio callbackでは両モードともDLS PCMを生成した。0～4,608 tickの48 kHzステレオWAVは172,800フレーム。Mは基準と全バイト一致し、FではPCMが変わった。同じモードのSMF／WAVは両幅で全バイト一致した。Release CTestは145件成功。[MのSMF](../../local/evidence/ui-fidelity/UIF-06-27/wide-m.mid) · [FのSMF](../../local/evidence/ui-fidelity/UIF-06-27/wide-f.mid) · [WAVとcallbackの検証](../../local/evidence/ui-fidelity/UIF-06-27/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-27/ctest-final.log)

## 受入と残項目

図32〜35のM／Fの切替、スピンでの転調、ノートの表示・保存・Undo・別起動・再演奏を修正して受入。原版のChordメニューにはCut／Copyや `Hide from Chord Rhythm` があり、今回の照合はKeep ConstantとChord Propertiesの入口を対象とした。浮動窓にはMacのタイトルバーと共通のプロパティタブがある。原版での再実行、原版の保存実物、実音の録音・聴取は未照合。次は図36と38〜40で別起動からProjectの閉鎖まで照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
