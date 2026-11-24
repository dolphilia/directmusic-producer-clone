# UIF-06-61 Style Track Propertiesの入口、初期Seed 0、Enable

## 原版と比較用入力

O。Style TrackのSeed資料の図09〜12を個別に目視した。図09はSegment2のStylesヘッダーを選んでF11を押した状態。浮動するStyle Track PropertiesにはTrack Group Assignment、Flags、Seed Variationsが並び、先頭タブのTrack Groupは1。図10は初期Seed 0の全体が選択された `Edit Variation Seed`。Variation Seed枠の右にOKとCancelが縦に並び、閉じるまで背後のPropertiesは操作できない。図11はEnableオフで2ボタンが灰色、図12はオンで2ボタンが有効。図12は本体の書き出し行も表示されている。本文の保存照合では、DMTKの設計用 `psrd` の値はSeed、Enableの順。本文と4図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致した。[原版の本文](../../legacy/windows/docs/analysis/original-gui/seg-14-style-seed.md#seed-の入口と有効無効) · [図09](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-09-track-props.jpg) · [図10](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-10-seed-zero.jpg) · [図11](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-11-seed-off.jpg) · [図12](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-12-seed-on.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-61/reference.sha256)

D。UIF-06-60の合成Project2の保存版を幅ごとに複製した。Segment2は8小節、4/4、240 BPM、Repeat 0。Style1の外部参照は第1小節で、Style Trackの `psrd` は0／1。原版の凍結SGPは手元の資料に含まれていない。後方互換の比較には、旧Mac版で保存済みのStyle Repeat Studyを複製した。このStyle Trackは `svrd` の版1、Enable 1、Seed 321を含む。[合成入力の来歴](ui-fidelity-uif-06-59-2026-11-15.md#原版と比較用入力) · [旧Mac版の保存記録](reconstruction-gui-style-repeat-2026-11-12.md)

## 入口とモーダル

L・D。修正前はStylesヘッダーのPropertiesに4番目のStyleタブがあり、原版形式の入力を開くとEnableはオフだった。修正前の比較コピーで一時的にオンにすると、Edit SeedではSeed 1が表示された。ヘッダーから開いたPropertiesを3タブとし、Track Groupの枠と選択欄、`Seed Variations for Audition` の枠、Enableと2ボタンを原版の配置に近づけた。Style参照セルを選んだ場合は既存のStyleタブを引き続き表示する。Edit Seedは専用のモーダル窓にし、0を含む32-bit符号なし整数を扱う。Style Trackは `psrd` を優先して読み込み、原版形式で保存する。`psrd` がない保存済みMac文書は `svrd` を読む。[修正前のタブ](../../local/evidence/ui-fidelity/UIF-06-61/baseline-track-props.jpg) · [修正前のSeed 1](../../local/evidence/ui-fidelity/UIF-06-61/baseline-edit-default.txt) · [ダイアログ実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L3373) · [RIFFの読込・保存](../../modules/formats/src/style_player.cpp#L283)

L。1280／900 ptでStylesヘッダーを選んでF11を押し、タブの順とTrack Group 1、初期Enableオン、2ボタンの有効状態を確認した。両幅ともEdit Seedを開くと0全体が選択され、そのまま数字を打つと77／89へ置き換わった。1280 ptではモーダル中に背後のEnable位置をクリックしてもダイアログが残り、Escの後もEnableはオンだった。900 ptはCancelボタンで取り消した。再度開くと値は0で、OKボタンとReturnで0を確定できた。[ヘッダーの3タブ](../../local/evidence/ui-fidelity/UIF-06-61/wide-track-props.jpg) · [値0の全選択](../../local/evidence/ui-fidelity/UIF-06-61/wide-seed-zero-dialog.txt) · [親への操作後](../../local/evidence/ui-fidelity/UIF-06-61/wide-modal-after-parent-attempt.txt) · [900 ptの取消し](../../local/evidence/ui-fidelity/UIF-06-61/narrow-seed-after-cancel.jpg)

## 保存、別起動と判定

L。両幅でEnableをオフにすると2ボタンが無効になり、保存して別起動した場合もオフだった。再びオンにすると両ボタンが有効になり、編集欄は0のまま。オンを保存して別起動した1280 ptでも0／オンを確認した。保存SGPでは `psrd` が0／1から0／0へ切り替わり、Enableの1バイトだけが変化。オンへの復元後はSGP・STPなど4文書が複製元と全バイト一致し、PROの差はSegment2参照の更新時刻のみ。旧Mac版のProjectでもF11からSeed 321・オンが読め、4ファイルは全バイト一致した。Release CTestは145件成功し、`style_track` に原版形式の0と旧Mac形式の321の回帰を加えた。[オフの別起動](../../local/evidence/ui-fidelity/UIF-06-61/narrow-reopened-seed-off.jpg) · [オンの別起動](../../local/evidence/ui-fidelity/UIF-06-61/final-on-reopened.jpg) · [旧Mac形式の321](../../local/evidence/ui-fidelity/UIF-06-61/legacy-seed-321-dialog.txt) · [独立照合](../../local/evidence/ui-fidelity/UIF-06-61/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-61/ctest-release.log)

図09〜12を目視（累計12／36）。3タブの入口、初期Seed 0、全選択とモーダル、取消し、Enableの切替と保存・別起動、旧Mac形式の読み込みを修正して受入。タイトルバーとFlagsタブ全項目の外観、原版の生SGPとの比較は保留。Seedによる実際の選択列と図12の書き出し行を含む再生状態は後続で照合する。次は図13〜16でSeed 1の確定と両状態のMIDI収録を比較する。[資料台帳](../plans/macos-original-gui-source-register.md) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
