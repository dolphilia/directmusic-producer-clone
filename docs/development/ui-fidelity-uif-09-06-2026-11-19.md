# UIF-09-06　S5の参照・通知・拡張実行

UIF-09-06を受け入れた。固定した展開済みarm64 Releaseで、外部Sceneと埋め込みBirdの参照、ToolGraphの順序とPChannel、AudioPathの直接出力とSendを保存・別起動後まで照合した。LyricとScript Trackの通知を再現し、FileOutputの各演奏区間96,000 framesは、対応するR7の左右PCMと全サンプル一致した。Release CTestは147件成功した。[独立照合結果](../../local/evidence/ui-fidelity/UIF-09-06/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-09-06/ctest-release.log)

## 原版と比較入力

O。原版UI11の図06と07で、FarmMusicのScript Contentを開いたときのReference Runtimeの10件と、参照行の `Locate in Tree` を確認した。SEG-14では、図75の別起動後にMuteとLyricが復元され、Script Timing図16ではQuick responseの通知が指定小節の手前でMessage Windowに出ていた。今回のMacの通知時刻は下記の合成Projectで計測した。[Script Contentの参照一覧](../../legacy/windows/docs/analysis/original-gui/figures/con-06-script-reference-list.jpg) · [参照行のメニュー](../../legacy/windows/docs/analysis/original-gui/figures/con-07-script-reference-menu.jpg) · [別起動後のMuteとLyric](../../legacy/windows/docs/analysis/original-gui/figures/evt-75-four-tracks-reopened.jpg) · [Quick responseの通知](../../legacy/windows/docs/analysis/original-gui/figures/scrt-16-quick-early-row.jpg)

D。同梱Helpでは、ToolGraphのPChannel GroupとToolの交点、AudioPathのEffects Listに置いたSendとその宛先、ステレオBufferのFileOutputを確認した。複数のFileOutputを使うとWAVに連番が付く。上記を含む7図と関連する6文書は、原版調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とバイト一致した。[ToolGraphの割り当て](../../legacy/windows/docs/analysis/original-gui/figures/toolgraph-help-02-channel-assignment.gif) · [Sendの宛先](../../legacy/windows/docs/analysis/original-gui/figures/audiopath-help-08-send-destination.gif) · [FileOutputのHelp](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-09-06/original.sha256)

L。R7の `Script Audition Proof.pro` と6子文書を作業用に複製した。Transportの初期設定はStandard Stereo、Sceneの演奏はSegment内蔵AudioPathのScene Sendを使用。Core Audioは48 kHz／256 frames。署名と実行ファイルのSHA-256を照合し、初回と別起動のPIDを確認した。両プロセスの終了コードは0。[入力7ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-09-06/input-before.sha256) · [初回プロセス](../../local/evidence/ui-fidelity/UIF-09-06/inspect-process.txt) · [別起動プロセス](../../local/evidence/ui-fidelity/UIF-09-06/replay-process.txt)

## 参照、経路、保存と復元

1280 ptでScene ControllerのScript Contentを開いた。SceneはScene ArrangementへのReference Runtime、BirdはBird OverlayのEmbed Runtime、SamplesはScene PCMのEmbed Runtime。`Locate in Tree` ではScene Arrangementの文書行にフォーカスが移り、TransportのPrimaryも同じSegmentを指した。Save Projectと終了後、別プロセスでは閉じたProjectルートが復元された。900 ptに縮めて各文書を開き、同じ3項目とLocateの対象を再確認した。[1280 ptのScript Content](../../local/evidence/ui-fidelity/UIF-09-06/script-content-wide.jpg) · [別起動のルート](../../local/evidence/ui-fidelity/UIF-09-06/reopen-project.jpg) · [900 ptのScript Content](../../local/evidence/ui-fidelity/UIF-09-06/reopen-content.jpg) · [Locate後のフォーカス](../../local/evidence/ui-fidelity/UIF-09-06/reopen-scene-located.txt)

Scene内蔵のScene Velocityは左からVelocity Tool 2、Velocity Tool 1、Unsupported Tool 1。PChannel 1は最初の2列がOn、PChannel 2は3列目がOnで、未対応Toolの保持とバイパスが通知された。Scene Sendでは直接BufferのEffects ListにSend to 2とDirect Takeが並び、宛先BufferにはSend Takeが入った。両画面の順序と割り当てを別起動で確認した。[初回のToolGraph](../../local/evidence/ui-fidelity/UIF-09-06/scene-toolgraph.jpg) · [復元したToolGraph](../../local/evidence/ui-fidelity/UIF-09-06/reopen-toolgraph.jpg) · [初回のAudioPath](../../local/evidence/ui-fidelity/UIF-09-06/scene-audiopath.jpg) · [復元したAudioPath](../../local/evidence/ui-fidelity/UIF-09-06/reopen-audiopath.jpg)

Save ProjectではScene Arrangementの保存確認にYesを選んだ。元のR7入力は7ファイルとも照合済みのSHA-256を保持した。作業コピーで保存された差は、Scene ArrangementのScript TrackのGroup Bitsを `0x00000001` から `0xffffffff` に揃えた4バイトと、PROに記録された同じSGPのFILETIMEに限られた。いずれもファイルサイズを保持し、残り5ファイルはバイトと更新時刻が一致した。保存後の7ファイルは別起動・再演奏後も一致した。[保存の確認画面](../../local/evidence/ui-fidelity/UIF-09-06/project-save-prompt.jpg) · [Group Bits正規化の既存受入](ui-fidelity-uif-07-274-2026-11-18.md) · [作業コピー保存後のSHA-256](../../local/evidence/ui-fidelity/UIF-09-06/input-saved.sha256)

## 通知、FileOutput、Birdの個別停止

初回はアクセシビリティ操作でStartSceneを選んだ時点で実行され、続けてCall Routine(s)を押したため2回実行された。Script Trackの配送4件とDLS 72,000 framesが記録された。同じ収録を比較から外し、別プロセスでStartSceneを1回だけダブルクリックして採り直した。停止中に収録元としてAudioPath FileOutputを選び、演奏の自然終了後にStop WAV Captureで確定した。[初回の診断](../../local/evidence/ui-fidelity/UIF-09-06/initial-natural.json) · [別起動の収録開始](../../local/evidence/ui-fidelity/UIF-09-06/replay-fileoutput-armed.jpg) · [2本のWAVの確定](../../local/evidence/ui-fidelity/UIF-09-06/replay-capture-final.jpg)

Core Audio callbackはSceneのDLSを36,000 frames処理した。Primaryは3,072 tick・2.000秒で自然終了し、終了後のバッファは無音。Lyricはtick 0の `Scene cue` と768の `日本 Beat Cue`。Script Trackはtick 384の `Track early 8` と768の `S5 verified 8` を配送し、発音開始から12,000／24,000 framesだった。Message Windowには手動の `Scene 日本 12` と両配送が並んだ。Script・経路・Monitor・収録のドロップは0件。[再演奏の計測](../../local/evidence/ui-fidelity/UIF-09-06/replay-series.jsonl) · [終了時のcallback](../../local/evidence/ui-fidelity/UIF-09-06/replay-natural.json) · [Message Window](../../local/evidence/ui-fidelity/UIF-09-06/replay-messages.jpg)

48 kHz・16-bitステレオの直接 `Scene.wav` とSend `Scene1.wav` は、各715,520 frames。先頭の無音593,664 framesの直後から各96,000 framesを比較すると、R7のS5と展開済みR7配布候補の対応経路に全サンプル一致した。直接とSendはそれぞれ固有の波形を持ち、後続区間はいずれも無音だった。[直接のWAV](../../local/evidence/ui-fidelity/UIF-09-06/output/replay/Scene.wav) · [SendのWAV](../../local/evidence/ui-fidelity/UIF-09-06/output/replay/Scene1.wav) · [R7のS5](reconstruction-r7-s5-2026-11-12.md) · [R7配布候補のS5](reconstruction-r7-final-s56-2026-11-12.md) · [照合コード](../../local/evidence/ui-fidelity/UIF-09-06/verify.py)

収録確定後の次の演奏で、Sceneの上に `StartBird` から埋め込みBirdを重ねた。Sourceは `IsSecondary + AtBeat` を指定し、callbackの1.184秒の観測でPrimaryとSecondaryの同時再生を確認した。 `StopBird` はSecondaryだけを止め、Birdの発音は33,408 frames。Sceneは1.792秒の時点で演奏中のまま、2.000秒で自然終了した。Message Windowに `Bird queued` と `Bird stopped` が出た。Birdの起動境界の厳密なサンプル位置、Windows録音との直接比較、音響録音・聴取、物理MIDIは未検証。[重ね再生](../../local/evidence/ui-fidelity/UIF-09-06/bird-overlap.json) · [Bird停止時](../../local/evidence/ui-fidelity/UIF-09-06/bird-stopped-primary-running.json) · [Sceneの自然終了](../../local/evidence/ui-fidelity/UIF-09-06/bird-run-natural.json)

次は同じ候補でUIF-09-07のS6を照合する。[R7のS6](reconstruction-r7-s6-2026-11-12.md) · [統合試験の計画](../plans/macos-original-gui-refinement-plan.md#uif-09-統合と引継ぎのケース)
