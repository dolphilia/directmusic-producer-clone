# R7のS6 参照欠落・保存失敗・別起動後の復旧

2026-11-12（日本時間）。S4・S5と同じRelease候補を使用。S5の作業コピーから外部Sceneだけを試験フォルダーへ移し、同じ名前・相対位置に戻せるようにした。故障試験にはProject、WAV、不正RIFFの各作業コピーを使った。[Release候補のSHA-256](../../local/evidence/r7-style-layout/candidate.sha256) · [R7のS5](reconstruction-r7-s5-2026-11-12.md) · [S6の先行照合](reconstruction-gui-s6-2026-11-12.md)

| 操作 | 修正候補での結果 |
| --- | --- |
| Sceneが欠落した状態でProjectを開き、参照を開いてStartSceneを実行 | Treeに `Scene Arrangement.sgp (Unavailable)` を表示。TreeとMessage Windowに対象ファイル名、欠落理由、Scriptの5行目を確認した。DLSとSecondaryの生成はともに0 frames。Sceneを元へ戻し、同じプロセスのRefreshで再演奏できた |
| 不正RIFFを開き、Scriptの未保存編集を閉じる操作と終了操作で取り消す | `RIFF chunk exceeds container` を閉じると同じScript Designerに戻った。Traceを `R7 S6 recovered` に変え、文書のCloseとアプリ終了をそれぞれCancelした。Sourceと未保存表示を保持した |
| Project本体と同名のディレクトリを作業コピーに置いてSave Project | `Replace output: Is a directory` を表示し、Sourceと未保存表示を保持した。保存済み7ファイルのSHA-256とScriptファイルの更新時刻を確認した。元のProject本体を戻して再試行すると保存でき、修正したTraceで演奏した |
| 別プロセスで復元し、不明なaliasと連番WAVの衝突を試す | `MissingAlias` は29行目で不明なaliasを報告し、Count 7と発音0 framesを維持した。連番2本目が存在する場合はその名前を表示して収録を開始できず、既存WAVを保持した |
| Sceneを再演奏してBuffer別WAVを確定し、参照変更を取り消す | Sceneは2秒で自然終了。直接音とSend先は各477,440 framesで、35,840 frames目からの各96,000 framesがS5と一致した。Traceは発音開始から12,000／24,000 frames。Add/Remove Filesで外部Sceneを一覧から除いてCancelすると、元の参照を保持した |

再試行と別起動後の保存で、Scriptの差は修正した `scsr` の文字列だけだった。ProjectはScriptの参照ヘッダーのサイズと更新時刻が変わり、GUIDと他の参照を保持した。未対応Toolを含むSceneなど、他の子文書5件は元と全バイト一致した。復旧後に音響録音・物理MIDI機器での確認は未実施。[独立照合](../../local/evidence/r7-s6/verified.json) · [保存失敗後のハッシュ](../../local/evidence/r7-s6/after-failed-save.sha256) · [別起動の診断](../../local/evidence/r7-s6/reopened-series.jsonl)
