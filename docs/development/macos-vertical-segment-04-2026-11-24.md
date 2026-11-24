# VSEG-04 縦型CCの開始点とPartの音色編集

2026-11-24（日本時間）。CC列をSequence Partの横に置き、縦軸を時刻、横軸をコントローラー値とした。曲線の選択、移動、端点と挿入は既存のCurve編集とPropertiesへつなぐ。Tempo・TimeSigの選択と挿入、複数の時系列トラックのラベル表示を接続した。

1280 ptの通常Releaseで `Vertical Playback.pro` のPChannel 1のExpressionの開始点を61 pt上へドラッグした。独立RIFF読取で開始2,304から3,072 tick、長さ2,304から1,536 ticks、始値104と終値80を確認した。Cmd+Zして保存したSGPは入力と全バイト一致した。画像、候補、保存物と操作スクリプトは [VSEG-07の実施記録](macos-vertical-segment-07-2026-11-24.md) が示すケース領域の `cc/` にある。

同じ入力を複製し、1280 ptの通常ReleaseでPChannel 2の縦型Partヘッダーから `Piano` → `Piano 2` を選んだ。0 tickのBandイベントでPChannel 2のプログラムが0から1へ変わり、他チャンネルのプログラムと時刻は同じだった。隣のBand操作ボタンから `Open Band Editor` を選ぶとPChannel 2が選択された。保存後、別プロセスで同じProjectを開き直してプログラム1を確認した。`local/evidence/vertical-segment/VSEG-04/` に `verify-band.py`、`read-band.cpp`、`band.log`、`band-1280/` の候補設定・画面・保存物がある。候補は `VSEG-05/Verified.app`、実行ファイルのSHA-256は `13c2e669600b429345cd139a0487c26cdfb18056feb34355738960c3c46c20af`。

## CC列の開閉とResetを持つ曲線の作図

900 ptの通常Releaseで、PChannel 1のSequenceヘッダーのメニューから `Hide CC Tracks` を選んだ。表示を閉じて保存物が入力と全バイト一致したことを確認した。別起動で開閉状態を復元し、同じメニューの `Show CC Tracks` でExpression列を表示した。CC列の `Draw Curve` でドラッグのプレビューを作り、Escで取り消すとファイルは入力と一致した。

再試行では768 tickから768 ticksのカーブを保存した。保存ファイルを比較用の読取ツールで開き、始値31、終値102、Resetフラグ1とReset Duration 23,040 ticksを確認した。横型へ切り替えてUndoすると入力と全バイト一致し、Redoと別起動で作図したカーブが戻った。ループを通したResetの発音確認は残る。

共通候補は `local/evidence/vertical-segment/VSEG-04/Shared.app`（SHA-256 `84901bd89418617f91821cf251bde3985505601756c9675cae35e62e67ba5d2b`）。同じCMake Release先でコンパイルとCTest 157件が成功した。`shared-build.log`、`shared-ctest.log`、`verify-controller.py`、`read-curves.cpp`、`controller.log` と `controller-900/` に記録した。

## 同じtickのTempoとTimeSigの編集

1280 ptで3,072 tickにTempoとGroup 2のTimeSigがある合成Projectを開いた。縦型のTempo列からPropertiesを開き、60から90 BPMへ変更した。同じ高さのGroup 2のTimeSig列からダイアログを開いて、7/8から5/8に変更した。保存物のRIFF読取で両イベントが3,072 tickのまま、後者の1分割が保持されることを確認した。横型の2回のUndoで入力と全バイト一致し、2回のRedoで編集後のSGPに戻った。縦型の別起動で表示と保存値を確認した。このケースは編集と保存の照合に使った。[合成入力](macos-vertical-segment-02-2026-11-24.md#拍子変更点とclock-time) · [候補とCTest](macos-vertical-segment-07-2026-11-24.md)

`local/evidence/vertical-segment/VSEG-04/` の `verify-timing.py`、`timing.log`、`timing-1280/` に操作・設定・保存物・画像がある。

## 同じ拍のTempoの切り替え

同じ拍の3イベントを含む素材で、縦型のTempoセルを右クリックするたびに、拍頭の値が再選択されていた。TimeSigの選択は小節単位を維持し、Tempoセルでは横型と共通の表示中イベントを引き継ぐようにした。

1280 ptの通常Release `TempoCycle.app` で `Cycle Tempos` を同じセルから3回実行した。選択中の値は60→90→105→60 BPMと巡回し、Propertiesの値と一致した。横型への切り替えと保存後のSGPは入力と全バイト一致した。候補の実行ファイルSHA-256は `09c685a5988e65098bbab838cd475cb8a35a60b3f0d374eca5fea8903ec0301f`。同じビルド先でコンパイルとCTest 157件が成功した。`tempo-cycle.cpp`、`tempo-cycle-input/`、`verify-tempo-cycle.py`、`tempo-cycle-1280/`、`tempo-cycle-build.log` と `tempo-cycle-ctest.log` に記録した。

同じ候補の900 ptで、WGUI-17-01の `Loop Study.pro` の `At End` を縦型で再生した。演奏中に鍵盤追従とページ送りを切り替え、2回の折り返しと自然終了までCore Audio callbackと演奏SMFを採取した。SMFは既存の横型 `CC-At-End.mid` と全バイト一致した。ExpressionとPitch Bendは折り返し時に前周の終値を保持し、終端で中立値に戻る。`cc-loop-input/`、`verify-cc-loop.py`、`cc-loop.log` と `cc-loop-vertical/` に再現条件と収録がある。[既存の境界・時刻の独立照合](wgui-17-01-2026-11-21.md#s1s6と演奏出力)

## Bandの発音境界

1280 ptの `VSEG-06/EchoClockVerified.app` で `Playback Study.pro` の縦型から `Boundary` を再演奏した。48 kHzのCore Audio callbackでDLS 64 frames、3,072 tickの自然終了を確認した。切り替わる実時刻2,303 tickを範囲WAVで照合し、同じ入力とStandard Stereoで既存結果のPCMと一致した。音量変更前後でframe 71,938は左右587／595、frame 71,969は−672／−1,454から−584／−1,264になり、frame 72,000でも続いた。PChannel 10のframe 78,125は392／396を保った。最初は既定のStandard Stereo & Reverbを使ったため終盤のサンプルに差が出た。既存の比較と同じAudioPathの条件で再測定した。

`band-boundary-input/`、`verify-band-boundary.py`、`band-boundary-1280/` に診断とWAVを置いた。[素材と比較値](reconstruction-gui-band-playback-2026-11-12.md) · [候補のハッシュとCTest](macos-vertical-segment-06-2026-11-24.md)
