# UIF-07-51 SfxAlarmの追加一覧でParameter Control Trackを選ぶ

## 原版と比較入力

O。図24（310×294 px）を目視した。`SfxAlarm - Add New Tracks` の左にBand TrackからWave Trackまで17項目。8行目の `Parameter Control Track` だけが青く選択され、右側の `OK` と `Cancel` が利用できる。Track Groups欄は見えない。原版本文はWaveヘッダーの右クリックから `Add Track(s)...` を開いたと記す。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#空のトラックと-add-parameter) · [図24](../../legacy/windows/docs/analysis/original-gui/figures/param-24-track-selected.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-51/original.sha256)

D。UIF-07-50で開いた配布版21ファイルを複製し、両幅で `FarmGameProject` を開いた。SfxAlarmの入力SGPにあるトラックはGroup 1のWave Track 1件。原版の調査用コピーとの同一性は保留。[配布版の来歴](ui-fidelity-uif-07-49-2026-11-17.md#原版と比較入力) · [比較入力とRIFFの検証](../../local/evidence/ui-fidelity/UIF-07-51/verification.json)

## 一覧の選択と取消し

L。1280／900 ptでSfxAlarmの子窓を最大化し、Waveヘッダーの右クリックから `Add Track(s)...` を選んだ。Macの窓は310×294 pt（620×588 px）で、原版と同じタイトル、左の17項目の順序、右の `OK` と `Cancel`、Track Groups欄のない配置を確認した。初期選択はBand Track。1280 ptではクリック、900 ptでは下キー7回で `Parameter Control Track` の1行だけを選び、青い選択と両ボタンの有効状態を確認した。900 ptのTab順は一覧からOK、Cancel。[Waveのメニュー](../../local/evidence/ui-fidelity/UIF-07-51/wide-wave-menu.txt) · [1280 ptの選択](../../local/evidence/ui-fidelity/UIF-07-51/wide-selected.jpg) · [900 ptの選択](../../local/evidence/ui-fidelity/UIF-07-51/narrow-selected.jpg) · [Tab後のOK](../../local/evidence/ui-fidelity/UIF-07-51/narrow-tab-ok.txt) · [Tab後のCancel](../../local/evidence/ui-fidelity/UIF-07-51/narrow-tab-cancel.txt)

L・D。1280 ptではCancel、900 ptではEscで閉じた。Timelineのフォーカスが戻り、Wave Track 1件の表示が続いた。両幅で未保存マークがなく、終了後の入力21ファイルは内容と更新時刻が一致した。RIFFを独立して読み、SfxAlarmにはGroup 1のWave Track 1件が残っていることを確認した。[1280 ptのCancel後](../../local/evidence/ui-fidelity/UIF-07-51/wide-cancelled.jpg) · [900 ptのEsc後とフォーカス](../../local/evidence/ui-fidelity/UIF-07-51/narrow-cancelled.txt) · [入力の検証結果](../../local/evidence/ui-fidelity/UIF-07-51/verification.json)

## 判定

現行Releaseで受入。項目・順序・選択状態・両ボタンの配置を照合した。ネイティブタイトルバーと字形、青の色味と点線のフォーカス枠は近似。原版の初期選択、キーボード移動と取消しは未観測。Releaseビルドを確認し、CTest 145件が成功した。Parameter Control資料の3/33図を照合し、次は図25で確定直後の空トラックを確認する。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-51/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-51/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
