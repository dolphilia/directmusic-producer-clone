# R7のS5 Script参照・ToolGraph・Buffer別収録

2026-11-12（日本時間）。StylePlayer修正後のS4と同じRelease候補で、S5の保存済みProjectを作業コピーにした。Script Contentの外部SceneはReference Runtime、埋め込みBirdはEmbed Runtimeと表示され、SceneのLocate in Treeを確認した。初回の収録では前の試聴で開始したBirdの発音が残った。別プロセスを設定ファイルだけで起動し、Scene単独の収録を取り直した。[Release候補のSHA-256](../../local/evidence/r7-style-layout/candidate.sha256) · [S5の先行照合](reconstruction-gui-s5-2026-11-12.md)

| 操作 | 修正候補での結果 |
| --- | --- |
| Projectの復元とSceneの子窓 | ToolGraphはVelocity Tool 2→1の順でPChannel 1に割り当てられ、PChannel 2の未対応Toolを保持した。AudioPathは直接Bufferの `Send to 2 Stereo Mix-in \| Direct Take` とSend先の `Send Take` を表示した |
| StartSceneを1回実行し、FileOutputを収録 | 48 kHz／256 framesのCore AudioでDLS 36,000 framesを生成し、2.000秒で自然終了した。直接音とSend先のWAVは各534,016 framesで、234,240 frames目からの各96,000 framesは先行S5の対応するPCMと全バイト一致した。両端の無音も確認した |
| LyricとScript Trackの診断 | 0 ticksの `Scene cue` と768 ticksの `日本 Beat Cue` を確認した。`Track early 8` と `S5 verified 8` は384、768 ticksで届き、収録内の発音開始から12,000、24,000 framesだった。Scriptエラー、配送・ルーティングの欠落は0件 |
| 収録後に外部Sceneと埋め込みBirdを重ね、StopBirdを実行 | 重なりと個別停止をcallbackで確認した。停止時点までにBirdが42,560 framesを生成し、その後もPrimaryが発音して2.000秒で自然終了した |

Save Project後に7ファイルのSHA-256がすべて入力と一致した。確認した音声は演奏ミックスの内部出力とBuffer別WAV。次は同じ候補とS5の作業コピーを使い、S6の参照欠落・取消し・保存失敗・復旧を確認する。[照合結果](../../local/evidence/r7-s5/verified.json) · [時系列ログ](../../local/evidence/r7-s5/reopened-series.jsonl) · [WAVの出力先](../../local/evidence/r7-s5/output/clean/)
