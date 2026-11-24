# UIF-04-73 既定AudioPathとToggle MIDIの再生条件

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `opt-116-no-path-still-stopped.jpg` | Segment1。No Default AudiopathでPlay From Startを押した後も緑の開始ボタン。位置線は先頭、Offsetは0。 |
| `opt-119-embedded-props.jpg`（391×200 px） | SSBirdのSegment Properties。6 Bars、Start at 1／1／1／0。Play on new instance of embedded audiopathをチェック済み。 |
| `opt-124-embedded-path-level.jpg`、`opt-136-bird-no-path-midi-on-check.jpg` | SSBird。No Default AudiopathではToggle MIDIのオン・オフとも開始表示のまま。位置線は先頭、Output Statusには赤いAll Notes Offだけ。 |
| `opt-129-bird-midi-off-check.jpg`、`opt-140-bird-on-level.jpg` | Standard Stereo & Reverbに戻すとオン・オフとも停止ボタンを表示し、位置線が進む。Output StatusのPChannel 11に黄色のレベル。 |

原版の入力候補はNone。開始判定はTransport、位置線、Output Statusの観測による。[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#既定-audiopath-と再生の組み合わせ) · [原版6枚](../../local/evidence/ui-fidelity/UIF-04-73/original.jpg)

L。macOS 15.6.1、Retina 2×、Releaseの1280×828 ptと900×828 pt。原版の音声素材に代えて、4/4でWave Trackが2行あるSegment1と、1/4・100 BPM・6小節でPChannel 11にDLSを割り当てたSSBird Studyを生成した。SSBird Studyは出力を減衰させたステレオAudioPathを埋め込み、設定が出力に反映されることも比較した。[素材の生成元](../../local/evidence/ui-fidelity/UIF-04-73/fixture.cpp) · [MacのSegment Properties](../../local/evidence/ui-fidelity/UIF-04-73/main-embedded-properties.jpg)

| 操作 | Macでの確認 |
| --- | --- |
| Segment1の編集位置を進め、No Default AudiopathでPlay From Start | 4144 tickから0へ戻り、Offsetは2.697秒から0。開始ボタンを保持し、警告、再生中の位置線、Output Statusの登録、Wave出力は発生しなかった。 |
| SSBird Study、埋め込み使用オン、No Default Audiopath | 両幅でToggle MIDIオン／オフとも先頭に留まり、開始ボタンを保持した。Output StatusはAll Notes Offのみ。48 kHz callbackにDLS出力はなかった。 |
| Standard Stereo & Reverb、埋め込み使用オン | 両幅でToggle MIDIオン／オフとも再生。停止ボタン、位置線の進行、PChannel 11の黄色表示を確認した。各回ともDLSは102,930フレーム、自然終了は3.600秒で、位置線とOffsetが先頭へ戻った。 |
| 900 ptで埋め込み使用をオフ | 同じ曲とPChannel 11を再生し、callback出力ピークは埋め込み使用時の約0.00976から約0.02039へ変わった。Undoと別起動でチェックがオンに戻ることを確認した。 |

再生条件、位置線、Output Statusは現行実装で一致し、コード変更なしで受入。Macは再生開始前に既定AudioPathの有無を判定し、開始できる場合に埋め込み設定を反映する。プロパティのチェック文言と位置は原版に沿い、Macの浮動ウィンドウにはTrackタブとInitial Tempoがある。素材5ファイルのSHA-256は一致。Release CTest 145件成功。原版素材との音の一致、物理MIDI、実音の録音・聴取は未検証。[Segment1の停止](../../local/evidence/ui-fidelity/UIF-04-73/main-segment-blocked.jpg) · [既定なしのMIDIオフ](../../local/evidence/ui-fidelity/UIF-04-73/no-off-detail.png) · [MIDIオフのPChannel 11](../../local/evidence/ui-fidelity/UIF-04-73/stereo-off-detail.png) · [900 ptのMIDIオン](../../local/evidence/ui-fidelity/UIF-04-73/narrow-stereo-on.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-73/verification.json) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-73/ax.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-73/ctest-release.log)
