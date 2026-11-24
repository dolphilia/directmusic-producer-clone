# UIF-05-04 楽器メニューからBand0の子エディターを開く

## 原版の観測

O。DirectMusic Producer 5.3.0.900の `timed-64-band-from-part.jpg` を目視した。PChannel 1の楽器メニューからOpen Band Editorを実行すると、最大化した子窓のタイトルは `Band: Segment1 - Band0`。左にPCh#、PCh Name、Instrument、Oct、Trans、Priorityの6列があり、先頭行は `1`、`1`、`Piano 1`、`0`、`None`、`Standard`。行は白地と点線の枠。右の約300×236 pxの格子には交差線と灰色のマーカー `1` があり、開いた直後はパン・音量の値が表示されていない。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#イベント選択時刻と親からの入口) · [原版の子窓](../../legacy/windows/docs/analysis/original-gui/figures/timed-64-band-from-part.jpg)

## macOS Release版の修正と照合

L。UIF-05-03のBand Studyから同一バイトのコピーを作り、macOS 15.6.1、Retina 2×、停止中、標準ツールバー、親子窓を最大化して比較した。修正前もタイトルと6列は一致したが、初期状態で行に青灰色、マーカーに赤、格子の下に `Pan R1   Vol 64` が出た。子窓を閉じると親の編集位置は保たれたが、最大化が解除された。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-05-01/fixture.cpp) · [修正前の子窓](../../local/evidence/ui-fidelity/UIF-05-04/baseline-child.jpg) · [修正前の復帰](../../local/evidence/ui-fidelity/UIF-05-04/baseline-return.jpg)

Bandの一覧を原版に近い灰色の見出し、白地の初期行、点線枠に変更し、窓幅に合わせて列幅を調整した。楽器メニューから開くとPChannelを引き継ぎ、マーカーは灰色で読み取り値は空。クリックでマーカーと行を強調し、読み取り値を表示する。格子は表の右に配置し、両幅で300×236 ptと8 ptの間隔を確認。表幅は1280 ptで410 pt、900 ptで402 ptで、狭幅でも全6列が横スクロールなしで表示された。閉じる操作では、最大化したBand子窓から戻り先の親を最大化で復帰させる。[Bandエディターの実装](../../apps/desktop/src/editors/BandEditor.cpp) · [子窓からの復帰](../../apps/desktop/src/appearance/Workspace.cpp)

1280 ptではOpen Band Editorをクリックし、900 ptではメニューを開いて下矢印とReturnで実行した。両幅で `Band: Segment1 - Band0`、PChannel 1の `Piano 1`、6列と格子を照合した。900 ptで灰色のマーカーをクリックすると赤になり、`Pan R1   Vol 64` が出た。子窓を閉じると元のSegment1が最大化で表示され、Piano 1、赤い位置線のx=884〜885 px、停止位置 `1:4:323`、Offset 1.710秒、縦横スクロール位置0を保持した。[通常幅の子窓](../../local/evidence/ui-fidelity/UIF-05-04/final-child.jpg) · [900 ptの子窓](../../local/evidence/ui-fidelity/UIF-05-04/final-narrow-child.jpg) · [マーカー選択後](../../local/evidence/ui-fidelity/UIF-05-04/final-marker-active-detail.png) · [900 ptの親へ復帰](../../local/evidence/ui-fidelity/UIF-05-04/final-narrow-return.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-04/ax.json)

親で無変更保存したSGPは試験前と全バイト一致。`bd2h` の論理2304・実2303 ticks、GMパッチ0、保存PChannel 0、PanとVolume各64をRIFFから独立照合した。Projectの再保存は終了時に破棄し、PROのSHA-256も一致した。Release CTest 145件成功。Mac版は表の下にPChannel操作・DLS割当・Download Keysを表示し、Status Barに停止位置と時刻が出る。見出しの字形と格子の陰影にも差がある。再生、録音、聴取は実施していない。入口と初期表示、親への復帰を修正して受入。[検証結果](../../local/evidence/ui-fidelity/UIF-05-04/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-04/ctest-release.log)
