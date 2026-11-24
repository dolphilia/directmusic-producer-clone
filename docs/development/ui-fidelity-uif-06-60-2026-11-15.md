# UIF-06-60 外部Patternの音符選択とVariation所属

## 原版と比較用入力

O。Style TrackのSeed資料の図05〜08を個別に目視した。最大化した `Pattern: Style1 - Pattern1` の第1拍で下からC 4、C 5、C 6、C 7を選ぶと、同じ位置にある `Style1 - Pattern1 - 1 Note Properties` の `Variations/Flags` で音名が変わり、チェックはそれぞれ1、2、3、4だけに付く。チェックは1〜32が8列4段。第3拍にも同じ4音高の青い音符がある。図の下端にはDon't cut offなどのフラグ欄が一部見える。本文と4図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致した。[原版の本文](../../legacy/windows/docs/analysis/original-gui/seg-14-style-seed.md#比較素材) · [図05](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-05-style-var1.jpg) · [図06](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-06-style-var2.jpg) · [図07](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-07-style-var3.jpg) · [図08](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-08-style-var4.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-60/reference.sha256)

D。UIF-06-59の合成Project2の保存版を幅ごとに複製した。Style1.stpのPattern1は4/4・1小節・PChannel 1で、第1・第3拍に各4音。固定音高48・60・72・84、所属マスク `1・2・4・8`、長さ192 tick、Velocity 96。原版の凍結STPが手元の資料にないため、長さと強さはこの合成入力の値で照合した。[入力の来歴](ui-fidelity-uif-06-59-2026-11-15.md#原版と比較用入力) · [独立RIFF照合](../../local/evidence/ui-fidelity/UIF-06-60/verification.json)

## 浮動Propertiesと選択の追従

L・D。修正前の外部Patternでは、音符を選んでF11を押すとStyle全体のPropertiesが開いた。ロール内のNote Propertiesボタンは、ロールを隠して音符の編集ページを表示した。外部Patternの単一音符を既存の浮動Propertiesに接続し、音高の解釈と所属をロールの選択から取得するよう共通化した。選択を移しても、同じ浮動窓のタブと位置を保つ。[修正前のF11](../../local/evidence/ui-fidelity/UIF-06-60/baseline-f11.jpg) · [修正前の音符ページ](../../local/evidence/ui-fidelity/UIF-06-60/baseline-note-page.jpg) · [選択の取得](../../apps/desktop/src/editors/PatternRoll.cpp#L117) · [浮動Propertiesへの接続](../../apps/desktop/src/Main.cpp#L3889)

L。1280 ptではF11、900 ptでは音符のダブルクリックで開き、外部Patternのまま `Note(s)` と `Variations/Flags` を確認した。浮動窓を閉じずにロールでC 4→C 5→C 6→C 7を選び、同じタブに各音名と所属1〜4が追従した。各音の `Note(s)` は1小節第1拍第1グリッド、長さ1グリッド。C 7を第3拍へ選び替えると、音高と所属4を保ったまま開始・終了の拍が3へ変わった。クリックした音だけが赤く、残り7音は青。Velocityに99を入力しEscで96へ戻ることを両幅で確認した。1280 ptでは×、900 ptではF11で閉じた後も、第3拍のC 7が赤く選択され、ロールにフォーカスが戻った。[C 4の所属](../../local/evidence/ui-fidelity/UIF-06-60/wide-b1-v1-mask.jpg) · [C 6の所属](../../local/evidence/ui-fidelity/UIF-06-60/narrow-b1-v3-mask.jpg) · [第3拍の時刻](../../local/evidence/ui-fidelity/UIF-06-60/wide-b3-v4-note.jpg) · [取消し](../../local/evidence/ui-fidelity/UIF-06-60/narrow-velocity-cancelled.jpg) · [閉じた後の選択](../../local/evidence/ui-fidelity/UIF-06-60/narrow-after-properties-close.jpg)

## 保存、別起動と判定

L。1280 ptでは第3拍のC 7だけにVariation 3を追加し、StyleとProjectを保存した。中間STPは当該音の所属が `0x08 → 0x0c` になった1バイトだけが異なった。別起動後はNote Propertiesボタンから開き、第1拍のC 7は4だけ、第3拍は3・4であることを確認。3を外して保存し、STPは複製元と全バイト一致した。900 ptの別起動でも、第3拍のC 7は所属4・Velocity 96を保持。そこからSegment2のファイルPropertiesに切り替わることを確認した。両幅ともSGP・STPを含む4文書が複製元と全バイト一致し、PROの差はStyle1.stp参照の更新時刻のみ。共通化したSegment内の入口もSSBirdで確認し、同じ `Variations/Flags` のままC 7・1からC 6・2へ移った。回帰用Projectの22ファイルは全バイト一致した。Release CTestは145件成功。[別起動の第1拍](../../local/evidence/ui-fidelity/UIF-06-60/wide-reopened-b1-v4-mask.jpg) · [別起動の第3拍](../../local/evidence/ui-fidelity/UIF-06-60/wide-reopened-b3-v4-mask.jpg) · [Segment内の回帰](../../local/evidence/ui-fidelity/UIF-06-60/embedded-b1-v2-mask.jpg) · [独立照合](../../local/evidence/ui-fidelity/UIF-06-60/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-60/ctest-release.log)

図05〜08を目視（累計8／36）。外部Patternでの浮動Note Properties、音高・時刻・所属の追従、同音高別位置への編集と保存を修正して受入。音名欄の外観と `Variations/Flags` 下部の追加フラグは保留。原版の再実行・生STP比較と、Seedによる演奏は今回未検証。次は図09〜12でStyle Track Propertiesの入口、初期Seed 0、Enableの状態を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
