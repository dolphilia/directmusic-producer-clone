# UIF-04-42 MIDI収録先の指定と取消し

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-37-show-export.jpg` | Secondaryを隠し、Transport Controls直下にWave、MIDIの順で表示。各組は空のファイル名欄、三点ボタン、灰色の収録アイコン。 |
| O・`out-39-midi-browse.jpg` | MIDI側の三点ボタンから **Export to MIDI: Set Filename** が開く。ファイル名は空欄で、種類は **MIDI Files (*.mid)**。 |
| O・`out-40-midi-name-cancel.jpg` | SSBirdの停止中に取消し。両欄とも空、MIDIの収録アイコンは灰色。Status Barに出力先を指定する案内。 |
| O・`out-43-midi-filename-set.jpg` | `out-SSBird-bar1.mid`を確定すると、右側にファイル名が出てMIDIの収録アイコンが赤くなる。Waveは空欄のまま。 |

原版の本体画像は1280×752 px、保存ダイアログは501×306 px。MacはmacOS 15.6.1、Retina 2×のReleaseで、別プロセスの1280×828 ptと900×828 ptを使用。Secondaryを隠し、UIF-04-41の合成ProjectでHostの子窓を最大化して停止位置0から比較した。原版とMacで曲と表示トラックは異なる。[原版実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#midi-の出力先待機収録) · [原版4枚](../../local/evidence/ui-fidelity/UIF-04-42/originals.jpg) · [原版の操作部拡大](../../local/evidence/ui-fidelity/UIF-04-42/original-controls.png)

L。修正前も取消しと確定は機能していたが、幅132 ptのファイル名欄と文字付きの開始ボタンが並び、全幅は584 ptだった。原版の右端は左端から約329 px。ファイル名欄を102 ptの凹枠にし、三点ボタンとWave／MIDIの灰色・赤色のアイコンを既存のツールバーボタンで描画した。修正後の全幅は326 pt。空欄画面のファイル名欄の左端は、原版のx=6／168 pxに対しMacのx=4／168 pt。アイコン中心はおよそ原版x=148／310 px、Mac x=148／312 pt。原版の右罫線とMacの幅に3論理単位の差があり、ファイル名の書体も異なる。収録中・MIDI待機中のアイコンは押下状態で表示し、操作名と状態はアクセシビリティにも残した。MIDIの三点ボタンには原版のStatus Barの案内を付けた。[Macの変更前後と狭幅](../../local/evidence/ui-fidelity/UIF-04-42/macos-controls.jpg) · [収録欄と保存パネルの実装](../../apps/desktop/src/Main.cpp) · [アイコン描画](../../apps/desktop/src/appearance/ProducerLook.cpp)

両幅でViewから表示し、両方の収録ボタンが無効であることを確認。MIDIの保存パネルは原版と同じタイトルで開き、初回は名前欄が空でフォーカスを持ち、Saveは無効。通常幅で名前を入力してCancel、900 ptで名前を入力してEscを押すと、両方の空欄と無効状態を保持した。通常幅で `out-SSBird-bar1.mid`、900 ptで `narrow.midi` を確定すると、名前と赤い有効なMIDIアイコンが出て、Waveは灰色のままだった。通常幅で再度パネルを開くと指定済みの名前が入り、名前を変えてEscを押しても前の指定を保持した。指定だけでは出力ファイルを作らず、合成Projectと参照ファイルのSHA-256は操作前後で一致した。[パネルと拡張子フィルター](../../local/evidence/ui-fidelity/UIF-04-42/midi-panel-details.jpg) · [GUIの状態記録](../../local/evidence/ui-fidelity/UIF-04-42/ax.json)

保存パネルは計画書のプラットフォーム方針に従いmacOS標準を使用した。Windowsの種類コンボはなく、JUCEの保存フィルターに既存の `.mid` と `.midi` を指定する。テスト用の `.txt` はパネルの一覧に灰色で表示された。元から対応している `.midi` の指定を900 ptでも確認した。

回帰試験では待機を取り消して再待機できることを確認した。別起動で既存の `Six Eight` を収録し、Core Audioで停止中の待機から演奏中の収録に移り、7.500秒の自然終了で確定した。出力SMFは以前の `Bar One.mid` とバイト一致し、独立読取で先頭Note Onはtick 0、終端はtick 6144。Release CTestは145件成功した。Wave側は今回、配置・表示・初期の無効状態を確認した。Waveの出力操作は後続で扱う。[MIDI自然終了の画面](../../local/evidence/ui-fidelity/UIF-04-42/natural-finished.jpg) · [SMFの検証結果](../../local/evidence/ui-fidelity/UIF-04-42/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-42/ctest-release.log)

UIF-04-42を修正して受入。次はMIDIの開始設定、待機、演奏中、自然終了時を照合する。Macは自然終了後も出力先を保持するため、原版の空欄と灰色への復帰は次のケースで扱う。
