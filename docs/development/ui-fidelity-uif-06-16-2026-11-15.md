# UIF-06-16 Pattern PartのInversion Boundaries

## 原版と保存形式

O。SEG-14の図30・31とPattern Trackの図10を再確認した。391 × 200 pxのPartタブで、Nameの下、Variationsの左にInversion Boundaries枠がある。Set automatically based on existing notesはオフで、その下にLow `C 0`、High `G 10` とそれぞれの上下スピンがある。左端から枠まで約12 px、枠幅は222 px。公開画像で確認できる状態は手動の既定値。[図30](../../legacy/windows/docs/analysis/original-gui/figures/patcc-30-part-properties.jpg) · [図31](../../legacy/windows/docs/analysis/original-gui/figures/patcc-31-part-properties-moved.jpg) · [Pattern Trackの図10](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-10-pattern-properties.jpg)

D。SDKのPartヘッダーに対応して `prth` の+151が上限、+152が下限。配布サンプルのSSBirdでは127と0、Heartlndの自動設定例では66と54などを確認した。同じPartの設計用 `pptd` の+132が自動設定で、`MIDIStripMgr.dll` の `0x420ddc` と `0x422ea9` が書き込み元と読み込み先を示す。既存の134／152バイトの設計チャンクと、PartRefやノートのバイト列を保持する。境界がない旧 `prth` は0〜127として読み、編集したときに必要なフィールドを補う。[MicrosoftのPart仕様](https://learn.microsoft.com/en-us/previous-versions/ms808203%28v%3Dmsdn.10%29) · [DLLと配布物の来歴](ui-fidelity-uif-06-15-2026-11-15.md#原版と入力) · [静的確認](../../local/evidence/ui-fidelity/UIF-06-15/midi-disasm.txt)

D・I。同梱Helpは自動設定時に最低音・最高音から全音ずつ広げると説明する。検体DLLの `0x423434`〜`0x4234f3` は解決済みの最低・最高音から半音ずつ取り、MIDI範囲に収め、最低12半音の間隔を確保する。スピンの `0x440076` と `0x44017f` も幅が不足すると反対側を調整する。Mac版はこの処理を採用し、自動設定時はピアノロールが使う編集中の基準の和声で音高を求める。保存済み自動境界は読み込んだ値を使い、ノートの追加・移動・削除やPlay Mode変更で再計算する。[原版Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/inversionboundaries.htm) · [旧ヘッダーと自動更新の形式検証](../../local/evidence/ui-fidelity/UIF-06-16/fixture.log)

## macOS Release版での表示と操作

L。UIF-06-15のSSBirdを複製した。1280 ptでは独立したPChannel 13、900 ptではPChannel 11の2参照を同一Part GUID・`ppfd` 1とした。別のPChannel 12を対照に残した。macOS 15.6.1のRetinaで、原版と同じ位置に222 pt幅の枠とLow／Highの音名、スピンを追加。浮動窓は391 × 200 pt、採取画像は782 × 400 px。[入力の作成](../../local/evidence/ui-fidelity/UIF-06-16/prepare.py) · [修正前](../../local/evidence/ui-fidelity/UIF-06-16/baseline.jpg) · [既定値](../../local/evidence/ui-fidelity/UIF-06-16/wide-initial.jpg)

L。1280 ptでチェック欄からTabでLowへ移動し、入力中の `C 5` をEscで `C 0` に戻した。欄のフォーカスと22ファイルの全バイト一致を確認。Lowのスピンで `C# 0`、TabとReturnで `C 5`〜`C 6`、上下キーで半音の変更を確認した。最終候補では1オクターブ幅からLowを上げると `C# 5`〜`C# 6`、Highを下げると `B 4`〜`B 5` に移った。Undo／Redoでペアをまとめて復元し、別起動で保存した `C 5`〜`C 6` が表示された。[取消し後のハッシュ](../../local/evidence/ui-fidelity/UIF-06-16/wide-cancelled-files.sha256) · [Low側のスピン](../../local/evidence/ui-fidelity/UIF-06-16/spin-up-final.jpg) · [High側のスピン](../../local/evidence/ui-fidelity/UIF-06-16/spin-down-final.jpg) · [1280 ptの復元](../../local/evidence/ui-fidelity/UIF-06-16/wide-reopened.jpg)

L。900 ptのBird Otherで自動設定をオンにすると `B 6`〜`D# 8` になり、手動欄とスピンを無効化。TabはVariation Lock IDに移った。オフにすると計算値で手動編集に戻り、オン／オフのUndo／Redoを確認した。独立したPChannel 12は手動の `C 0`〜`G 10` を保持。別プロセスでは共有するPatternとBird Otherに自動設定が復元された。保存差分は1280 ptの `prth` 2バイト、900 ptの同2バイトと `pptd` 1バイトだけ。曲線、ノート、色、PartRef、リンクフラグ、他20ファイルを保持した。PROには対象SGPの更新情報が反映された。[自動設定](../../local/evidence/ui-fidelity/UIF-06-16/narrow-automatic.jpg) · [900 ptの復元](../../local/evidence/ui-fidelity/UIF-06-16/narrow-reopened.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-06-16/accessibility.json) · [保存差分](../../local/evidence/ui-fidelity/UIF-06-16/verification.json)

## 演奏の結果と残項目

L。3コードと4音の試験用Segmentで、既定範囲のMIDI音高は順に60、79、49、81。GUIで60〜72を保存し、別起動で書き出すと60、67、61、81の固定音高を手で指定した対照と48 kHz、96,000フレームのPCMが全バイト一致した。上限を越えた79は67へ、下限を越えた49は61へ移り、Fixedの81は同じ音高で鳴った。保存版のCore Audio callbackで再生・停止・再演奏を確認した。Release CTest 145件成功。[試験用Segmentの生成](../../local/evidence/ui-fidelity/UIF-06-16/fixture.cpp) · [GUIで編集した範囲](../../local/evidence/ui-fidelity/UIF-06-16/render-ui-manual.jpg) · [書き出しWAV](../../local/evidence/ui-fidelity/UIF-06-16/render-ui/saved.wav) · [Core Audio callback](../../local/evidence/ui-fidelity/UIF-06-16/render-ui/core-audio.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-16/ctest-final.log)

UIF-06-16は配置、手動と自動設定、保存、通常のオクターブ移動を修正して受入。Chord Inversionの許可マスクとOverride Inversion Groupの一括移動は実装保留で、グループ指定済みのノートは従来の音高変換を使う。原版の境界編集・演奏の動的比較、独自のChord for Compositionを持つ入力での自動計算、実音録音・聴取は未照合。次はAdd New Part Displayで同じPartRefを別の行に表示する。[原版のChord Inversion](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/chordinversiontab.htm) · [資料台帳](../plans/macos-original-gui-source-register.md) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
