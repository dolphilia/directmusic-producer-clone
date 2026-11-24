# GUI-06A Parameter Controlの追加と曲線

2026-11-12（日本時間）。原版の同梱Help（D）を基に、Parameter Control行の右クリックに `Add New Parameter` と `Draw Curve` を追加した。Add ParameterではDMOs／Toolsを切り替え、Stage、Object、PChannels、Parameterを確認する。SegmentのToolGraph、埋め込みAudioPath、埋め込みがない場合のTransport AudioPathから候補を得る。対応するVelocity Toolがまだなければ、SegmentのAudioPathに追加できる。原版の画面根拠はHelpの図で、現行Windows調査での操作記録はトラック追加一覧まで。[原版Helpの図と調査範囲](../../legacy/windows/docs/analysis/original-gui/seg-14-control-triggers-script.md#parameter-control-の追加と曲線)

対応するToolが同じStageに複数ある場合は、クラスと対象PChannelに一致するToolの出現順を `proh` のObject Indexに保存する。単一PChannelのToolはその番号、複数または全チャンネルのToolは全対象を保存し、再生時はTool自身のPChannel割当に従う。候補を選ぶだけでは文書を変更しない。AudioPathのDMOや未登録Toolは候補と保持対象に含め、Macで自動化できないものはOKを無効にする。[対象の保存と再生](../../modules/formats/src/param_control.cpp) · [既存のVelocity Toolと形式の記録](reconstruction-r6-param-2026-11-11.md)

| macOS Releaseでの操作 | 結果 |
| --- | --- |
| SegmentのToolGraphと埋め込みAudioPathを切り替え、DMOsを選択 | Stageごとに異なるToolを表示した。AudioPathのWaves ReverbはInGainを表示してOKを無効にした。Cancelで元の空行へ戻った |
| SegmentのToolGraphからVelocity Gainを確定 | PChannel 1の行が増え、Objectタブに対象を表示した。独立読取でStage `0x1300`、PChannel 0（ファイル上の起点）、Object Index 0、Parameter Index 0を確認。既存ToolGraphとAudioPathのバイトは一致した |
| 第1拍から第3拍までDraw Curveでドラッグ | 0〜1536 ticksのLinearを作成した。Start Timeを第2拍へ移すとEnd Timeは第4拍へ移り、Duration 1536を保持した。開始を戻し、Start Valueを0.25、End Valueを0.75にした。Flip Horizontalで0.75／0.25へ反転し、Undoで戻した |
| 保存して終了し、別プロセスで同じProjectを開いて再演奏 | Curve Propertiesは0.25／0.75と1536 ticksを復元した。Core Audio callbackは48 kHzで384,000 DLS framesを生成し、8秒で自然終了した。再演奏後のProject・Segment・DLSは初回保存と全バイト一致した |

保存したCurveは `prcc` の24-byteレコード1件。Velocity 100の8音を25／50／75／75／75／75／75／75で発音し、50の音からDLSの別Regionを使った。別起動の範囲WAVは48 kHz・384,000 framesで、DLSのPCMとベロシティから独立に計算した左右の全サンプルに対し最大int16誤差0だった。[合成入力](../../local/evidence/gui06a-parameter/fixture.cpp) · [別起動画面](../../local/evidence/gui06a-parameter/02-reopened.png) · [独立検証](../../local/evidence/gui06a-parameter/verify.py) · [結果](../../local/evidence/gui06a-parameter/verified.json)

Curve(s)には開始・終了・長さ・両端の値・形状・Start Modeを置いた。Velocity ToolはInstant／Linearを扱い、固定始点の反転を接続した。動的な始点の反転とInstantの時間反転は無効。1件の曲線を編集する。原版Helpの個別折りたたみ、複数曲線の一括編集、DMO自動化、Clock Timeの時刻編集は差として残る。Transport AudioPathを使う候補は現在の試聴設定から取得する。今回の別起動はSegment内で完結するToolで照合した。

`param_codec` で同じクラス・同じPChannelの2つ目のToolへの割当、無効な対象の拒否、同じ対象の再追加、Enable Playを外した場合の適用停止を検査した。MacのCTestはDebug／Release各141件、core ASan／UBSan 140件成功。音響録音・聴取はR0-04に残る。次にSegment TriggerのSegment／Motif・BoundaryとScript Trackの参照選択を照合する。[回帰試験](../../tests/segment_edit_tests.cpp) · [GUI-06Aの受入手順](../plans/original-gui-fidelity-plan.md#gui-06aの受入手順)
