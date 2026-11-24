# UIF-02-02 Timeline横スクロールバー

2026-11-12〜13（日本時間）。原版に合わせてTimeline横バーを左の固定列の下まで延ばし、角形のつまみと17 ptの矢印を付けた。20小節のSegmentで、先頭から途中・右端への移動と縮小時の終端保持をReleaseで照合した。実機の横ホイールとトラックパッドは保留とする。

## 原版と受入条件

SEG-02・03の本文と8画像を順に再確認した。主対象は `seg-01-27-maximized.jpg` から `seg-01-31-horizontal-zoom-out-end.jpg`。原版はWindows 11、96 DPI、最大化時1280×752 px。小節幅96 pxから120 pxへ拡大し、つまみを284 px動かすと7が最初の小節番号になる。右端へ移動すると13〜20、右端のまま縮小すると11〜20が表示される。左の鍵盤とトラック名は固定される（O）。この記録には矢印1回の移動量、長押し・溝・ホイールの結果は含まれない。[原版資料](../../legacy/windows/docs/analysis/original-gui/seg-02-03-viewport.md)

原版画像の横バーは約17 px高で、角形のつまみと小さい黒い矢印がある。バーの左端はTimeline全体の左端にあり、右端の先には＋／−が並ぶ。固定枠は±2論理単位を目安に測る。MacではRetina 2 pxを1 ptへ換算する。

合格条件は、角形のつまみ・矢印・溝の配置を原版に寄せ、先頭からの拡大で左端を保持し、途中と右端で鍵盤・ヘッダーを保持すること。右端で縮小して20小節の終端を保持すること。矢印、長押し、溝、ドラッグ、ホイールと900 ptを確認し、原版未観測の移動量はMacの設計として記す。表示操作前後でProjectと文書のバイト列が一致すること。

## 比較入力

UIF-02-01の合成Projectをコピーし、Segment1のTimeSigと最初のSequence Trackを残して比較用にした。4/4、20小節、PChannel 1の1 Part、鍵盤の高さ11 pt／半音、横倍率0.375（96 pt／小節）、全9段のツールバーで開始した。macOS 15.6.1、Apple Silicon、Retina 2×、子窓最大化。親画面は1280 ptと900 ptで、採取画像は2560×1656 pxと1800×1656 px。[生成手順](../../local/evidence/ui-fidelity/UIF-02-02/prepare-input.py) · [初期設定](../../local/evidence/ui-fidelity/UIF-02-02/initial.settings) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-02-02/input.sha256)

## 変更前と実装

修正前は、横バーが鍵盤の右から始まり、14 pt高の丸いつまみと白い矢印を表示した。右矢印1回の値は0.1 tickで、整数tickに丸める表示では横位置が動かなかった。拡大後に284 ptドラッグすると最初に見える小節番号は8。右端までのドラッグと、縮小後の終端保持は成立していた（L）。[変更前の先頭](../../local/evidence/ui-fidelity/UIF-02-02/before-start.jpg) · [変更前の途中](../../local/evidence/ui-fidelity/UIF-02-02/before-middle.jpg) · [変更前のRelease](../../local/evidence/ui-fidelity/UIF-02-02/before-release.sha256) · [変更前のソース](../../local/evidence/ui-fidelity/UIF-02-02/before-sources.sha256)

Timelineの横バーを17 pt高にし、左端をTimeline外枠に合わせた。右の拡大・縮小も17 ptの同じ段に置いた。`ProducerLook`で角形のつまみ、溝の細かなパターン、小さい黒矢印、押下・フォーカスの表示を描く。JUCEの範囲、ドラッグ、ページ送りを使い、矢印を押した時点で16 pt相当のtick数を進める。押し続けるとボタンが繰り返す。矢印には `Scroll Left`／`Scroll Right` の名前を付け、Tabで横バーへ移れるようにした。16 ptの刻みと状態色はMac側の設計（I）。[原版と修正前後の比較](../../local/evidence/ui-fidelity/UIF-02-02/scrollbar-comparison.png) · [描画と入力](../../apps/desktop/src/appearance/ProducerLook.cpp) · [Timelineへの適用](../../apps/desktop/src/editors/Timeline.cpp)

## Releaseの照合結果

比較用アプリを区別するため、修正前後のReleaseコピーにはそれぞれ専用のBundle Identifierと名前を付け、ad-hoc署名した。最終コピーと製品ビルドは一時ファイルから署名を除き、`__LINKEDIT` の仮想サイズ欄を正規化すると全バイト一致した。以下は最終コピーのGUI観測（L）。[修正後の実行ファイル](../../local/evidence/ui-fidelity/UIF-02-02/after-release.sha256) · [署名差の照合](../../local/evidence/ui-fidelity/UIF-02-02/signature-check.json) · [修正後のソース](../../local/evidence/ui-fidelity/UIF-02-02/after-sources.sha256)

| 操作 | 1280 ptでの結果 |
| --- | --- |
| 先頭で＋ | 左端0 ticksを保持。1小節の幅は96→120 pt、見える小節番号は1〜11から1〜9へ変わった。[先頭](../../local/evidence/ui-fidelity/UIF-02-02/final-start.jpg) · [拡大後](../../local/evidence/ui-fidelity/UIF-02-02/final-zoom-in.jpg) |
| つまみを284 pt右へ | 左端17,008.6 ticks、最初の小節番号は7。小節7の先頭に4/4を表示。[途中](../../local/evidence/ui-fidelity/UIF-02-02/final-middle.jpg) |
| さらに右端へ | 左端35,993.6 ticks、13〜20を表示。994 ptの表示範囲を足すと終端61,440 ticks。[右端](../../local/evidence/ui-fidelity/UIF-02-02/final-end.jpg) |
| 右端で− | 左端29,632 ticks、11〜20。小節幅96 pt、終端61,440 ticksを保持。先頭拡大時・途中・右端・縮小後のヘッダーと鍵盤は、固定領域の切り出しを画素単位で比較して一致した。[縮小後](../../local/evidence/ui-fidelity/UIF-02-02/final-zoom-out-end.jpg) |
| 矢印・溝 | 96 pt／小節で右矢印1回は512 ticks、左矢印で0に戻る。右矢印650 msで6,656 ticks（13段）、左の長押しでも複数段戻った。右の溝をクリックすると1画面分進み、右端で止まる。左の溝で0に戻った。 |
| キー操作・文書切替 | Tabで横バーへ移るとつまみにフォーカス枠が出る。Leftで512 ticks戻り、Home／EndとPage Up／Downで両端に到達した。Segment2は先頭で開き、Segment1へ戻ると29,632 ticksを保持した。[フォーカスとページ送り](../../local/evidence/ui-fidelity/UIF-02-02/final-key-page-down.jpg) |

900 ptでは両矢印と＋／−に到達し、つまみを右端までドラッグできた。右端の左位置は41,792→45,721.6→41,792 ticksと変わり、どちらの倍率でも終端61,440 ticksを保った。左の溝を650 ms押すと、19,648 ticksの2画面分が送られた。途中での横方向の試験入力では位置の変化を観測できなかった。別の採取で縦方向の試験入力は鍵盤に届いたため、横ホイール／トラックパッドは実機でグリッド上と横バー上を別々に追試する。[900 ptでの右端](../../local/evidence/ui-fidelity/UIF-02-02/final-900-end.jpg) · [900 ptでの縮小後](../../local/evidence/ui-fidelity/UIF-02-02/final-900-zoom-out-end.jpg) · [アクセシビリティの操作記録](../../local/evidence/ui-fidelity/UIF-02-02/accessibility.json)

ReleaseのビルドとCTest 144件が成功した。入力のProjectと両Segmentは通常終了後もSHA-256が一致。表示位置は設定ファイルに保存され、診断ログの編集カーソルとTransportは先頭・停止のままだった。画面の小節幅、固定領域、4条件での右端位置は独立した手順で照合した。[検証手順](../../local/evidence/ui-fidelity/UIF-02-02/verify.py) · [測定結果](../../local/evidence/ui-fidelity/UIF-02-02/verification.json) · [診断ログ](../../local/evidence/ui-fidelity/UIF-02-02/final-monitor.json) · [CTest](../../local/evidence/ui-fidelity/UIF-02-02/ctest-release.log)

**判定。** 横バーの位置・形と矢印／溝／つまみ／キー、右端での縮小を受入。色は画像からの近似。表示範囲が原版の約984 pxとMacの994 ptで異なるため、つまみ幅にも差が残る。矢印・溝の原版での刻みと反復速度は未観測。実機の横ホイールとトラックパッドは保留。次はUIF-02-03でTimeline右側の縦バーと、下段の横バー・ズームとの交差を確認する。

## 原版8画像の照合先

| 原版画像（O） | 読み取った状態と照合先 |
| --- | --- |
| `seg-01-26-sequence-expanded.jpg` | 通常サイズのウィンドウでSequenceの下が隠れ、右に縦バーがある。UIF-02-03で使用。 |
| `seg-01-27-maximized.jpg` | 先頭・96 px／小節・1〜11。UIF-02-02の先頭基準。 |
| `seg-01-28-horizontal-zoom-in.jpg` | 先頭を保持して120 px／小節・1〜9。UIF-02-02。 |
| `seg-01-29-horizontal-scroll.jpg` | 284 px移動して7〜14。鍵盤とヘッダーが固定。UIF-02-02。 |
| `seg-01-30-horizontal-end.jpg` | 13〜20。20小節の終端が時間領域の右端。UIF-02-02。 |
| `seg-01-31-horizontal-zoom-out-end.jpg` | 96 px／小節に戻り、終端を保って11〜20。UIF-02-02。 |
| `seg-01-40-window-menu-two-segments.jpg` | アクティブなSegment2がチェック付きで先頭。UIF-01-02の受入記録。 |
| `seg-01-41-window-back-to-segment1.jpg` | Segment1へ戻ると11〜20の表示を保持。UIF-01-02の受入と今回の回帰確認。 |

[原版資料と8画像のSHA-256](../../local/evidence/ui-fidelity/UIF-02-02/original-figures.sha256) · [Windowの受入](ui-fidelity-uif-01-02-2026-11-12.md)
