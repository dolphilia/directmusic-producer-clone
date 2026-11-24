# R7の共通画面・新規Project・Muteドラッグ

2026-11-12（日本時間）。[最初のRelease候補](reconstruction-r7-candidate-2026-11-12.md)で原版との差を再現し、Muteセルのドラッグと狭い幅のツールバー区切りを修正した。以下の照合に使った候補は `build/r7-release/candidate-integration/DirectMusic Producer.app`。同一バイナリのSHA-256を、画面・保存・WAVの記録に結び付けた。ローカルのアドホック署名と厳密なバンドル署名検査が成功した。[候補のSHA-256](../../local/evidence/r7-gui/candidate-integration.sha256) · [署名検査](../../local/evidence/r7-gui/sign-integration.log)

## S1の画面と文書

| 比較対象 | 最新候補の結果 |
| --- | --- |
| UI01の通常・Synth追加・全表示 | 1280 ptで通常2段、Synth追加3段、全表示9段。全表示はStandard、Bookmarks、Transport Controls、Transport Options、Output Status、Secondary、Synth Status、Wave/MIDI Export、DLS Conditionsの順。第1小節の左線はx=271 pt、続く小節間隔は150 pt。PChannel 10を展開し、停止中のSecondaryと空のOutput Statusを確認した。[原版の全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [Macの通常表示](../../local/evidence/r7-gui/toolbar-compact.png) · [Macの全表示](../../local/evidence/r7-gui/toolbar-all.png) |
| 最小幅900 pt | Secondaryの横スクロールで第4枠を操作できる位置まで移動した。修正前は横スクロール分だけ行が伸び、一定間隔の区切り線が後続のSynth・書き出し・DLSの段を横切った。修正後は各段の下端に線が揃い、全9段の入口を確認した |
| SEG-02、SEG-10、SEG-13の2文書と再読込 | Segment2を開き、横・縦整列とCascadeを実行した。浮動PropertiesはSegment2を示した。Treeの論理ノードからSegment1をアクティブにし、Primaryと編集対象が戻ることを確認した。全表示から通常へ戻して別起動しても、PChannel 10の展開とTimeline左端7074 ticksを復元した。比較Projectと子SegmentのSHA-256は一致した。[原版の文書窓](../../legacy/windows/docs/analysis/original-gui/seg-02-mdi.md) · [別起動前の設定](../../local/evidence/r7-gui/Toolbar-before-reopen.settings) |
| SEG-01の新規作成と取消し | New Projectから新規Segmentを作り、LengthとAdd New Tracksを順に取り消した。Projectを保存して別プロセスで開いた。JAZPのファイル名と文書GUID、20小節の長さ61,440 ticks、4/4のTimeSig Trackが1本あることを独立に確認した。[原版の新規作成](../../legacy/windows/docs/analysis/original-gui/seg-01-creation.md) · [別起動の画面](../../local/evidence/r7-gui/creation-reopened.png) |

## SEG-14のMute

原版と同じPChannel 2の第2小節第2拍→第4拍をドラッグした。最初のMac候補は3840〜4608 ticksだけを保存した。修正後はマウスを離すと始点と終点を1回の履歴で確定する。Macでは同じ拍内の操作を1回の切替とし、Escまたは元の行の外で離すと取り消す。原版資料には押下中の連続した動きと履歴の観測がないため、この部分はMacで決めた（I）。[原版のドラッグ結果](../../legacy/windows/docs/analysis/original-gui/figures/evt-59-mute-drag-result.jpg) · [Macの再読込画面](../../local/evidence/r7-gui/mute-final.png)

保存した消音区間は3840〜4608と5376〜6144 ticks。中間の第3拍は発音した。1回のUndoで元のSGPとバイト一致し、Redoで両端が戻った。別PChannelでマウスを離す取消しでも保存値は一致した。Mute修正直後の候補を別起動すると画面に両方の `X` が戻り、Core Audioの演奏が7.5秒で自然終了した。編集前後のWAVでは右チャンネルの120,000〜125,999および168,000〜173,999 framesが無音になり、左チャンネルは全360,000 framesが一致した。区切り線の修正を含む最新候補でも同じWAVを得た。[Mute修正直後のSHA-256](../../local/evidence/r7-gui/candidate.sha256) · [独立照合結果](../../local/evidence/r7-gui/verified-mute-and-toolbar.json) · [別起動と再演奏](../../local/evidence/r7-gui/mute-reopened.json)

隣接する2拍で共有するMuteレコードの拡張バイト、逆向きのドラッグに相当する編集順、後の拍が無効な場合の原子性を自動試験に追加した。Debug／ReleaseのCTest各143件、core ASan／UBSan 142件が成功した。[Muteの形式試験](../../tests/segment_edit_tests.cpp) · [Release試験結果](../../local/evidence/r7-gui/ctest-toolbar.log)

## 保存済み演奏の回帰と残る確認

同じ候補の別プロセスで、S2のStageと共有時計、S4の内蔵Patternと外部Styleから48 kHzの範囲WAVを作り直した。4本が各工程の受入時のWAVと全バイト一致した。入力は作業コピーを使い、再書き出し後のSHA-256を照合した。R7でのS2の演奏収録・境界操作とS3〜S6の編集・復旧操作は引き続き実施する。StylePlayerのSeed欄と確定ボタンの狭い画面での照合も残る。[S2の既存受入](reconstruction-gui-s2-2026-11-12.md) · [S4の既存受入](reconstruction-gui-s4-2026-11-12.md) · [最新候補のWAVと照合ログ](../../local/evidence/r7-gui/ranges/)

最新候補のGUIでStageの音符をGrid Quantizeし、MIDI 49の開始を10,800から10,752 ticksへ揃えた。Undo後は編集前とバイト一致し、Redo後にExpressionの終点を48から64へ変更した。Save Project後のStageは既存のS2受入ファイルと全バイト一致した。他の子文書12件は編集前のSHA-256を保持した。[今回の保存SGP](../../local/evidence/r7-gui/sequence-input/Stage.sgp) · [今回のUndo](../../local/evidence/r7-gui/stages/sequence-undo.sgp)

最新候補でMacBook Pro内蔵出力を使い、48 kHz／256 frames・8 Sequence Track・64同時発音の負荷試験を600.000秒実施した。28,800,256 frames、112,501 callbacks、299回の文書編集、75回のループを記録した。編集失敗とcallback処理の締切超過は0件で、最大処理時間は0.544 msだった。演奏は測定終了まで継続した。測定対象はcallback処理時間。[10分負荷試験の結果](../../local/evidence/r7-gui/performance-600s.json)

Core MIDIの接続一覧を読み取り、利用可能なsourceとdestinationが各0件であることを確認した。物理機器の接続・録音・送受信は未検証。今回の音声記録はCore Audio callbackと書き出しWAVで、音響録音・聴取は残る。[機器の確認ログ](../../local/evidence/r7-gui/midi-devices.txt)
