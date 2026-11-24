# GUI-04C Output StatusのメーターとMute／Solo

2026-11-12（日本時間）。原版の全表示（O）でTransport OptionsとSecondaryの間にある段を追加した。同梱Help（D）のボタン内の黄色メーター、単クリックのMute、ダブルクリックのSolo、右クリックの改名を採った。Macではドッキング表示で、横幅を超える場合は横にスクロールできる。[停止時の原版画面](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [演奏中のHelp図](../../legacy/windows/docs/analysis/original-gui/figures/ui13-transport-help-output.gif) · [UI13の記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#synth-status-と表示の切替)

## Macでの挙動

- 演奏した順にPChannelのボタンを増やす。停止やView切替の後もボタンとMute／Soloをアプリのセッション内で保持する。名前はOutput Status用のMac設定に保存し、別起動で同じPChannelが鳴ると復元する。空欄を確定すると番号表示に戻る。Soloを解除すると個々の手動Muteが復帰する。
- メーターはBandの音量・パンが反映されたAudioPath入力前のPCMを測る。同一レンダラー内の同じPChannelは足し、複数レンダラーの値は期間内の最大を表示する。PCMを持たないMIDI出力にも演奏したチャンネルのボタンが出る。固定長の計測表はCore MIDI／SMFで使う4,096番号と、それを超える番号4,096件を保持する。Soloは表に登録できなかった番号にも作用する。
- Mute／SoloはPrimary、Secondary、試聴の出力を制御する。保持中のノートを止め、解除後は次のNote Onから発音する。Waveは演奏位置を進めながら消音する。AudioPathの既存の残響は自然に減衰する。Core MIDIへ対象のNote Offを送り、SMF収録では同じPChannelを持つ各発音元の保持音を閉じる。入力録音と文書のMute／Remapの保存値は従来の経路を通る。[計測と制御](../../modules/engine/src/output_status.cpp) · [出力経路](../../modules/engine/src/renderer.cpp) · [Core MIDI](../../modules/engine/src/midi_devices.cpp) · [演奏のMIDI収録](../../apps/desktop/src/playback/MidiPerformanceCapture.cpp)

## Mac Releaseの照合

Synth Statusと同じ4,800 samplesのDLS素材を使い、PChannel 5のC5を左、PChannel 10のG5を右へ割り当てた。第2音は3秒後。以降は12秒ごとに再発音する。48 kHzのCore Audio callbackで演奏をWAVに記録し、同じ演奏のSMFと別プロセスの仮想Core MIDI受信ログを採った。

| 操作 | 照合結果 |
| --- | --- |
| 停止から再生 | 空表示からPChannel 5のみ、次に5・10の2ボタンとメーターを確認。停止後も2ボタンが残った |
| 5を単クリックしてMute | 演奏開始から577,024 framesで左だけが無音になった。SMFの5のNote Offは18,465 ticks。右は発音を続け、Viewで隠して再表示しても5のMuteが残った |
| 5をダブルクリックしてSolo | 演奏開始から385,536 framesで右だけが無音になった。SMFの10のNote Offは12,337 ticks。左は次の小節へ進んだ。解除後の右は次のNote Onがある1,152,000 framesで戻った |
| 5の改名と別起動 | 右クリックで5を対象にし、入力を取り消してから `Left Lead` を確定した。10は番号表示のまま。別プロセスでView設定を復元し、再演奏で5だけに名前が表示された |

MuteのWAVは4,215,808 frames、SoloのWAVは1,427,456 frames。WAVとSMFの消音位置はSMFの1 tick以内で一致し、仮想Core MIDIのNote Offは対応する演奏開始からの時刻を20 ms以内で照合した。Project、Segment、DLSのSHA-256は一致した。`transport_mutes` は高いPChannel番号、手動Muteへの復帰、callbackでのメモリ確保・破棄なしを確認。`midi_performance_capture` は発音元をまたぐ解放とsustainを確認した。Debug／ReleaseのCTest各141件、core ASan／UBSan 140件成功。物理MIDI実機と音響録音・聴取は対応する工程に残る。[入力と検査](../../local/evidence/gui04c-output/) · [独立検査の結果](../../local/evidence/gui04c-output/verified.json) · [次の工程](../plans/original-gui-fidelity-plan.md#補助表示と試聴設定の受入)

## 終了と負荷の回帰

最初の負荷計測は結果を書いた後の終了で `SIGSEGV` になった。`MenuBarModel` が `ApplicationCommandManager` の破棄後に購読を解除していたため、Mainの破棄中に先に解除するようにした。Debug起動時の2件のJUCEアサーションも、Propertiesのボタン文字をUTF-8として渡して解消した。[終了時のスタック](../../local/evidence/gui04c-output/regression/shutdown-before.json) · [Debug再試験](../../local/evidence/gui04c-output/regression/debug-smoke-final.log)

再試験では既定のBluetooth出力で約20秒に対し101,632 framesだったため、負荷受入から外した。`--audio-device` で内蔵スピーカーを選んだReleaseでは、48 kHz／256 frames、8トラック・64 voicesで、19.98秒、958,976 frames、締切超過0、最大callback 0.737 ms、編集失敗0、終了コード0。Debugの起動・終了もコード0。仮想Core MIDIの回帰は入力と出力をそれぞれ1回切断・再接続し、残留鍵とqueue dropが0。最終の10分負荷はR7で行う。[Bluetooth出力での再試行](../../local/evidence/gui04c-output/regression/performance-after-20s.json) · [内蔵出力での負荷結果](../../local/evidence/gui04c-output/regression/performance-speakers-20s.json) · [仮想Core MIDIの回帰](../../local/evidence/gui04c-output/regression/core-midi.json)
