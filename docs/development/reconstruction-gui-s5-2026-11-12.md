# GUI-06D S5の参照・演奏・Buffer別収録

2026-11-12（日本時間）。Script Designerを照合したProjectの作業コピーを使った。SceneのAudioPathはPChannel 1〜16を直接のStereo Bufferへ通し、そこから−6 dBのSendをStereo Mix-inへ送る。両BufferにFileOutputを加え、Script Trackの意図的な失敗イベントをS5の入力から外した。未対応ToolはPChannel 2に割り当てられた状態を保持した。[入力生成](../../local/evidence/gui06d-s5/fixture.cpp) · [Script Designerの検証](reconstruction-gui-script-designer-2026-11-12.md) · [FileOutputの原版資料](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#wavemidi-export-toolbar)

| macOS Releaseでの操作 | 照合結果 |
| --- | --- |
| Script Contentを開き、参照をたどる | SceneはReference Runtime、BirdはEmbed Runtimeと表示した。Locate in Treeで対応する文書を選択できた |
| Sourceを編集して保存し、通常の試聴を通す | 終了側のTraceを `S5 verified` に変更した。StartSceneで外部SceneをPrimary、StartBirdで埋め込みBirdをSecondaryとして呼んだ。Core Audio callbackで重なりを確認し、StopBirdで個別停止した |
| 同じProjectを別プロセスで開く | Sourceの変更とaliasからの両試聴を再現した。Scene VelocityはVelocity Tool 2→1の順でPChannel 1に割り当てられ、PChannel 2の未対応Toolは保持された。AudioPathのEffects Listは `Send to 2 Stereo Mix-in \| Direct Take` と `Send Take` を表示した |
| 収録を開始し、ScriptからSceneを再演する | 演奏前にWAV収録を開始し、StartSceneで再演した。Sceneは2秒で自然終了し、その後に収録を停止した。Transportに `Captured 2 FileOutput WAV(s)` が出た。収録後にBirdを単独試聴して停止した |

## 保存値、通知、音声の照合

- 保存した7ファイルは別プロセスでの演奏・収録後にすべてSHA-256が一致した。Script Contentの元チャンクとScene Velocityの全Toolデータは、今回の変更前と一致した。
- Lyricは0 ticksの `Scene cue` と768 ticksの `日本 Beat Cue` を確認した。TrackのTraceは `Track early 8` と `S5 verified 8` が384、768 ticksの順で届いた。収録された発音開始を基準に12,000、24,000 frames。初回と別起動ともにScriptエラー、配送・ルーティング欠落は0件だった。
- `Performance.wav` は直接Buffer、`Performance1.wav` はSend先。48 kHz、ステレオ16-bit、両方511,488 frames。収録内の発音開始は246,272 frames。そこから0〜11,999 framesと36,000〜47,999 framesの左ch、24,000〜35,999 framesの右chに発音があり、他は無音だった。ToolGraphとParameter Controlを適用したVelocityは16、52、16。DLSの2つのRegionのPCM、Velocity、Send減衰から、前後の無音を含む全フレームを独立に計算し、両WAVとも最大int16誤差0だった。

Nativeの保存パネルが最後に使った試験フォルダーに出力した2本は、収録時刻とフレーム数を照合してS5の出力フォルダーへ移した。別起動の収録中にCore Audio callbackで確認したSceneのDLS発音は36,000 frames。音響録音・聴取はR0-04に残る。次はこの保存済みProjectとWAVを基準にS6の欠落・取消し・復旧を検証する。[独立RIFF・PCM・時刻の検査](../../local/evidence/gui06d-s5/verify.py) · [数値とハッシュ](../../local/evidence/gui06d-s5/verified.json)
