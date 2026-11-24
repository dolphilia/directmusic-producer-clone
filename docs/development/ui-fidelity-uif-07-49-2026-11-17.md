# UIF-07-49 親フォルダー名が異なるFarmGameProjectを開く

## 原版と比較入力

O。図05（412×147 px）を目視した。原版の `File > Open Project` で `FarmGame/FarmGameProject.pro` を選ぶと、タイトルが `DirectMusic Producer` の警告が表示される。黄色の三角アイコン、`FarmGameProject.pro` を読み込めなかった旨と親フォルダー名 `FarmGameProject` の要求、右下の `OK` とタイトルバーの閉じるボタンを確認した。図05は警告の静止画で、閉じた直後の状態は未観測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#作業用プロジェクトを開く) · [図05](../../legacy/windows/docs/analysis/original-gui/figures/param-05-farm-opened.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-49/original.sha256)

D。原版調査の作業コピーと入力ハッシュはこのチェックアウトで参照できないため、UIF-05-34で `DMP9.zip` から取り出した配布版 `Tutorial-FinishedProject` の21ファイルを使った。PROに登録された相対ファイル名20件と参照先のGUIDをRIFFから照合した。`SfxAlarm.sgp` のWave Trackには `SfxAlarm.wvp` への参照があり、埋め込みAudioPathに `Echo1` がある。比較入力は1280／900 pt用に分け、どちらも親フォルダー名を `FarmGame` とした。[配布素材の取得](ui-fidelity-uif-05-34-2026-11-14.md) · [入力ハッシュと参照GUID](../../local/evidence/ui-fidelity/UIF-07-49/verification.json)

## Macでの操作と判定

L。幅ごとに未読込のReleaseを別プロセスで起動し、`File > Open Project...` のファイル選択で各 `FarmGame/FarmGameProject.pro` を確定した。両幅でファイル選択を閉じると警告を挟まずProject Treeが展開し、`FarmGameProject` と参照20件が利用可能な行として表示された。初期表示は `FarmGame.dlp` のDLS Collection。Treeから `SfxAlarm.sgp` のWave Trackと `SfxAlarm.wvp` の波形を開き、Wave文書の44.1 kHz・16-bit・mono・64,528サンプルを確認した。ステータスには未対応のAudioPath効果を保持してバイパスする通知が出た。今回の操作範囲は読込と表示まで。[1280 ptのファイル選択](../../local/evidence/ui-fidelity/UIF-07-49/wide-file-selection.txt) · [1280 ptの読込直後](../../local/evidence/ui-fidelity/UIF-07-49/wide-open.jpg) · [900 ptの読込直後](../../local/evidence/ui-fidelity/UIF-07-49/narrow-open.jpg) · [900 ptのSegment](../../local/evidence/ui-fidelity/UIF-07-49/narrow-segment.jpg) · [900 ptのWave](../../local/evidence/ui-fidelity/UIF-07-49/narrow-wave.jpg)

L・D。選んだPROの親フォルダーを基準に相対参照を解決する現行動作を受け入れた。親フォルダーを改名しても参照関係を保てるため、原版のフォルダー名の制約と専用警告の再現は対象外とした。両幅で入力21ファイルの内容と更新時刻が配布版の入力と一致し、終了後の設定に各比較コピーのPROが記録された。Releaseビルドを確認し、CTest 145件が成功した。[Projectの読込](../../modules/project/src/session.cpp#L155) · [相対参照の解決](../../modules/project/src/references.cpp#L13) · [検証結果](../../local/evidence/ui-fidelity/UIF-07-49/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-49/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-49/ctest-release.log)

Parameter Control資料の1/33図を照合した。次は親フォルダー名を `FarmGameProject` にそろえ、図77のProject Treeと開いた直後の状態を照合する。[計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
