# UIF-04-40 Secondary枠1だけを境界で停止

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-25-night-stop-request.jpg` | Elapsed 20.014秒。枠1のコンボが有効で、緑の開始アイコンと「Play. (Ctrl+Alt+1) Right click to set options.」が見える。Status Barは「Trigger secondary segment 1. Right click to set options.」。枠2も緑で、Primaryは再生中。 |
| O・`out-26-after-slot1-stop.jpg` | Elapsed 25.585秒。枠1は開始可能なまま、Primaryの赤い位置線は進んでいる。 |

原版は1280×752 px。最初の画像は操作後に枠1の開始表示へ戻った状態。押下から停止までの時刻と待機中の外観は記録されていない。枠2はこの時点までに自然終了できるため、枠1停止時の枠2への影響は画像から判定できない。[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#primary-と-secondary-の開始停止) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-40/original.sha256)

L。macOS 15.6.1のReleaseで、UIF-04-38の合成Projectを1280 ptと900 ptの別プロセスで照合した。Primaryは120 BPM・4/4・20小節のHost。枠1に24秒の220 HzのCue AをBarlineで、枠2に24秒の660 HzのCue Bを文書既定のBeatで開始した。両枠が発音している間に枠1の停止ボタンをクリック。900 ptの停止待ち画像では枠1の停止アイコンとコンボが無効で、枠2には有効な暗赤色の停止ボタンが残った。両幅のCore Audio時系列でも枠1の停止待ち中に両枠が活動していることを確認した。[900 ptの停止待ち](../../local/evidence/ui-fidelity/UIF-04-40/narrow-stop-request.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-40/ax.json)

停止後は枠1のコンボと緑の開始アイコン、原版と同じ開始ツールチップとStatus Barの文言が復帰した。枠2は同じ再生インスタンスのまま活動を続け、コンボは無効で停止ボタンが有効。Hostの再生IDとPrimaryの選択は維持され、Elapsedと位置は進み続けた。枠2が演奏中の外観、Macの停止待ち表示、収録用に追加表示したWave/MIDI Export Toolbarが原版画像との比較条件の差。ツールチップのフォントと幅にも前回と同じ差が残る。[ツールバーの比較](../../local/evidence/ui-fidelity/UIF-04-40/comparison.png) · [Status Barの比較](../../local/evidence/ui-fidelity/UIF-04-40/status-comparison.png)

両幅で、枠1の停止境界は第7小節頭の12.000秒（48 kHzで576,000フレーム）。Core Audioの発音フレーム数から境界後719フレームの解放を確認した。収録WAVの左チャンネルを独立に読み、停止前後の50 ms窓を比較すると、220 Hzは振幅2498.794から0へ、660 Hzは1772.459から1771.226へ推移した（16-bit PCM単位）。両幅とも同じ結果で、12.300秒以降にも660 Hzを検出した。PROと参照ファイル計7点のSHA-256は一致。Release CTestは145件成功。WAVはアプリ出力の収録で、実音の録音・聴取は未実施。[フレーム数と波形の検査](../../local/evidence/ui-fidelity/UIF-04-40/verification.json) · [通常幅WAV](../../local/evidence/ui-fidelity/UIF-04-40/main.wav) · [900 pt WAV](../../local/evidence/ui-fidelity/UIF-04-40/narrow.wav) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-40/ctest-release.log)

UIF-04-40を受入。製品コードの変更はない。次は枠1を再開し、Primaryの通常停止後に両方の開始表示が戻ることと、枠1のBarline保持を照合する。
