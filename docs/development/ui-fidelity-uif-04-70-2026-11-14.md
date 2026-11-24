# UIF-04-70 Echo MIDI InとAdvancedの8行

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `opt-75-echo-next-range.jpg`（566×350 px） | Echo MIDI Input DeviceはNone。Echo MIDI Inをチェックでき、右の上スピンで17–32を表示。左下にAdvanced。 |
| `opt-76-echo-advanced.jpg`（406×269 px） | Echo MIDI Inputの独立ダイアログに機器コンボと範囲スピンが8組。第1行は親からNone／17–32を引き継ぎ、第2〜8行はNone／1–16。左下にOK、右下にCancel。 |
| `opt-77-advanced-device-list.jpg`（228×14 px） | 第1行の候補は青く選択されたNoneのみ。 |
| `opt-79-advanced-range-preview.jpg`（406×269 px） | 第2行も17–32へ変更し、欄の文字列を選択した状態。 |

原版の試行は親と子をCancelで閉じた。機器信号と確定した経路の挙動はMac側で検証した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#echo-midi-input) · [原版4枚](../../local/evidence/ui-fidelity/UIF-04-70/original.jpg)

Mac版は既存のクラシックコンボ、チェック、スピンを使い、Echo MIDI In、Output PChannelsとAdvancedを追加した。Advancedは404×272 pt。タイトルバーと余白にmacOSの差があり、親には既存のInput Monitoring、MIDI Output、Output Portを置いた。スピンと上下キーは16 PChannelずつ範囲を動かす。子のOKで第1行を親に反映し、8行を編集中の値として保持する。親のOKで機器と経路を適用して保存する。[親画面](../../local/evidence/ui-fidelity/UIF-04-70/main-parent-draft.jpg) · [Advancedの8行](../../local/evidence/ui-fidelity/UIF-04-70/main-child-open.jpg) · [設定画面の実装](../../apps/desktop/src/appearance/TransportOptions.cpp)

仮想入力のチャンネル1〜16を行ごとの範囲へ写像する。複数行で同じ機器を使う場合は1つの受信を共有し、同じPChannelへの重複送出を避ける。MIDI Inputで録音する場合は従来のInput Portを使う。以前の設定に範囲が保存されていない第1行はInput Portを引き継ぐ。Core MIDI Thruを使う場合、既存の出力機器が受け持つPortに一致する経路を外部へ送る。[機器とPChannelの割当](../../modules/engine/src/midi_devices.cpp)

| macOS 15.6.1のRelease | 結果 |
| --- | --- |
| 1280×828 pt、機器なし | NoneのままEcho MIDI Inをオンにし、17–32へ進めた。Advanced第1行のNone／17–32と第2〜8行のNone／1–16を確認した。第1行のリストはNoneのみ。Escでリストを閉じ、第2行を17–32へ変更した。子Cancelで第2行だけ元に戻り、親CancelでEchoオフと1–16へ戻った。 |
| 900×828 pt、入力2本 | 第1行を17–32、第2行を33–48に設定。上キーで増加、Returnで子のOK、親のOKで確定した。その後に子のOKまで進めた別の変更も、親のCancelで破棄できた。 |
| 信号と別起動 | 両入力からチャンネル1／16を送信。Output Statusと48 kHzのCore Audio callbackで、第1行はPChannel 17／32、第2行は33／48の発音を確認した。別起動で8行を読み戻し、PChannel 17と48を再確認した。最終ビルドでPChannel 17の発音中に仮想入力を取り外すと消音し、第2行は引き続き発音した。第1行を再接続すると発音が復帰した。 |

原版4枚の配置と操作を照合し、修正して受入。素材2本のSHA-256は一致。Release CTest 145件、core ASan／UBSan 144件、Core MIDI probe 22段階が成功した。物理MIDI、実音の録音・聴取、原版で機器を接続した場合の経路は未検証。[第2行の変更](../../local/evidence/ui-fidelity/UIF-04-70/main-child-preview.jpg) · [900 ptの出力一覧](../../local/evidence/ui-fidelity/UIF-04-70/narrow-routed.jpg) · [別起動の設定](../../local/evidence/ui-fidelity/UIF-04-70/reopen-routes.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-70/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-70/verification.json) · [切断と再接続](../../local/evidence/ui-fidelity/UIF-04-70/disconnect-verification.json)
