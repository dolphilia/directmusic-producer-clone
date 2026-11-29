# DLS参照・Parameter Control・時刻欄の描画

DLS楽器選択の一覧行とBank／Patch読取欄、Add Parameterのグループ枠、時刻イベントの無効な数値欄のベベルを共通部品のReskia切替に接続した。既存の色、幅、入力イベント、選択と履歴を使う。[DLS選択](../../apps/desktop/src/Main.cpp#L1198) · [Add Parameter](../../apps/desktop/src/editors/AddParameterDialog.h) · [時刻イベント](../../apps/desktop/src/editors/TimedEventDialogs.cpp#L117)

通常構成とReskia構成のarm64 Releaseを構築し、CTestは各159件成功。署名済み試験候補のSHA-256は `0ab6df07f72f92e1ab8da85b3b6e881ed47f857998f96f621525c3bb2d881070`。英語・1280 pt・Retina 2倍のAppKit窓を使い、同じ候補の `PRODUCER_RESKIA_CONTROLS=0/1` を比較した。ビルド、CTest、ハッシュ、手順、画素・RIFF比較は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/remaining-reference-dialogs/`、Projectの作業コピーと実機証拠は `local/reskia-reference-dialogs.oANgXN/` に記録した。

## DLS楽器の選択

`local/evidence/r4-audio-export/gui/` のBandProjectでStandalone Bandを開き、Assign DLSからMac Toneの楽器を選んだ。Cancel後は入力5文書のハッシュを保持した。OKで割り当て、別起動で選択窓を再度開いた。Reskia方式ではUndo後のBNPが入力と同じことも確認した。両方式の保存BNPは全バイト一致し、SHA-256は `4fb0af0a1a920893541f25b7bb88553c2f567b8faafc8831b681962987d57b21`。独立RIFF比較でDLS参照の `guid`、`refh` と楽器の `bins` の変更を確認した。通常のReskia表示で一覧行とBank／Patch読取欄のCPUラスタを記録した。選択色の比較領域5,520画素は一致し、読取欄の文字の輪郭に差が出た。手順と証拠は `check-dls-chooser.zsh`、`dls-riff.json`、`dls-{juce,reskia}/{select,reopened}/`。[BandとDLSの演奏基準](reconstruction-gui-band-playback-2026-11-12.md)

## Parameter Controlの追加

`local/evidence/gui06a-parameter/before/` のParam Proofを両方式に複製した。Velocity行を右クリックし、Add New Parameterを開いた。DMOsではWaves Reverb／InGainのOKが無効となり、ToolsではSegment ToolGraphのVelocity GainでOKが有効になった。Cancelは入力を保持した。別の試行で確定し、Undo後のSGPは入力と全バイト一致した。Redoを保存し、別プロセスで表示した両方式のSGPは全バイト一致。SHA-256は `90674b1cdedf02d7c886448e555459634ad084a56af6bfc95be51e7409828f24`。独立RIFF比較では `prcc`、`prph`、`proh` の追加を確認した。枠の比較領域1,496画素は一致した。手順と証拠は `check-add-parameter.zsh`、`parameter-clean-riff.json`、`param-{juce,reskia}/clean/{clean,reopened}/`。[Parameter Controlの既存受入](reconstruction-gui-parameter-2026-11-12.md)

## Scriptの時刻と無効状態

`local/evidence/gui06a-timed-events/input/` のTimed Event Proofで、Script行の空きセルをクリックしてF11を押した。Routineと時刻欄が無効のとき、比較したベベルの712画素が両方式で一致し、ReskiaのCPUラスタを通常表示ログで確認した。隣のSoundを選ぶと時刻欄が有効になり、Start TimeのTickを96→97に変更できた。Undoで96、Redoと別起動で97を表示し、Belongs ToとAt Time Stampを保持した。保存した `Trigger Score.sgp` は両方式で全バイト一致し、SHA-256は `1bbba026f8c1a8ee4c5d45a8b588136d470419afb15e15834e244b2d59cd0ef6`。RIFFでは `scrh` の物理時刻が4,704→4,705 ticksに変わり、`trkh` のTrack Groupも入力の `0x1` から両方式で `0xffffffff` に変わった。手順と証拠は `check-timed.zsh`、`timed-riff.json`、`timed-{juce,reskia}/{edit,reopened}/`。[イベント操作の既存受入](reconstruction-gui-timed-events-2026-11-12.md)

## 保存後の音声

Parameter ControlとScriptの保存済みProjectを使い、0〜6,144 ticksを書き出した。各素材のWAVが両方式で全バイト一致し、SHA-256はParameter Controlが `c4201a7d5e96715a95cb408da027a586328c6b8858a14a9e774599ebe7cd93b4`、Scriptが `f4147f193f1afd2cb42f8c6d20818b8e9bfcf4f08b62177a09d1cf1678039d2d`。実機でPlay From Startし、Parameter Controlは両方式で384,000 DLSフレーム、Scriptは両方式で48,000 DLSフレームと12,719 Waveフレームを記録した。各方式とも自然終了し、最後の出力ピークは0だった。音声結果は `param-{juce,reskia}/clean/audio/` と `timed-{juce,reskia}/audio/` に保存した。

保存済みのDLS割り当ては別の作業コピーでInsert in Primaryから `Band Host.sgp` に適用した。両方式の組立SGPの差は新規BandのGUIDだけ。書き出した0〜6,144 ticksのWAVは全バイト一致し、SHA-256は `778121b2186fe5c60447fa1517eff4660cc1db8d7229d93741e20aff68a06242`。実機でPlay From Startし、停止までに両方式でDLS 51,599フレーム、Wave 48,000フレームを記録した。停止後の最後の出力ピークは0だった。手順は `check-reference-audio.zsh`、組立SGPの比較は `dls-audio-assembly-riff.json`、音声は `dls-{juce,reskia}/assignment-audio/audio-stop/`。
