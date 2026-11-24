# UIF-06-14 Pattern PartのDefault Play ModeとChord Level

## 原版と入力

O。SEG-14の図33・34を新たに目視し、図30で初期配置を再確認した。391 × 200 pxのPartタブで、Variationsの下にDefault Play Modeがあり、初期値はChord/ScaleとChord Level 1。各一覧は欄の下に開く。Play ModeはChord/Scale、Chord、Scale、Pedal Point、Pedal Point Chord、Pedal Point Always、Fixedの順。Chord Levelは4、3、2、1の順で、原版では窓の下端で一部が切れた欄からも開けた。調査時はEscで閉じた。[Partタブ](../../legacy/windows/docs/analysis/original-gui/figures/patcc-30-part-properties.jpg) · [Play Mode一覧](../../legacy/windows/docs/analysis/original-gui/figures/patcc-33-default-play-mode.jpg) · [Chord Level一覧](../../legacy/windows/docs/analysis/original-gui/figures/patcc-34-chord-level.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#別プロセスでの復元と-part-タブ下部)

D。原版Helpでは両項目をPart内のノートの既定値として説明する。SDK形式では `prth` の `bPlayModeFlags` がPartに属し、`prfc` の `bSubChordLevel` が参照ごとに1〜4を0〜3で持つ。Play Modeの保存値は表示順に14、10、6、5、9、13、0。Pedal Point Chordの9はSDKヘッダーの `DMUS_PLAYMODE_KEY_ROOT | DMUS_PLAYMODE_CHORD_INTERVALS` に基づく。[原版HelpのPart Properties](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/partproperties.htm) · [Part仕様](https://learn.microsoft.com/en-us/previous-versions/ms808203%28v%3Dmsdn.10%29) · [PartRef仕様](https://learn.microsoft.com/fr-fr/previous-versions/ms807981%28v%3Dmsdn.10%29) · [SDKの定数](https://github.com/milliet/DDReader/blob/master/c/sdk-directx9/Include/dmusici.h#L2885)

L。1280 ptではUIF-06-13で保存したSSBirdのPChannel 13を使用した。900 ptではそのケースの重複PChannel版を複製し、Bird Otherの参照先GUIDをもう一方のPChannel 11とそろえ、実際にPartを共有する2参照を作った。PChannel 12と参照されなくなったPartも比較に使った。[SSBirdの来歴](ui-fidelity-uif-06-12-2026-11-15.md#原版と入力) · [派生入力の作成](../../local/evidence/ui-fidelity/UIF-06-14/prepare.py) · [原版資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-14/reference.sha256)

## macOS Release版での表示と操作

L・I。修正前のPartタブには両欄がなかった。既存の391 × 200 ptの浮動窓に枠を追加し、Variationsの直下に欄を縦に並べた。macOSのタイトルバーを使い、最下段の欄が窓内で全体を表示する位置に収めた。欄の下に開く一覧はPlay Modeが122 × 79 pt、Chord Levelが122 × 46 pt。原版の項目順を採用し、Tabで両欄を順に通過できる。対応する選択肢のない既存値は現在値として表示し、確定時に選択された値を書き込む。[修正前](../../local/evidence/ui-fidelity/UIF-06-14/baseline.jpg) · [1280 ptの初期表示](../../local/evidence/ui-fidelity/UIF-06-14/wide-initial.jpg) · [Play Mode一覧](../../local/evidence/ui-fidelity/UIF-06-14/wide-mode-menu.jpg) · [Chord Level一覧](../../local/evidence/ui-fidelity/UIF-06-14/wide-level-menu.jpg)

L。1280 ptでは各一覧で矢印を押してEscで閉じ、初期値と欄へのフォーカス復帰、22ファイルの全バイト一致を確認した。続けてPChannel 13でPedal Point AlwaysとChord Level 4を確定し、個別にUndo／Redoした。900 ptではBird OtherのScaleを一覧から選択し、浮動窓の最下段をクリックしてChord Level 2を確定。Undo／Redo後、同じPartを共有する別のPChannel 11ではScaleとChord Level 1、独立したPChannel 12ではChord/ScaleとChord Level 1を確認した。Lock IDとPlayは各参照に固有の表示を保持した。[取消し時のハッシュ](../../local/evidence/ui-fidelity/UIF-06-14/wide-cancelled-files.sha256) · [900 ptの共有先](../../local/evidence/ui-fidelity/UIF-06-14/narrow-shared-peer.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-06-14/accessibility.json)

## 保存・別起動と残項目

L。1280 ptと900 ptの両方で別プロセスから復元した。900 ptでは共有する両参照のScaleと、それぞれのChord Level 2・1を再確認した。入力との独立比較で、両SGPの全差分が `prth` のモード1バイトと対象 `prfc` のレベル1バイトであることを確認。ノートのMusic Value、Lock ID、Play、Group、Flagsを保持した。PROには対象ファイルの更新情報が反映され、他20ファイルは全バイト一致。Release CTest 145件成功。[1280 ptの復元](../../local/evidence/ui-fidelity/UIF-06-14/wide-reopened.jpg) · [900 ptの復元](../../local/evidence/ui-fidelity/UIF-06-14/narrow-reopened.jpg) · [独立検証](../../local/evidence/ui-fidelity/UIF-06-14/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-14/ctest-release.log)

UIF-06-14は表示・選択・保存を修正して受入。原版で確定した際の挙動と、Fixedをまたぐ切替時の既存Music Valueの扱い、モードやLevelによる発音は後続の和声再生で照合する。次はUIF-06-15でNote Colorを扱う。[資料台帳](../plans/macos-original-gui-source-register.md) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
