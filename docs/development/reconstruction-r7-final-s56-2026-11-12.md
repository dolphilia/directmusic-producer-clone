# 展開したR7配布候補でのS5・S6再試験

2026-11-12（日本時間）。[R7のarm64配布候補](reconstruction-r7-distribution-2026-11-12.md)を展開し、ZIPとアプリ実行ファイルのSHA-256を再照合した。Apple M1 ProのMacBook Proで内蔵スピーカーを選択し、Core Audioを48 kHz／256 framesに設定した。S5で使った合成Projectと6子文書を作業用に複製した。[候補の照合](../../local/evidence/r7-distribution/s56-native/candidate-check.log) · [照合結果](../../local/evidence/r7-distribution/s56-native/verified.json)

## S5の参照と演奏

`Scene Controller.spp` のContainerでSceneのReferenceとBirdのEmbedを確認した。`Locate in Tree` でScene Arrangementを選び、`StartScene` を実行した。画面の再生通知でLyricとScript Trackを確認し、FileOutputで直接経路とSendを別のWAVに収録した。保存後の7ファイルは元の作業入力と一致した。[基準のS5](reconstruction-r7-s5-2026-11-12.md) · [入力のSHA-256](../../local/evidence/r7-distribution/s56-native/input.sha256) · [再生ログ](../../local/evidence/r7-distribution/s56-native/s5-series.jsonl)

## S6の保存失敗と別起動

1. Scriptの `LogLate` の通知を `R7 Final S6` に編集し、アプリの終了を取り消した。Scriptの編集と未保存表示が残った。
2. Projectファイルを退避し、同名のディレクトリを置いてSave Projectを実行した。`Replace output: Is a directory` が表示され、画面の編集が残った。退避したファイルを元に戻した後、7ファイルのSHA-256とScriptの更新時刻・サイズを保存失敗前と照合した。
3. Save Projectを再試行して終了し、同じアプリを別プロセスで起動した。Scriptの変更はソース内の通知文字列1件、Projectの変更は対応するファイルの更新時刻・サイズに収まった。ほかの5子文書のバイトは一致した。初回の試行では画面から抽出したテスト入力に余分な文字列が含まれたため、元の入力から試験をやり直し、変更範囲を再照合した。
4. `MissingAlias` を実行するとMessage Windowに `Line 29: Unknown Container alias: Missing` が出た。実行途中で書き換えた `Count` は7に戻り、再生開始とDLS・Secondaryの生成は各0だった。
5. `Retry1.wav` が既にある場所を収録先に選ぶと `FileOutput destination already exists: Retry1.wav` が出た。既存WAVのSHA-256は一致し、`Retry.wav` は作成されなかった。空の場所を選び直し、`StartScene` の再演奏を2系統に収録した。[保存失敗前](../../local/evidence/r7-distribution/s56-native/before-failed-save.log) · [保存失敗後](../../local/evidence/r7-distribution/s56-native/after-failed-save.log) · [参照エラー時](../../local/evidence/r7-distribution/s56-native/s6-missing-alias.json) · [再演奏ログ](../../local/evidence/r7-distribution/s56-native/series.jsonl)

## PCMと通知の照合

| 試験 | 直接経路／Send各WAVの長さ | 先頭の無音 | 基準と一致した演奏区間 |
| --- | ---: | ---: | ---: |
| S5 | 142,592 frames | 35,840 frames | 各96,000 frames |
| S6 | 140,800 frames | 36,096 frames | 各96,000 frames |

両試験の各WAVは演奏開始位置を揃え、基準S5の対応する経路と16-bit stereo PCMを比較した。演奏区間の全sampleが一致し、後続区間は無音だった。Lyricはtick 0と768、Script Trackはtick 384と768で実行された。Scriptの出力は発音開始から12,000 framesと24,000 framesで、別起動後は後者に編集した通知が出た。DLSの発音は両試験で36,000 frames、Primaryは2.000秒で自然停止した。これはCore Audio callbackと内部のFileOutputの記録であり、音響録音・聴取はR0-04に残る。[検証スクリプト](../../local/evidence/r7-distribution/s56-native/verify.py) · [PCMと通知の照合結果](../../local/evidence/r7-distribution/s56-native/verified.json)
