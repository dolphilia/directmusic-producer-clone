# 展開候補でのWave・DLS専用PropertiesとSegmentダイアログの統合受入

前回と同じarm64展開候補 `701168a749650ace75e47f9af02add4921ac7c811393e95685ee75422367b069` を使い、署名と実行ファイルのハッシュを再照合した。両Release構成のCTest各159件、描画面の強制失敗・復帰は同じ候補の先行結果を引き継ぐ。証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-specialised-integration.ZKRqW6/`。AppKit窓を共通とし、Controls、Editors、AppKit Reskia Frameの切替をJUCE比較で0、Reskiaで1にした。候補のソースと検証条件は先行記録にある。[前回の統合試験](macos-reskia-properties-integration-2026-11-29.md) · [同じ候補の構築と復帰試験](macos-reskia-timeline-paint-cost-2026-11-29.md)

## Wave項目のタブ・範囲ロック・減衰

`local/evidence/gui05c-wave-track/input/` の `Layer Study.pro` を別々に複製し、日本語1280 ptで開いた。Wave Part 1を展開してChimeを選び、F11でウェーブのプロパティを表示した。EndロックをオンにするとEnd Secのスピンが無効になり、同じEV2785上の2倍と等倍でタブ・ロック・入力のAX矩形が一致した。ロックを解除してLoop、Variation、Performanceを開いた。Performanceの減衰レールの比較領域は両倍率で全画素一致した。ロックの比較では等倍440画素中96画素、2倍1760画素中201画素に色差があり、矩形と入力への反応は一致した。[Waveの専用タブとスライダー](../../apps/desktop/src/editors/WaveEditor.cpp#L68) · [範囲ロック](../../apps/desktop/src/editors/WaveEditor.cpp#L965)

等倍で減衰スライダーをドラッグし、`-6.15 dB` をApply Placementで確定した。Undoで `0.00 dB`、Redoで `-6.15 dB` を復元した。保存して2倍に戻し、別プロセスで同じPerformanceを開いて値を再確認した。空きLayerからウェーブトラックのプロパティも開いた。ログで専用タブ、範囲ロック、スライダー、項目とトラックの背景のReskiaからAppKitへの出力を確認した。画面、AX、素材ハッシュは `verified-wave-{direct,legacy}/{edit,reopened}/`、手順は `entry.zsh` と `wave-actions.zsh`、画素集計は `pixels/wave-*.json`。

入力 `Layer Host.sgp` のSHA-256は `0b8a28bbb10f068f291474a7e3b2ac7e7fef917436058450aa05e982136cbbbf`。保存後は両方式で `65a3e87630c2782cc57fb68c3a6ef8075ca529da1b5c5dac0f612f832625bb16` となり、個別受入の保存結果と全バイト一致した。RIFF独立比較では当該Waveの `waih` の音量だけが0から-615に変わった。Projectと他の資産のハッシュを保持した。結果は `wave-riff.json`。[Waveの個別受入](macos-reskia-specialised-properties-2026-11-29.md#wave項目の実機比較)

## DLSリージョンの減衰

日本語900 ptで `BandProject.pro` を開き、`Mac Tone.dlp` のInstrument 1のC4〜C7リージョンをダブルクリックしてエディターを前面にしてからF11を押した。減衰のOverrideをオン、等倍で `15.39 dB` に設定した。UndoでOverrideが外れ、`0.00 dB` のスライダーが無効になった。Redoで上書きと値を復元し、DLSエディターが前面にあることを確認して保存した。2倍に戻して別プロセスを起動し、同じリージョンで結果を照合した。2倍と等倍のAX値・矩形は一致した。減衰レールと無効な微調整レールの比較領域では、撮影状態に応じて全画素一致か最大RGB差1だった。ログにDLSの専用スライダーのAppKitバッキングへの描画を確認した。証拠は `verified-dls-{legacy,direct}/{edit,reopened}/`、`pixels/dls-*.json`、`dls-actions.zsh`。[DLS専用スライダー](../../apps/desktop/src/editors/ProducerProperties.cpp#L3098)

`Mac Tone.dlp` の入力SHA-256は `988c7a59af8f97f9bb17b62eca93d54e75121affd159d59c576ad6b3fadf6001`、両方式の保存後は `0c7141b29cd69dfe75bb1692eb41a11c935f3bf93691b3ea6bb2351139ff89e1`。独立RIFF比較でC4〜C7の `wsmp` の減衰のみ0→10085990に変わった。ほかの子文書のハッシュは一致した。結果は `dls-riff.json`。[DLSの個別受入](macos-reskia-specialised-properties-2026-11-29.md#dlsリージョンの実機比較)

## WaveとDLSの音声

編集後の別コピーから0〜6144 tickの48 kHzステレオ16ビットWAVを書き出した。Wave、DLSとも192000フレームで、両方式と個別受入時の結果がそれぞれ全バイト一致した。SHA-256はWaveが `803956797c2a1f0ac8940bed1f6c0d6158b6adf3f4af974044ff45c47b96bd5c`、DLSが `230a6a6243bb5404fc492fb162849668e935a08e1b59f358225a37aa91ab3f35`。

Core Audioの実機診断を別に実施し、MacBook Proのスピーカーを48 kHzで開いた。1回目と再演奏でWaveとDLSそれぞれのフレームを確認した。ピークはWaveが0.101491、DLSが0.168778で両描画方式が一致し、停止後は各0だった。Waveの累積フレームはReskia 56320、JUCE 57344で、DLSは両方式とも45344だった。証拠は `audio/`、`audio.zsh` と `wave-dls-audio.sha256`。

## Segment Lengthと単独の境界Properties

`Start Length Proof.pro` を日本語900 ptで開き、Segment1の「セグメント」タブからSegment Lengthを表示した。2倍から等倍へ切り替えて値と操作領域を照合した。Clocktimeを選ぶと時刻欄が有効になり、表示は1分22秒になった。Cancelで21小節を維持し、再度開いて上スピンで22小節を確定した。Undo／Redoで21／22を往復した。

Segmentエディターを閉じ、TreeのSegment1から単独の境界Propertiesを開いた。Valid Startの「任意の位置」が無効であることと、「準備時間の後」の押下・解放を確認した。Undoで「すぐに応答」、Redoで「準備時間の後」に戻した。Save Projectで保存し、2倍へ戻した。別プロセスで22小節と「準備時間の後」を復元した。Reskiaの通常ログでLengthのラジオ、境界のグループ枠・ラジオのAppKitバッキングへの描画を確認した。ラジオの矩形・選択値は両方式で一致し、円の比較領域には等倍で最大44のRGB差があった。

保存した `Segment1.sgp` のSHA-256は両方式とも `995921a70a600a52ccad839447c88401b1d3847ce6a690ee30dce2594de255e0` で、先行の個別受入と一致した。RIFF独立比較で `segh.mtLength` が64512→67584 tick、`dwResolution` が `0x20`→`0x420` に変わり、開始は3072 tickを維持した。証拠は `verified-segment-{direct,legacy}/{edit,reopened}/`、`segment-riff.json`、`pixels/segment-*.json`、手順は `segment-actions.zsh`。[初回のLength・境界比較](macos-reskia-specialised-properties-2026-11-29.md#segment-lengthとboundaryの実機比較)

編集したコピーの3072〜6144 tickの範囲WAVは両方式と先行試験で全バイト一致した。SHA-256は `fecfba923b4750cbfc5f18eb95de9bbd1f6d3dd7b1153b8d6dfba0502e202f31`。内蔵出力48 kHzのCore Audio診断で初回の非無音28157フレーム、ピーク0.0366204、停止後のピーク0を両方式で照合した。結果は `audio/segment-*/` と `segment-audio.sha256`。

## 新規ファイルとトラックの複数追加

`Start Length Proof.pro` の未編集コピーを日本語900 pt・2倍で開いた。Command＋Nで一覧を開いて矢印で項目を変更し、「既定の名前を使用」を解除すると、空欄の間はOKが無効だった。`RasterReview` の入力でOKが有効になり、キャンセル後は入力全ファイルのハッシュを維持した。

Command＋Shift＋Tの「トラックを追加」でShift＋下矢印を押し、BandとChordを選んだ。Escで取り消すと4トラックのままだった。開き直して同じ選択を確定すると6トラック、Undoで4、Redoと別起動で6に戻った。両方式で保存した `Segment1.sgp` のSHA-256は `c561e1a4f8914c8d9c44eaa6110b35bbd62bc31f3f466d8704c306e436084edc`。RIFF比較ではBand（`DMBT`）とChord（`cord`）の追加のみを確認した。追加後の3072〜6144 tickの範囲WAVは、両方式と既存の同区間のWAVで全バイト一致した。内蔵出力48 kHzで発音・停止・再演奏を確認し、ピーク0.0366204と停止後0を両方式で観測した。

Reskiaの通常ログで新規ファイル行、トラック候補行、一覧枠・フォーカス、名前入力のAppKitバッキングへの描画を確認した。証拠は `choices-segment-{legacy,direct}/{edit,reopened}/`、`choices-riff.json`、`choices-audio/` と `choices-actions.zsh`。[新規ファイルとトラック追加の個別受入](macos-reskia-dialog-choices-2026-11-29.md#新規ファイルとトラック追加)

## 候補全体で確認した通常経路

先行17実行に、Wave・DLS・Segment Lengthと境界・新規ファイルとトラック追加の編集と別起動の8実行を加えた。同じ候補の通常25実行で119の描画名を識別し、この範囲でログに現れた暗黙のJUCE描画・合成と分類できないログ行は0件だった。操作ごとのログ、描画名と実際の出力先は `covered-routes.json` に記録した。倍率往復は同じEV2785上で実行した。異なる倍率の物理ディスプレイ間の移動と、未照合のアプリ所有面の統合試験を引き継ぐ。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
