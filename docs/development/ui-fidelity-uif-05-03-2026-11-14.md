# UIF-05-03 楽器メニューからLocate Band

## 原版の観測

O。DirectMusic Producer 5.3.0.900の2枚を目視した。停止中、Band0より後の位置でSequence Part 1の楽器アイコンをクリックすると、Open Band Editor、Insert New Instrument、Locate Bandがこの順で並び、3項目とも有効。画面内のBand0に対してLocate Bandを実行すると、淡黄色のBands行に黒字のBand0が残り、拍の黒い選択背景は外れた。赤い位置線はそのままで、楽器欄は `Pian...`、Elapsedは0、Offsetは1.706秒。別の原版調査では、割当前にInsert New Instrumentだけが有効だった。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#イベント選択時刻と親からの入口) · [楽器メニュー](../../legacy/windows/docs/analysis/original-gui/figures/timed-61-band-links-enabled.jpg) · [Locate Band後](../../legacy/windows/docs/analysis/original-gui/figures/timed-62-locate-band.jpg) · [割当前の楽器メニュー](../../legacy/windows/docs/analysis/original-gui/seg-06-sequence-parts.md#楽器メニューから-band0-へ)

## macOS Release版の修正と照合

L。UIF-05-01で作ったBand Studyの同一バイトのコピーを用いた。macOS 15.6.1、Retina 2×、停止中、標準ツールバー、Segment子窓最大化。修正前もLocate Bandで黒い選択範囲が外れ、赤い位置線とPiano 1は保持された。楽器欄の右に原版の小さな鍵盤を参考に描いたアイコンを追加し、その下から共通スタイルの3項目を開く。楽器名を左に寄せ、未割当は灰色の `No In...`、アクセシビリティ名は従来どおりフルネームにした。`Piano 1` はMacの欄幅では収まり、原版では `Pian...` と省略される。図柄は原版を基にした近似。[比較用素材の生成元](../../local/evidence/ui-fidelity/UIF-05-01/fixture.cpp) · [修正前のLocate Band](../../local/evidence/ui-fidelity/UIF-05-03/baseline-after.jpg) · [Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp)

1280／900 ptで第1小節第4拍のBand0を選び、アイコンをクリックして3項目が有効なことを確認した。通常幅ではLocate Bandをクリックし、狭幅では下矢印とReturnで実行した。両幅でBands行は淡黄色、黒い拍が消えてBand0が黒字に戻った。赤い位置線はx=884〜885 px、停止位置は `1:4:323`、Elapsedは0、Offsetは1.710秒、楽器名はPiano 1のまま。1280 ptで割当前のメニューも開き、Insert New Instrumentだけが有効で、Esc後に未割当と位置を保持した。[通常幅のメニュー](../../local/evidence/ui-fidelity/UIF-05-03/main-menu-detail.png) · [狭幅のメニュー](../../local/evidence/ui-fidelity/UIF-05-03/narrow-menu-detail.png) · [選択中](../../local/evidence/ui-fidelity/UIF-05-03/main-before-detail.png) · [通常幅の実行後](../../local/evidence/ui-fidelity/UIF-05-03/main-after-detail.png) · [狭幅の実行後](../../local/evidence/ui-fidelity/UIF-05-03/narrow-after-detail.png) · [割当前のメニュー](../../local/evidence/ui-fidelity/UIF-05-03/main-unassigned-menu-detail.png)

Locate BandはBand0の拍が横方向の表示範囲外にある場合に限って横スクロールする。900 ptで横ズームを6段上げると右端にBand0が見え、この位置で実行しても左端は0 ticksのままだった。通常倍率で左端を3072 ticksまで送ってBand0を画面外にすると、Locate Bandで左端が0 ticksに戻り、赤い位置線と楽器表示も再び同じ位置に見えた。画面外からの復帰はMacの回帰確認。原版資料に画面外の動作はなく、縦方向に行が隠れた場合の実機確認も今回の範囲外。[右端のBand0](../../local/evidence/ui-fidelity/UIF-05-03/edge-after.jpg) · [画面外からの復帰](../../local/evidence/ui-fidelity/UIF-05-03/offscreen-after.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-03/ax.json)

SGPをGUIで保存し、比較用のSGPとPROはすべて試験前のSHA-256と一致した。Projectの再保存は終了時に破棄した。Release CTest 145件成功。再生、録音、聴取は実施していない。楽器メニューの表示・操作と画面内のLocate Bandを修正して受入。Open Band Editorの実行と子窓の表示は次ケースで照合する。[検証結果](../../local/evidence/ui-fidelity/UIF-05-03/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-03/ctest-release.log)
