# UIF-06-29 元のPChannel 11の概要と展開

## 原版の図と入力

O。図01・02を個別に目視した。図01はChordとBandsの間にPChannel 11／Ocarinaが1行あり、青いノート概要が行の中で段を上がる。原版の右端の四角は座標 `(615,214)`。図02は黒い数字のVariation 1〜4、網掛けの5〜32、Ocarina名を含む鍵盤、Var Switch Point、`AT(M), ModWh` と右端の四角を示す。8小節の内蔵PatternとPartを持ち、譜面は6小節のSegmentの終端で白地に切り替わる。2図と本文のSHA-256はコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容と一致した。[本文](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md#既存の-part-を別の行に表示) · [図01](../../legacy/windows/docs/analysis/original-gui/figures/partf-01-closed-part.jpg) · [図02](../../legacy/windows/docs/analysis/original-gui/figures/partf-02-expanded.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-29/reference.sha256)

D。UIF-06-17で取得元と照合したFarmGameProjectの22ファイルを複製した。元のSSBirdはPChannel 11のPartとPartRefが各1件。72バイトの `pprc` はマスク8（Variation 4）、オフセット32のモード1（折りたたみ）。`note` は24バイト幅で26件、`crve` は32バイト幅で230件。[入力の来歴](ui-fidelity-uif-06-17-2026-11-15.md) · [入力と試験結果](../../local/evidence/ui-fidelity/UIF-06-29/verification.json)

## macOS Release版の変更と照合

L。変更前は、折りたたみ行で音高の差が数ドットに縮まり、展開するとSegmentの右に罫線が続いた。Bandの欄は `DLS (0)`、鍵盤はオクターブ名のみだった。折りたたみの概要を対象Variationの発音可能な音高範囲で配分し、スクロール中も上下の基準を保つようにした。埋め込みピアノロールの罫線とクリックでの入力はSegment終端までとし、終端線の右を白地にした。現在位置のBandからDLSパッチ名を解決し、Ocarinaを見出しと鍵盤に表示した。[変更前の展開](../../local/evidence/ui-fidelity/UIF-06-29/baseline-expanded.jpg) · [見出しと鍵盤の音色取得](../../apps/desktop/src/editors/Timeline.cpp#L1554) · [譜面と操作領域の配置](../../apps/desktop/src/editors/Timeline.cpp#L2457) · [ノート概要](../../apps/desktop/src/editors/Timeline.cpp#L4007)

L。1280／900 ptで小節幅を約59 ptにそろえた。ChordとBandsの間の青い概要と右端の展開、2段32個のVariation、4だけがオン、Ocarinaの鍵盤、Var Switch Point、`AT(M), ModWh`、6小節での罫線の終端と白地を画面で照合した。青いノートを選ぶと赤になり、1280 ptで再折りたたみした行にも赤い概要が残った。終端の右の白地をダブルクリックした試行でもノート件数を保持した。900 ptでの右側操作では位置表示がSegment終端の `7:1:0` へ進んだ。[1280 ptの折りたたみ](../../local/evidence/ui-fidelity/UIF-06-29/wide-folded.jpg) · [1280 ptの選択](../../local/evidence/ui-fidelity/UIF-06-29/wide-selected.jpg) · [折りたたみ後の選択](../../local/evidence/ui-fidelity/UIF-06-29/wide-folded-selected.jpg) · [900 ptの選択](../../local/evidence/ui-fidelity/UIF-06-29/narrow-reopened-selected-900.jpg) · [900 ptの終端の外](../../local/evidence/ui-fidelity/UIF-06-29/narrow-reopened-beyond-900.jpg)

L。両幅で折りたたみと展開をそれぞれ保存し、別プロセスでボタンに触れる前の状態を確認した。展開版のSGPは `pprc` のモード1→0の1バイトだけが変わり、折りたたみ版は元のSGPとの全バイト一致に戻った。Variation 4、26ノート、230曲線、Part参照、他20ファイルを保持した。PROの差はSSBirdの更新情報。GUIの待機中に48 kHzのCore Audio callbackを確認した。0〜4,608 tickの48 kHzステレオWAV（172,800フレーム）は各保存版でUIF-06-17の入力書き出しと全バイト一致。Release CTestは145件成功。[1280 ptで展開を復元](../../local/evidence/ui-fidelity/UIF-06-29/wide-reopened-expanded.jpg) · [900 ptで折りたたみを復元](../../local/evidence/ui-fidelity/UIF-06-29/narrow-reopened-folded.jpg) · [ファイルと画面の照合](../../local/evidence/ui-fidelity/UIF-06-29/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-29/ctest.log)

## 受入と残項目

図01・02の概要、展開、音色名、選択色、6小節の右端と開閉の保存・復元を受入。折りたたみ時の縦方向は対象Variationの音高範囲を使った近似。原版の鍵盤位置との比較は、Mac側のスクロールバーを22から28へ手動で動かして行った。初回展開時の縦位置には6半音の差が残る。原版の操作の再実行と実音は未照合。図40点の目視が完了し、次はリンク中のPattern PartでCC要約から2行への展開を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
