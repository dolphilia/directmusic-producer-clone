# UIF-06-11 PatternタブとLength・Time Signature and Grid

## 原版と入力

O。DirectMusic Producer 5.3.0.900の図11・13・14・15を個別に目視した。Patternタブは上から名前、Length 16、Time Signature and Grid 4/4と音符、Reset Variation Order on Playのオフが並ぶ。図11では名前が選択状態。Set Pattern Lengthでは上スピンで17になり、Cancel後のPatternタブは16に戻ってボタンにフォーカスがある。Set Part Time Signature and Gridには拍数4、Beat 4、グリッドの音符、右側にOKとCancelがある。原版のこの記録では長さと拍子を取り消している。[Patternタブ](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-11-pattern-track-tab.jpg) · [Lengthの上スピン](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-13-length-step.jpg) · [Cancel後](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-14-length-cancel.jpg) · [拍子とグリッド](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-15-timesig-dialog.jpg) · [原版資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-11/reference.sha256)

D・L。原版Helpの項目名、拍子の選択肢、Resetの説明を確認した。UIF-06-10で編集・保存した合成Project2を使用した。どちらもPatternは16小節、4/4・4グリッド、PChannel 1のPartが1件。1280 pt用のGroupは3、900 pt用は32で、それぞれ前ケースのFlagsを含む。[Pattern Track PropertiesのHelp](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/patterntrackproperties.htm) · [拍子とグリッドのHelp](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/settimesignatureandgriddialogbox.htm) · [入力の来歴](ui-fidelity-uif-06-10-2026-11-15.md#保存別起動と残項目)

## macOS Release版での表示と操作

L・I。修正前のPatternタブは名前・小節数の要約と子窓を開くボタンだった。Pattern Track Properties内に名前、Length、拍子とグリッド、Resetを配置した。タブ選択時の名前、Lengthの小節数、拍子の拍数を青く選択表示する。Time Signature Track用のダイアログ部品を再利用し、Pattern用のタイトルとグリッドの選択式表示を適用した。Macのタイトルバーを含め、Patternタブは391 × 200 pt、Lengthは270 × 96 pt、拍子とグリッドは377 × 190 pt。[修正前](../../local/evidence/ui-fidelity/UIF-06-11/baseline.jpg) · [Patternタブ](../../local/evidence/ui-fidelity/UIF-06-11/wide-pattern.jpg) · [Lengthの17](../../local/evidence/ui-fidelity/UIF-06-11/wide-length-step.jpg) · [拍子とグリッド](../../local/evidence/ui-fidelity/UIF-06-11/narrow-meter.jpg)

L。1280 ptでLengthの16→17をCancelで取り消し、拍数4→5をEscで取り消した。どちらも元のボタンにフォーカスが戻り、Segmentは未変更のまま。SGPとPROを含む4ファイルのハッシュも一致した。続けてUpとReturnで17を確定し、Undo／Redoで16と17を往復した。名前の入力をEscで戻し、`Pattern Wide` をTabで確定。Resetをオンにし、名前とResetのUndo／Redoも確認した。900 ptではLengthをEscで取り消し、BeatとGridをSpaceで開いて矢印とReturnで選択した。6/8・3グリッドを確定し、Undo／Redoで4/4・4グリッドと往復した。[Lengthの取消しとフォーカス](../../local/evidence/ui-fidelity/UIF-06-11/wide-length-cancel.jpg) · [拍子の取消し](../../local/evidence/ui-fidelity/UIF-06-11/wide-meter-cancel.jpg) · [取消し後のハッシュ照合](../../local/evidence/ui-fidelity/UIF-06-11/cancelled-files.log) · [6/8・3グリッド](../../local/evidence/ui-fidelity/UIF-06-11/narrow-meter-changed.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-06-11/accessibility.json)

## 保存・別起動と残項目

L。別プロセスで1280 ptの名前・17小節・Resetオンと、900 ptの16小節・6/8・3グリッドを復元した。SGPを独立に解析し、1280 ptの `ptnh` は小節数とResetに対応するビット、`rhtm` は末尾の4バイトだけを追加、`UNAM` は名前を更新したと確認した。900 ptの変更は `ptnh` の拍子とグリッドの4バイトで、`rhtm` は64バイトのまま一致した。どちらもPart・PartRef、Group・Flags、既存9トラック、ChordmapとSegment2は入力とバイト一致し、PROの参照・対象SGPの更新時刻とサイズを確認した。Release CTest 145件成功。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-11/wide-reopened.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-11/narrow-reopened.jpg) · [独立検証](../../local/evidence/ui-fidelity/UIF-06-11/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-11/ctest-release.log)

UIF-06-11はPatternタブと2つのダイアログを修正して受入。長さと拍子を確定した場合にPartがどう変わるかは原版の図から確認できないため、Mac版では既存の書式処理に沿ってPartを保持する。Resetの保存を確認し、再生時のVariation順は追試に残した。次はUIF-06-12でPartタブの配置、名前とPChannelを照合する。[PartとPatternを別に扱う既存の書式記録](../../legacy/windows/docs/analysis/style-contract.md) · [資料台帳](../plans/macos-original-gui-source-register.md) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
