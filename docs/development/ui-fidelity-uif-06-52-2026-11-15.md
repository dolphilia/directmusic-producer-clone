# UIF-06-52 7小節のPattern反復と音符のProperties

## 原版と比較用Project

O。SEG-14単独試聴資料の図01〜05を目視した。開いた直後はPChannel 13だけが展開され、Var Switch Point・Mono AT・CC1の行は空。下側の虫眼鏡を2回押して鍵盤の縦位置を調整すると、第2グリッドのC 7とC 6が同じロールに現れ、第2小節以降の斜線に反復する。図03のF11は `Pattern Note Properties` で、第2グリッドから第3グリッドまでの長さ1グリッド。図04と05では同じ `Variations/Flags` タブを開いたまま上から下へ選択を移し、赤い音と所属のチェックがC 7・1からC 6・2へ移る。本文と5図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致した。凍結入力と原版実行時の監査ファイルは手元と調査2コミットで未取得。[図01](../../legacy/windows/docs/analysis/original-gui/figures/varorder-01-open.jpg) · [図02](../../legacy/windows/docs/analysis/original-gui/figures/varorder-02-both-pitches.jpg) · [図03](../../legacy/windows/docs/analysis/original-gui/figures/varorder-03-note-upper.jpg) · [図04](../../legacy/windows/docs/analysis/original-gui/figures/varorder-04-note-upper-mask.jpg) · [図05](../../legacy/windows/docs/analysis/original-gui/figures/varorder-05-note-lower-mask.jpg) · [資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-52/reference.sha256)

D。UIF-06-45のResetオンのProjectを1280／900 pt用に複製。7小節、PatternとPartは各1小節、1/4・4グリッド・100 BPM。Segmentの `Repeat` をGUIで2から0にし、`1CM7`、Band1、埋め込みAudioPathを保持した。比較入力のノートは従来の固定音高、velocity 96を引き継いだ。原版図03のC 7は `Playmode Default`・velocity 61。描画だけを照合するため、UIF-06-50のFarm由来PChannel 11から表示用の16バイト `cvsu` 2件を複製してPChannel 13の `pprl` に補った。`cvau` は展開の0で、Partに `crve` と `mrkr` は含まれない。[比較入力の来歴](ui-fidelity-uif-06-45-2026-11-15.md#原版と比較用segment) · [表示用データの出典](ui-fidelity-uif-06-50-2026-11-15.md) · [複製スクリプト](../../local/evidence/ui-fidelity/UIF-06-52/prepare-controller-lanes.py)

## 修正と両幅の照合

L。修正前の1280 ptでは、ロールはすでに7小節に反復し、音符の選択色にも追従していた。F11では `Pattern Track Properties` が開き、`cvsu` がある入力でも空のCC行は集約表示だった。保存されたCC表示情報をロールごとに読み、実際の曲線に由来する行と重複を除いて表示するようにした。Patternロールの音符1つを選択するとF11が音符用の浮動窓を開く。`Note(s)` に音高・強さ・開始／終了／長さを、`Variations/Flags` に所属32個を表示する。[修正前のF11](../../local/evidence/ui-fidelity/UIF-06-52/baseline-upper-notes.jpg) · [修正前のCC行](../../local/evidence/ui-fidelity/UIF-06-52/baseline-saved-lanes-open.jpg) · [CC表示の読込](../../modules/formats/src/style.cpp#L641) · [Propertiesの選択連携](../../apps/desktop/src/editors/ProducerProperties.cpp#L3821)

I。観測済み16バイト `cvsu` の識別値は、通常CC 0〜127、Pitch Bend 128、Mono AT 129として既存のコントローラー型に対応させた。今回の表示比較は129と1。未知の識別値は表示列の候補から除く。Release CTestでは2つの表示の片方だけにMono ATとCC1の空レーンを復元し、曲線のないPartを保持する回帰も照合した。

L。1280／900 ptで、初期のC 7と空の3行を確認。縦ズームを2段縮小して縦つまみを調整し、C 7とC 6を同時に表示した。第1小節の上をクリックしF11を押すと `Note(s)`、`Variations/Flags` では1だけがオン。同じ浮動窓・同じタブのまま下を選ぶと2だけに移った。両幅とも各ノートの第1〜7小節の色を撮影画像で照合した。未選択は上下青、上選択は上赤・下青、下選択は上青・下赤。1280 ptでは上の音へのVariation 2追加と解除、velocity 96→97→96も確認した。値の編集後は縦位置が初期値へ戻る場面があり、選択を移す操作では2音の縦位置を保持した。[1280 ptの反復](../../local/evidence/ui-fidelity/UIF-06-52/wide-fixed-both.jpg) · [上の所属](../../local/evidence/ui-fidelity/UIF-06-52/wide-fixed-upper-mask.jpg) · [下の所属](../../local/evidence/ui-fidelity/UIF-06-52/wide-fixed-lower-mask.jpg) · [900 ptの下の反復選択](../../local/evidence/ui-fidelity/UIF-06-52/narrow-final-lower-roll.jpg)

L・D。`Save Project` 後の別プロセスで、両幅とも2音は開始192 tick、終了384 tick、長さ192 tick、音高84／72、所属1／2。表示マスクは3で `cvau` と `cvsu` 2件が復元した。900 ptの初回保存に入った空のVariation 17の表示チェックはGUIで解除し、再保存と別起動でマスク3を確認した。最終SGPは両幅で全バイト一致し、各Projectの残り20ファイルは複製元と一致。PROの差はSSBirdの最終更新時刻とサイズのメタデータだけだった。Release CTest 145件成功。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-52/wide-reopen-lower-note.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-52/narrow-final-lower-note.jpg) · [独立照合](../../local/evidence/ui-fidelity/UIF-06-52/verification.json) · [照合スクリプト](../../local/evidence/ui-fidelity/UIF-06-52/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-52/ctest-release.log)

## 判定

単独試聴資料は累計11／35図。空の表示レーン、2音の反復選択、同じPropertiesの追従と保存・別起動を修正して受入。原版のFunc:Dia、Playmode、ランダム幅、カットオフ／再生成などのFlags、浮動窓の細部、値編集後の縦位置は保留。次は明示的な再生を図07〜12に沿って照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
