# GUI-04 Secondary Segment Toolbar

2026-11-12。原版5.3.0.900の全ツールバー表示には、番号付きの4枠、空の候補欄、無効な開始ボタンが写っている。同梱Helpには1〜99枠の調節、浮動表示、開始ボタンの右クリックによる試聴設定、演奏中の境界停止がある。枠に文書を入れた状態の原版操作は追試項目だった。個別の境界停止には、SDKの `StopEx` に従って演奏中のPrimaryの拍子を使う。[原版の停止画面](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [UI13調査とHelpの図](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#primary-と-secondary) · [DirectX SDK StopEx](https://documentation.help/DirectMusic/documentation.pdf#page=683)

## Mac版の操作

- Viewから番号付きの枠を1〜99表示できる。表示数はアプリの設定に保存し、文書の選択と枠別の試聴設定はセッション中に保持する。Projectに読み込んだSegmentとStyleのMotifが候補になり、浮動／ドック切替と表示数の変更で選択や再生を維持する。現在の音声エンジンは再生中と予約中を合わせて4枠を扱い、Scriptや既存の試聴もこの上限を共有する。
- 各枠の番号または開始ボタンの右クリックから試聴設定を開く。即時、Grid／Beat／Barline、Segment End、Segmentの既定値、Align／Valid Start、次のPlay Markerを選べる。Markerがないときは選択した境界を使う。初期値は従来のMac版と同じ即時。Cancelでは変更を破棄する。
- 通常のPrimary Stopは再生中のSecondaryと予約を同じ境界で止める。ControlクリックによるPrimaryだけの停止も利用できる。枠別の停止は指定した枠だけに作用する。手動のControlling Segment、Cut Off、After Prepare Time、Bookmarkへの枠別設定の保存は未実装。

## Releaseでの照合

合成Projectで、12/4・60 BPMのPrimary `Host`、4/4の `Cue A` と `Cue B`、Styleの `Chime` Motifを使った。`Host` は32秒のMusic Time Infiniteループ、停止条件はBarline。CueはWave、MotifはDLSで発音する。

| 操作 | 確認結果 |
| --- | --- |
| 枠数と浮動表示 | 1から3へ変更し、浮動／ドック切替で3文書を保持。再起動後は3枠を復元した。99枠に増やして横スクロールし、最後の空欄と無効な開始ボタンを確認した |
| 枠別の試聴設定 | 開始ボタンの右クリックでOptionsを開き、Align to BarlineでValid Startが有効になった。Cancel後に即時の設定が保持され、BarlineのOKは指定枠だけに適用された |
| 予約と同時再生 | 開始前に取り消した予約は発音しなかった。再予約したCue AとCue B、Chimeが12.160秒時点で同時に演奏中で、WaveとDLSの発音カウンターが増加した |
| 枠別の境界停止 | Cue Aの停止要求を16.000秒時点に観測した。Cue自身の次の小節境界である20秒を過ぎても演奏が続き、Primaryの24秒境界で停止した。24.096秒の観測ではCue BとChimeは演奏を継続。3/8のPrimaryと4/4のSecondaryを使った回帰試験でも、6,000フレームのPrimary境界で停止することを確認した |
| Primaryの境界停止 | ループ後にCue Aを再予約。PrimaryのBarlineであるElapsed 44.000秒、演奏位置9,216 ticksでCue BとChimeが停止し、Cue Aの予約は発音せず解除された |
| Primaryだけを止める | Cue Bの単独試聴中にPrimaryを開始し、ControlクリックでPrimaryだけを停止。Cue Bの発音が続き、枠別の停止で無音になった |

作業前後で合成入力7ファイルのSHA-256は一致した。入力生成と独立検査の `fixture.cpp`、`check.py`、`audit.json`、Releaseの時系列ログは `local/evidence/gui04-secondary/` にある。時系列はCore Audio callbackの出力を監視した結果で、音響録音・聴取は未実施。原版の新たな実行は行っていない。

Debug／ReleaseのCTest各129件、core ASan／UBSan 128件が成功した。`transport_secondary` は独立停止、拍子の異なる境界、グループ停止と同じフレームの起動予約取消し、リアルタイム処理内の割り当てを検査する。[Transport回帰試験](../../tests/transport_tests.cpp)
