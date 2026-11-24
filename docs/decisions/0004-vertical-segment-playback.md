# 0004 縦型Segmentの時間軸と再生表示

2026-11-24（日本時間）。ユーザー指定で採用済み。

同じSegmentウィンドウのStandard Toolbarで横型と縦型を切り替える。縦型は第1小節を下に置く。縦型の配置はユーザーの図、部品と配色は現行macOS版を基準とする。Sequence Partはそれぞれ別の列に置き、CCを親Partの横に配置する。

既定の鍵盤追従では、既存Transportの現在tickをロール最下端に置く。ノートの開始辺が鍵盤に届く位置が発音時刻に当たり、赤い再生線は表示しない。ページ送りでは同じ現在tickを赤い線に投影し、線が上端付近に達した更新で全列とルーラーの表示範囲を送る。送った後もその更新のtickを描く。

`Timeline` が既存の文書、編集、選択とPropertiesを共有し、表示の方向と再生方式をMacの表示設定に保存する。演奏位置はPrimaryまたは該当するSecondaryから取得する。前面の縦型Secondaryは自身のTransport位置に追従する。

実施と検証の範囲は計画の進捗表に記録する。[縦型Segment実施計画](../plans/macos-vertical-segment-plan.md)
