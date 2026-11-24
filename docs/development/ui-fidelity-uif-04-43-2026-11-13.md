# UIF-04-43 MIDIの開始設定と第1小節からの収録

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-44-midi-start-options.jpg` | 右クリックで **Set MIDI Export Start Time**。左に **Save lead-in measure**、**Start at bar 1** の順。後者が選択済みで、右に **OK**、**Cancel**。 |
| O・`out-46-midi-armed.jpg` | Primaryは停止中。Elapsed／Offsetは0、MIDIの出力名と赤い押下状態のアイコンが見える。本文で出力ファイルが存在しなかったと記録されている。 |
| O・`out-47-midi-bar1-playing.jpg` | Primaryは赤い停止表示で、位置線が進んだ。MIDIの出力名と赤い押下状態のアイコンを保持。Elapsed 0.433秒、Offset 0.432秒。 |
| O・`out-48-midi-bar1-finished.jpg` | 自然終了でPrimaryが緑の開始表示へ戻り、MIDI欄は空でアイコンは灰色。位置線は先頭、Elapsed 3.608秒、Offset 0。 |

原版の本体画像は1280×752 px、設定ダイアログは314×98 px。原版の実機記録によると、SSBirdの最初のSMFはFormat 1、768 PPQ。テンポ100 BPMと拍子1/4はtick 0、先頭Note Onはtick 384、MIDIチャンネル11、音高72、Velocity 86。リンク先の原版SMFは今回のcheckoutにないため、これらの原版値は調査本文に基づく。[原版実機記録とSMF調査](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#midi-の出力先待機収録) · [原版4枚](../../local/evidence/ui-fidelity/UIF-04-43/originals.jpg) · [原版の設定](../../local/evidence/ui-fidelity/UIF-04-43/original-options.png)

L。macOS 15.6.1、Retina 2×のReleaseを1280×828 ptと900×828 ptの別プロセスで操作した。合成素材は100 BPM、1/4、6小節の `Fixed Sequence`。PChannel 11で第1小節のtick 384から始まる固定6音を使用した。原版と同じ拍子、テンポ、長さと先頭発音条件で比較でき、PatternのVariationに左右されずに次のケースでも再演奏できる。原版のStyle、Band、Chordの内容はこの素材に含まれない。[合成素材の生成元](../../local/evidence/ui-fidelity/UIF-04-43/fixture.cpp) · [素材のSHA-256](../../local/evidence/ui-fidelity/UIF-04-43/project.sha256)

Macのポップアップを、原版と同じタイトル・項目順のモーダルダイアログに変更した。共通のラジオとボタンを使い、幅312 ptの左列にラジオ、右列に88 pt幅のOKとCancelを配置。macOSのタイトルバー、文字と外枠に差が残る。両幅で初回はStart at bar 1が選択され、通常幅でOKの初期フォーカス、Tabと矢印での選択、Escでの取消し、Shift+F10での再表示、Enterでの確定を確認した。900 ptでは上のラジオへ切り替えてCancelをクリックし、再表示でStart at bar 1に戻ることを確認した。確定値は既存の設定キーに保存する。[Macの設定](../../local/evidence/ui-fidelity/UIF-04-43/main-options.jpg) · [矢印操作の記録](../../local/evidence/ui-fidelity/UIF-04-43/main-keys.jpg) · [アクセシビリティの状態](../../local/evidence/ui-fidelity/UIF-04-43/ax.json)

両幅で、MIDI待機中はPrimaryが停止し、出力先は表示されたままでファイルは存在しなかった。Play From StartでPrimaryの停止表示と赤い位置線、収録中のMIDI表示を確認。48 kHzのCore Audioで位置が進み、3.600秒の自然終了後にSMFを確定した。修正前は終了後も出力先が残った。修正後は新しいPrimary再生の自然終了と保存成功を確認して出力先を解除し、赤い位置線は先頭、MIDI欄は空、アイコンは灰色で無効に戻った。Status BarにはMac側の収録状況と保存済みファイル名を表示する。原版との差として、Macには収録中の `Discard MIDI Take` があり、待機中にも無効状態で表示される。別試行では待機取消しと収録ボタンによる手動確定で、既存どおり指定済みの出力先を保持した。[変更前とMacの状態遷移](../../local/evidence/ui-fidelity/UIF-04-43/macos-states.jpg) · [900 ptの自然終了](../../local/evidence/ui-fidelity/UIF-04-43/narrow-finished.jpg) · [収録と出力先の観測](../../local/evidence/ui-fidelity/UIF-04-43/verification.json)

独立読取でFormat 1・768 PPQ、テンポと1/4の拍子がtick 0、チャンネル11の最初のNote Onがtick 384、音高72・Velocity 86であることを確認。固定6音のNote On／Offと終端tick 4608も照合した。合成素材のSMFは2トラックで、原版SSBirdの調査記録は11トラック。変更前と変更後の両幅でSMFはバイト一致し、ProjectとSegmentのSHA-256も操作前後で一致した。Release CTestは145件成功。実音の録音・聴取と物理MIDIはこの照合に含めていない。[SMF](../../local/evidence/ui-fidelity/UIF-04-43/outputs/main.mid) · [SMFと画面状態の独立検査](../../local/evidence/ui-fidelity/UIF-04-43/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-43/ctest-release.log)

UIF-04-43を修正して受入。次は同じSequenceでSave lead-in measureの確定、再表示と再演奏、およびSMF先頭の空小節を照合する。
