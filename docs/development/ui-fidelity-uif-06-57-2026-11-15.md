# UIF-06-57 Variation Choicesの行ドラッグ、条件編集、Segment復帰

## 原版と比較用入力

O。SEG-14の図29〜32を個別に目視した。図29では細い選択ボタンを1行目から2行目へドラッグすると、赤い行が2へ移る。図30は2行目の `Functions > I` を外した直後で、行全体の赤が消え、`I` が押し上がる。図31では同じセルを押して押し下がった状態に戻す。図32は子窓の×を押し、最大化されたSegmentに戻った状態で、C 6の反復表示が赤く、C 7は青い。本文と4図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致した。原版の生SGPと操作の全採取画像は手元と調査2コミットで未取得。[図29](../../legacy/windows/docs/analysis/original-gui/figures/varorder-29-choice-drag.jpg) · [図30](../../legacy/windows/docs/analysis/original-gui/figures/varorder-30-choice-off.jpg) · [図31](../../legacy/windows/docs/analysis/original-gui/figures/varorder-31-choice-restored.jpg) · [図32](../../legacy/windows/docs/analysis/original-gui/figures/varorder-32-back-to-segment.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-57/reference.sha256)

D。UIF-06-56の保存版を複製した。SSBirdは7小節、1/4・100 BPM、PChannel 13の1小節Pattern、Repeat 2、Music Time 0〜768 tick、Resetオフ、表示マスク3。Macの比較用入力は `prth` の先頭2条件が `0x7fffffff`、残り30条件が `0x20000000`。第2グリッドに長さ192 tickの固定音高84／72を置き、所属は1／2、強さ96。両幅とも第1小節でC 6を選び、2音を同時に見える位置から検証を始めた。[前回の保存データ](ui-fidelity-uif-06-56-2026-11-15.md#保存別起動と判定)

## 行の移動と条件の復元

L・D。修正前は1→2のドラッグ後も1行目が選択された。子窓を閉じるとC 6の選択は保持され、Segmentは通常サイズへ戻った。行ボタンは押した時点で選択し、押下中に選択ボタンの列を縦へ移動すると、その位置の行へ選択とフォーカスが移るようにした。Variation Choicesを開いたSegmentを復帰先として保持し、子窓の×からは既存のWorkspaceの最大化復帰を使う。条件編集のUndo／Redoでも、別窓にあるPattern音符の選択を保持するようにした。[修正前の行ドラッグ](../../local/evidence/ui-fidelity/UIF-06-57/baseline-drag.jpg) · [修正前のSegment](../../local/evidence/ui-fidelity/UIF-06-57/baseline-returned.jpg) · [ドラッグの処理](../../apps/desktop/src/editors/StyleEditor.cpp#L565) · [復帰先の設定](../../apps/desktop/src/Main.cpp#L3414) · [Undo／Redoの選択保持](../../apps/desktop/src/Main.cpp#L6026)

L。1280／900 ptで1行目から2行目へドラッグすると、赤が2行目だけに移った。右クリックで行メニューを開き、Esc後も2行目が選択された。2行目の `I` を押すと赤い行選択が解除され、同じセルが押し上がった。Undoで押し下がり、Redoで再び押し上がった。同じセルをクリックして条件を復元した。解除時にSave Projectした中間SGPを読むと、2行目のDWORDだけが `0x7fffffff` から `0x7ffffffe` へ変化し、両幅の中間SGPは全バイト一致した。[1280 ptの行2](../../local/evidence/ui-fidelity/UIF-06-57/wide-drag-to-2.jpg) · [900 ptのEsc後](../../local/evidence/ui-fidelity/UIF-06-57/narrow-row2-escaped.jpg) · [解除・Undo・Redo・復元](../../local/evidence/ui-fidelity/UIF-06-57/cell-sequence.jpg) · [解除時の中間SGP](../../local/evidence/ui-fidelity/UIF-06-57/wide-condition-off.sgp)

## Segmentに戻った状態と保存

L・D。両幅で子窓の×だけを押すと、元の最大化Segmentに戻った。選び直さず、7小節でC 6が赤、C 7が青であることを画像で確認。F11の `Pattern Note Properties` はC 6、第2グリッド、長さ1グリッドで、`Variations/Flags` は2だけがオンだった。Macで用いた編集カーソルは第1小節の選択位置で、図32のカーソル位置は第6小節の冒頭付近。復元後に保存し、両幅の別プロセスで2行目の押し下がった `I` とRepeat 2、子窓の×からの最大化復帰を確認した。最終SGPと他の20ファイルは複製元と全バイト一致し、PROの差はSSBird参照の更新時刻のみ。Release CTestは145件成功。[1280 ptの最大化復帰](../../local/evidence/ui-fidelity/UIF-06-57/wide-returned.jpg) · [900 ptで保持した所属2](../../local/evidence/ui-fidelity/UIF-06-57/narrow-c6-membership.jpg) · [別起動の条件](../../local/evidence/ui-fidelity/UIF-06-57/narrow-reopen-grid.jpg) · [独立照合](../../local/evidence/ui-fidelity/UIF-06-57/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-57/ctest-release.log)

## 判定

単独試聴資料は累計32／35図。行ドラッグ、Esc後の行保持、1ビットの条件切替と復元、音符の選択を保持した最大化復帰を修正して受入。セルの色と文字、網掛けの微差、および原版の生SGPとの照合は保留。次は図33〜35で、変更を破棄してProjectを閉じる確認と標準のViewを照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
