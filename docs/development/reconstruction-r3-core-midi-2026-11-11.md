# R3：Core MIDIと基本録音（2026-11-11）

後続：[Band実装記録](reconstruction-r4-band-2026-11-11.md)。本書の件数・binary・未着手範囲はCore MIDI実装時点の記録であり、後続の結果で過去の証拠を上書きしない。

状態：機器選択、MIDI input／echo／record／output、切断・再接続・Panicを接続した。実Core MIDIの仮想endpointとCore AudioでDebug／Releaseを確認し、画面からの録音・1回のUndo／Redo・Project保存・別Releaseプロセスでの再読込を確認した。実機、音響録音、secondary／Transition、R2の残る操作回帰、R4〜R7は未完了。R3全体や計画全体の完了とはしない。

前段は[SMF実装記録](reconstruction-r3-midi-2026-11-11.md)、正本は[先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)。Windowsの機器や原版を新たに起動した検査ではない。

## 操作と文書への反映

Transportの **MIDI...** から入力・出力をdevice identifierで選び、入力・出力それぞれにPort 1〜256を指定する。表示のPort 1はPChannel 1〜16、Port 3は33〜48に対応する。入力monitorはOff／Internal synth／MIDI Thru／Synth + Thru。設定は現在のsessionに限り、原版文書にMacの機器名を埋め込まない。

**Record** またはControl+Rで録音し、Stop Rec／Stop／Panicで確定する。演奏中の文書とSequenceを開始時に保持するので、別窓や次のPrimaryへ選択を移しても録音先をすり替えない。停止中ならcursorから再生して録音する。count-in中の入力はmonitorできるが文書へ録音しない。録音全体を1回の文書commandとして追加し、既存音符を残すoverdubとする。

同音の重なりはPChannel・key別のFIFOで対応付ける。loopごとのpassを分け、押したままのkeyを境界で閉じて次passへ引き継ぐ。sustainを停止・境界で解放し、残留音を防ぐ。録音中にSequenceが削除された場合は別のSequenceへ取り込む。取り込みが失敗した場合はRecovered MIDI Take文書への回収を試み、失敗も通知する。録音中のProject置換やQuitは、takeの確定後に未保存確認へ進む。

これらの録音規則、loop分割、Mac用のPort対応、内蔵音源による停止中の試聴はIである。原版の全録音設定・同期・latency compensationを再現したとの主張ではない。

## 実時間処理と出力範囲

- 入力callback→音声block、音声block→出力worker、音声block→文書側のcaptureに固定長queueを使う。容量はそれぞれ8,192／16,384／16,384要素（ringの空き1要素を除く）。1 blockで処理する入力は最大512件。overflowは件数を記録してPanic・録音停止へつなぎ、保持できたtakeを通知する。take全体も100万入力eventを上限とする。
- 音声threadは機器のopen／close、出力API呼出し、文書変更、vector生成をしない。MIDI outputは専用workerがsample offsetと出力latencyに対応する単調時計で送る。OSの送信APIと外部機器の演奏時刻の完全一致を保証するものではない。
- Panic・機器切替は世代番号を変える。古い入力は音源へ適用せず、古いThru packetが新しい出力へ送られないようqueueでも世代を検査する。切断listenerと機器列挙を併用し、同じidentifierなら再openを試みる。再作成でidentifierが変わる機器は再選択する。
- 出力は選択した1機器・1 Portに対応する。他のPChannel群はmodulo 16で重ねず、状態欄のUnroutedへ数える。複数機器へのPort別routingは未接続。
- Note On／Off（release velocityを含む）、CC、pitch bend、channel／key pressure、programを外へ出す。RPN／NRPN CurveはCC列へ変換する。内蔵音源はvolume／pan／expression／sustain／pitch bend等の対応範囲で演奏する。
- seek／loopでbank・program・基本controller・held noteをchaseする。全CCやpressureの状態chase、Bandからのruntime音源割当、MIDI clock／MTC、SysEx実行は未接続。SysEx等の非channel入力はignoredとして数え、対応済みのように録音しない。

録音時刻はRendererのsample clockから768 PPQへ変換する。入力は次の音声blockで扱い、演奏者の入力遅延補正は未実装。試験の許容値は録音開始32 clocks、出力duration／worker遅れ15 ms、Thru 100 msとして実行前に固定した。

## 検査

Debug／ReleaseのCTestは各**36件成功**。JUCEなしASan＋UBSanは**35件成功**。`transport_publication`はTSanでも成功し、live input・MIDI sink・Panic／chase・再生中プラン更新を含む音声threadでnew／delete 0を検査した。TSanの範囲は純粋Rendererであり、Core MIDI driver／JUCE／出力worker全体のrace検査と同一視しない。

追加した`live_midi`／`midi_wire`／`midi_take`では、停止中monitor、sample offset、古い世代の入力拒否、sustain／Panic、外部MIDIのNote On／Off・release velocity・program・pressure、seek chase、重複key・loop pass・停止、1回のUndo／Redoを確認する。

`producer_core_midi_probe`は別プロセスに仮想keyboard／monitorを作り、実Core MIDIを通して入力・出力を検査する。親側は48 kHz／256 framesでCore Audioを動かす。切断検出には非同期通知を最大2秒待ち、endpointが消えた状態を観測してから再作成する。試験開始前には他のMIDI入力・出力は0件だった。物理機器の試験を実施したという意味ではない。

| 最終probe | Debug | Release |
| --- | --- | --- |
| 結果／手順 | 成功／22段階 | 成功／22段階 |
| 入力／出力 | 10／18 channel messages | 10／18 channel messages |
| 切断／再接続 | 各2 | 各2 |
| input／output／capture欠落 | 全て0 | 全て0 |
| 最大worker遅れ | 1.354 ms | 0.568 ms |
| 96-clock音符の出力duration | 60.638 ms（基準62.5 ms） | 63.194 ms（基準62.5 ms） |
| Thru | 25.316 ms | 25.186 ms |
| 切断・最終Panic後peak／残留key | 全て0 | 全て0 |

データは`local/evidence/r3-midi-live/{debug,release}/core-midi.json`、peerの命令・monitor受信列、RecordedTake.sgp／.midに保持した。異なるPortの音符が出力されずUnroutedへ数えられること、再接続後の別音高77／80が到達することも確認した。

同一プロセスの仮想機器では切断状態を十分に観測できず、失敗JSONを保存して別プロセスへ分けた。初期の切断処理ではdead endpointへのresetでJUCE assertionも発生した。disconnection listenerと出力ready検査を加え、最終probeでassertionが出ないことを確認した。途中結果を合格へ書き換えていない。

## 画面からの録音と再読込

1. 通常Debug起動で仮想keyboard／monitorを選び、Synth + Thru、Port 1を設定。
2. New FilesでLive MIDI Takeを作り、画面のRecordから録音。program 41、CC7／CC64と、音高69・velocity 100・release 23、音高72・velocity 80・release 45を送信し、Stop Recで確定。
3. Select Allで2音を確認し保存。1回のUndoで音符・control・programが除去され、1回のRedoで復元。Project／子文書を保存しdirtyが消えた状態で正常終了。
4. production codecを使わないPythonのRIFF解析で保存物を比較。2音の開始11108／11502、duration 869／786、release 23／45、program・Curveの復元を確認。
5. 別ReleaseアプリでLiveMidiProject.proを開き、Select Allで2音と開始4:3:356、PChannel 1を確認。
6. 別の音符文書PortsAndControlsを開き、元の文書を再生中に次のPrimaryとして選択。Playing Live MIDI Take／Next: PortsAndControlsの表示を確認。停止後に切替。Current Tempo 240からSpeed 200%、count-in 1 barと次文書のCount-in表示、Panicを確認。追加した試験用importは保存せず終了し、保存済みProjectを保持した。

保存物は`local/evidence/r3-midi-live/gui/`。`gui-file-audit.json`に各ファイルのSHA-256と独立解析、`audit.py`に解析手順、`reopened-release.png`に再読込画面を残した。起動時のtoolbar生成順の不具合も画面試験で検出し、未生成buttonを参照しない配置へ修正した。

## 続く作業

実機MIDIや音響録音の結果は未確認としたまま、R2の残るUI回帰、secondary／Transitionの対応範囲、R4のBand／DLS／Waveへ進める。MIDIの成立を音色互換性・原版での保存互換性・R7の統合完了へ読み替えない。
