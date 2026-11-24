# UIF-09-07　S6の参照欠落・保存失敗と復旧

固定したmacOS arm64 ReleaseでS6を受け入れた。参照欠落と不正RIFFの診断、Close／Quitの取消し、Save Projectの失敗からの復旧、別起動後の再演奏を確認した。1280 ptと900 ptで連番WAVの衝突から再試行し、各2本の演奏PCMがS5の対応経路と一致した。同じプロセスのProject Treeに残る欠落表示は保留とした。Release CTestは147件成功した。[独立照合結果](../../local/evidence/ui-fidelity/UIF-09-07/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-09-07/ctest-release.log)

## 原版と比較入力

O。UI11の図20ではScript Contentから参照を一時的に外してCancelすると、Reference RuntimeにBGDawnが残った。図75ではProjectを閉じるときに未保存のBGDawnの保存確認が出た。SEG-14の図03では、別Projectへの貼り付け時にScript5が見つからずファイル選択が開いた。UI13の図84ではFileOutputの開始失敗と出力先、図101ではASCIIパスに変更して収録開始を確認した。今回の不正RIFF、外部Scene復元、同名ファイル衝突はMacのR7合成試験の条件を引き継いだ。参照した3文書と5図は原版調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[参照を残した原版の図20](../../legacy/windows/docs/analysis/original-gui/figures/con-20-script-cancel.jpg) · [原版の保存確認](../../legacy/windows/docs/analysis/original-gui/figures/con-75-close-project-prompt.jpg) · [原版のScript欠落](../../legacy/windows/docs/analysis/original-gui/figures/scrproject-03-missing-prompt.jpg) · [原版の出力失敗と再試行](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#wave-の出力経路と警告) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-09-07/original.sha256)

L。UIF-09-06で保存した `Script Audition Proof.pro` と6子文書を複製した。S5でScript TrackのGroup Bitsは正規化済み。不正RIFFはR7で使った35バイトの `Truncated.sgp` を複製し、連番衝突の `Retry1.wav` にはS5のSend WAVの複製を置いた。macOS 15.6.1で本体を1280×828 ptと900×828 ptで使用し、画像はRetina 2倍。Core Audioは48 kHz／256 frames。証拠を採った3プロセスは固定ZIPの展開先から起動し、いずれも終了コード0。初回のアプリ名によるGUI接続ではDebugが起動したため、編集せず終了し、展開先の絶対パスで接続し直した。[入力7ファイル](../../local/evidence/ui-fidelity/UIF-09-07/input-before.sha256) · [故障試験の入力](../../local/evidence/ui-fidelity/UIF-09-07/fault-fixtures.sha256) · [固定候補](ui-fidelity-uif-09-01-2026-11-19.md) · [S5の保存値](ui-fidelity-uif-09-06-2026-11-19.md)

## 欠落、取消し、Save Projectの再試行

Scene Arrangementだけを退避してProjectを開くと、Treeは `Scene Arrangement.sgp (Unavailable)` を表示した。StartScene 1回でMessage WindowにScriptの5行目、対象SGPと `No such file or directory` が出た。演奏開始、DLS、Secondaryは0。元のSGPを戻し、Script DesignerのRefresh後にStartSceneを実行すると同じプロセスでSceneが2秒再生され、`S5 verified 8` に達した。Treeの `Unavailable` はこのプロセスで残り、別起動では通常のファイル行に戻った。[欠落時のTree](../../local/evidence/ui-fidelity/UIF-09-07/scene-unavailable.jpg) · [欠落の診断](../../local/evidence/ui-fidelity/UIF-09-07/missing-messages.txt) · [復元後の再生](../../local/evidence/ui-fidelity/UIF-09-07/restored-scene-start.txt) · [別起動後のTree](../../local/evidence/ui-fidelity/UIF-09-07/reopened-available.jpg)

`Truncated.sgp` を開くと `RIFF chunk exceeds container` が出た。OKで閉じると元のScript Designerへ戻った。LogLateの文字列だけを `S6 recovered` に編集し、文書のCloseとアプリのQuitをそれぞれCancelした。どちらもSourceと未保存の印を保持した。[不正RIFFの診断](../../local/evidence/ui-fidelity/UIF-09-07/invalid-riff.jpg) · [Close取消し後](../../local/evidence/ui-fidelity/UIF-09-07/cancel-close-kept-source.txt) · [Quit取消し後](../../local/evidence/ui-fidelity/UIF-09-07/cancel-quit-kept-source.txt)

PROを退避して同名の空ディレクトリを置き、Save Projectの保存確認でYesを選ぶと `Replace output: Is a directory` が出た。Sourceの編集と未保存の印が残った。元のPROを戻すと、失敗の前後で7ファイルのSHA-256・サイズ・更新時刻はすべて一致した。Save Projectを再試行すると未保存の印が消え、同じプロセスで `S6 recovered 8` を確認した。保存差分はSPPの `scsr` の文字列1件とPROの該当 `filh` のFILETIME・サイズだけで、Scene参照のGUIDを含む他のデータと残り5ファイルを保持した。別起動・再演奏後も保存した7ファイルは同じだった。[失敗の診断](../../local/evidence/ui-fidelity/UIF-09-07/failed-save.jpg) · [失敗後の編集](../../local/evidence/ui-fidelity/UIF-09-07/failed-save-kept-source.txt) · [失敗後のハッシュ](../../local/evidence/ui-fidelity/UIF-09-07/after-failed-save.sha256) · [再試行後のハッシュ](../../local/evidence/ui-fidelity/UIF-09-07/input-saved.sha256)

## 別起動の診断と2経路のWAV

1280 ptと900 ptの別プロセスで、セッション設定からProjectルートを復元した。SceneをTreeから開け、Scriptには編集が残った。MissingAliasを呼ぶと、29行目で `Unknown Container alias: Missing` が出た。Countは7、起動・DLS・Secondaryは0。1280 ptの一部の単発診断には採取先の指定誤りがあったため、該当する数値は900 ptで専用のプローブを使って再取得した。1280 ptの演奏時系列は別起動用のプローブを直接読んだもので、900 ptでも同じ通知とPCMを独立照合した。[別起動のSource](../../local/evidence/ui-fidelity/UIF-09-07/narrow-reopened-source.jpg) · [不明aliasの診断](../../local/evidence/ui-fidelity/UIF-09-07/narrow-unknown-alias-message.jpg) · [Countと無発音の計測](../../local/evidence/ui-fidelity/UIF-09-07/narrow-unknown-alias-state.json)

AudioPath FileOutputで `Retry.wav` を指定すると、連番2本目の `Retry1.wav` が既にあることをパス付きで示した。既存WAVは同じSHA-256を保持し、1本目は作成されず、演奏も始まらなかった。OKで閉じ、Clear failed WAV captureを押してから空のフォルダーの `Recovery.wav` を指定すると、両幅で収録を開始できた。自然終了後にStop WAV Captureを押すと2本のWAVが確定した。[衝突の警告](../../local/evidence/ui-fidelity/UIF-09-07/narrow-collision-detected.jpg) · [失敗表示の解除](../../local/evidence/ui-fidelity/UIF-09-07/narrow-collision-dismissed.txt) · [収録完了](../../local/evidence/ui-fidelity/UIF-09-07/narrow-clean-captured.jpg)

両幅のcallbackでDLSを36,000 frames処理し、2.000秒・3,072 tickで自然終了した。Lyricは0／768 tick、Script Trackは384／768 tick。通知は発音開始から12,000／24,000 framesで、後者は `S6 recovered 8`。Script、経路、Monitor、収録のドロップは0件。下表の直接・Send各WAVは48 kHz・16-bitステレオで、先頭と末尾は無音。各96,000 framesの演奏区間は、S5の対応経路と全サンプル一致した。[1280 ptの計測](../../local/evidence/ui-fidelity/UIF-09-07/replay-series.jsonl) · [900 ptの計測](../../local/evidence/ui-fidelity/UIF-09-07/narrow-series.jsonl) · [Message Window](../../local/evidence/ui-fidelity/UIF-09-07/replay-messages.jpg) · [照合コード](../../local/evidence/ui-fidelity/UIF-09-07/verify.py)

| 幅 | 各WAVの長さ | 先頭の無音 | WAV |
| --- | ---: | ---: | --- |
| 1280 pt | 590,080 frames | 459,264 frames | [直接](../../local/evidence/ui-fidelity/UIF-09-07/output/clean/Recovery.wav) · [Send](../../local/evidence/ui-fidelity/UIF-09-07/output/clean/Recovery1.wav) |
| 900 pt | 515,328 frames | 389,120 frames | [直接](../../local/evidence/ui-fidelity/UIF-09-07/output/narrow/Recovery.wav) · [Send](../../local/evidence/ui-fidelity/UIF-09-07/output/narrow/Recovery1.wav) |

両幅でAdd/Remove FilesのReference RuntimeからSceneを一時的に除き、Cancel後に元の参照行が残ることを確認した。音響録音・聴取、物理MIDI、原版で同じファイルを欠落・復元したときの表示は未検証。次のUIF-09-08では同じProjectを開いたまま復元した外部SceneのTree表示と文書の入口を照合する。[900 ptの一時除外](../../local/evidence/ui-fidelity/UIF-09-07/narrow-final-reference-removed.jpg) · [取消し後](../../local/evidence/ui-fidelity/UIF-09-07/narrow-final-reference-restored.jpg) · [次のケース](../plans/macos-original-gui-refinement-plan.md#uif-09-統合と引継ぎのケース)
