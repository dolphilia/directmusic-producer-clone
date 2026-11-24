# UIF-08-21　再起動後のAll StopからCougarとCowへのキー往復

原版の図35・37〜42を目視し、Farm Demo実機資料は累計11/39点。MacのScript Designerは両幅でAll StopからCougar、Cow、Cougarの順に試聴できた。既存のキー操作を根拠付きの近似として受け入れた。[照合結果](../../local/evidence/ui-fidelity/UIF-08-21/verification.json)

## 原版の記録

O。図35は素材ありで再起動した `DirectMusic Farm Demo`。図37〜42はAll StopのクリックからTab／Space、Tab／Space、Shift+Tab／Spaceを順に入力したときの記録。6図は同一のJPEGで、個別のボタンへのフォーカス移動は画面から判別できない。本文では元素材との録音照合から、3回の結果をCougar、Cow、Cougarと特定している。原版側は記録本文の検出結果を使用した。7図（各464×285 px）と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の再起動後のキー操作](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#tabshifttabspace) · [照合ハッシュ](../../local/evidence/ui-fidelity/UIF-08-21/reference/windows-reference.sha256)

## Macのキー往復と再起動

L。前ケースの配布版 `FarmGameProject` の21ファイルを幅ごとに複製し、同じReleaseの実行コードを1280／900 ptで新規起動した。FarmMusicを開いてTabでRoutinesへ進み、初期選択の `dmAllStop` をSpaceで1回実行した。`PlayFlag` は `<Empty>`、Primaryは `No primary`、SecondaryとWave出力は0のままだった。名前順の一覧で下矢印6回の `dmSfxCougar`、下矢印1回の `dmSfxCow`、上矢印1回の `dmSfxCougar` を順に選び、それぞれSpaceで1回実行した。選択だけでは音が出ず、毎回Secondaryが1件起動して自然終了した。Message WindowにはAll Stopと3回のSecondaryの計4行が順に並んだ。閉じると最後のCougar選択を保持した。[1280 ptのCow選択](../../local/evidence/ui-fidelity/UIF-08-21/wide-second-selected.jpg) · [900 ptの最終選択](../../local/evidence/ui-fidelity/UIF-08-21/narrow-restored.txt) · [900 ptの呼び出し履歴](../../local/evidence/ui-fidelity/UIF-08-21/narrow-messages.txt)

L。幅ごとに通常終了した後、同じ設定から別PIDで起動し、FarmMusicを開き直した。両幅で `dmAllStop` が初期選択され、`PlayFlag` は `<Empty>`、Core Audio callbackのWave出力は0だった。2回の通常終了後も各幅21ファイルのSHA-256と更新時刻が一致した。製品コードは前ケースと同じで、Debug／Releaseの構成・ビルド・CTestは各147件成功した。[900 ptの再起動直後](../../local/evidence/ui-fidelity/UIF-08-21/narrow-reopened-initial.jpg) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-21/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-21/ctest-release.log)

## WAVと配布素材

L・D。48 kHz／256 framesのCore Audio callbackでWave出力は70,427、69,517、70,427 frames。MixのステレオWAVには3区間だけに信号があり、前後と間に無音があった。各区間を配布版の効果音6種と照合した。22.05 kHzのCougarと44.1 kHzのCowを48 kHzへ線形補間し、区間頭付近で整列すると、左右とも同名素材が最大で、正規化内積は順に0.99998、0.99997、0.99998だった。非ゼロ標本の両端で切り出した67,003、62,677、67,003フレームの左右PCMは対応する試行で両幅とも一致し、Cougarの1回目と2回目も一致した。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-21/wide-farm-keys.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-21/narrow-farm-keys.wav) · [照合コード](../../local/evidence/ui-fidelity/UIF-08-21/verify.py)

原版専用窓のTab順とフォーカス表示、Windows録音とのPCMの直接比較、音響録音・聴取は保留。次は図06〜12の6種類の効果音とAll Stop後の無音を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
