# GUI-03A　Timelineの選択、拍線、ドラッグ

2026-11-12 JST。原版5.3.0.900のSEG-02〜08とSEG-11を参照。原版のTimeSig・空セルの淡黄色、ルーラー範囲の黒反転、ノート／CCの赤い選択、中央と左右端のポインターを比較した。Macは子窓を最大化し、4/4・2 Partの合成Segmentを1小節150 ptに拡大した。PChannel 1にC5／D5、PBend／Expression、PChannel 2にC5を置いた。D5のoffset 576とPBendのoffset −5を残して編集できるか確かめた。[原版の範囲と選択](../../legacy/windows/docs/analysis/original-gui/seg-05-selection.md) · [原版のノート操作](../../legacy/windows/docs/analysis/original-gui/seg-07-note-gestures.md) · [原版のCCレーン](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md)

## 実装

- ルーラーにも小節・拍線を描き、TimeSig、ピアノロール、PBend、Expressionと同じ横座標に揃えた。拍子のTrack Groupが異なるPartは、そのPartの拍子で線を引く。同じピクセルに拍が重なるときは小節線を優先し、右端まで描く。境界線には入力処理がその境界以降のtickへ丸める最初のピクセルを使う。
- ノートの中央は四方向、左右端は水平の伸縮ポインター。CCの曲線本体は四方向、端点は十字を使い、左右端でそれぞれ時刻と値を変える。左端をドラッグしても終点を保持し、右端では始点を保持する。ハンドル中心から少し離れて掴んでも、水平だけのドラッグでは値が変わらない。押下中のノートとCCには破線を描き、解放で1回の履歴操作として確定する。
- 原版で観測できたのはノート中央・左右端のクリック後の形状と、PBendの右端をドラッグして解放した後の値。ノートを押し続けた状態、CCの左端・ドラッグ中のEscと破線はMacで採用した挙動。ヘッダー右端、ピアノロール下端、折りたたんだヘッダーからのドラッグは、観測に沿って選択として扱う。開閉と縦ズームで表示領域を調整する。[Timelineの描画・入力](../../apps/desktop/src/editors/Timeline.cpp) · [原版の境界ドラッグ試行](../../legacy/windows/docs/analysis/original-gui/seg-04-track-headers.md#境界と並べ替えの試行)

## 検証

| 操作 | 照合した結果 |
| --- | --- |
| TimeSig名、空セル、ルーラーの範囲を選択 | TimeSig名で行を淡黄色にし、空セルではPartと編集位置を選択して音符を追加しない。第2〜4小節頭の範囲はルーラーだけが黒く反転。Shift+右で範囲を維持し、編集位置が3,072から3,264 ticksへ進んだ |
| ノートとPBendを交互に選択 | ノートと曲線の赤い選択が切り替わる。PBendの選択時は同レーンが淡黄色で両端のハンドルが見え、Expressionは青 |
| D5の中央・左端・右端をドラッグ | 中央でMIDI 63、開始4,032、長さ959。左端で開始3,264、長さ1,343、終点4,607を保持。右端で開始3,648、長さ1,344。3操作ともoffset 576を保持 |
| PBendの左端・右端、Expressionの右端をドラッグ | PBendの左端で論理947、offset −5、物理942、長さ2,581、値886→3,071。PBendの右端で開始1,147、長さ2,642、値0→1,743。Expressionの右端で開始4,032、長さ1,987、値98→46 |
| 6種類のドラッグをEscで取り消す | 各操作で押下中のプレビューを採取。Escの後にマウスを解放してもRIFF、リビジョン、Undo／Redoラベルが一致した。各操作を確定した場合は1回のUndoで入力SGPと全バイト一致。選んだイベント以外の音符・曲線・チャンクは独立RIFF検査で一致 |
| 縮小して左端を113 ticksにスクロール | 1小節120 pt。第2小節の線x=387の1 pt左は2,880 ticks、線上は3,072 ticks。ルーラーとピアノロールの線上で同じ小節頭。PNGで拍線x=417と次の小節線x=507を、ルーラー、TimeSig、ロール、PBend、Expression、第2 Partで照合した |
| 最小ズーム・128分音符の拍子 | 同じピクセルに拍が重なる合成ケースで、拍線の上に小節線を優先して、右端まで描いた |
| 編集位置と演奏位置 | 検証版の赤い演奏線を6,144 ticksに表示し、編集位置3,264 ticksを保持。演奏線を消すと青い編集線が戻った。製品Releaseでは3,072 ticksから再生し、Offset 2秒から進行。48 kHzのCore Audio callbackで非ゼロ出力36,687 frames、ピーク0.08156、停止を確認 |
| トラック境界と順序の試行 | TimeSigの右端、Partの鍵盤下端、折りたたんだPartのヘッダーをドラッグし、行選択・境界位置・並びを確認。画面の列幅、Partの高さ、行順、SGPが一致 |

押下中とEsc直後は、ローカルの検証版で実際のJUCE Timelineハンドラーへ座標とキーを渡し、同じ画面を1× PNGで採取した。PNGの範囲はアプリ内容領域。OSポインターはPNGに含まれず、ホバー時の種類はハンドラーが設定した `MouseCursor` を検査した。製品Releaseの通常操作でも、範囲選択、Shift+右、D5中央・PBend左端のドラッグ、保存・Undo、縮小・横スクロールと再生を確認した。通常操作の保存値は検証版と全バイト一致した。合成Projectと子SGPのSHA-256は前後で一致した。

Debug／ReleaseのCTestは各136件成功。素材、操作中のPNG、SGP、RIFFとピクセルを検査する `verify.py`、Core Audio診断は `local/evidence/gui03-gestures/`。検証コードは採取用の一時版に格納し、製品ソースを復元した。次はGUI-02Bの2文書間の編集対象、Save As、Closeと参照復元を照合する。[共通画面と文書操作の計画](../plans/original-gui-fidelity-plan.md#共通画面と文書操作の追加照合)
