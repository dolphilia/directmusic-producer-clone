# UIF-04-44 MIDI収録のリードイン

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-53-select-leadin.jpg`（314×98 px） | **Set MIDI Export Start Time** の上段 **Save lead-in measure** にポインターがあり、下段 **Start at bar 1** は未選択。右にOKとCancel。 |
| O・`out-57-leadin-finished.jpg`（1280×752 px） | SSBirdの自然終了後、MIDIの名前欄が空で、収録アイコンが灰色。Primaryは緑の開始表示。位置線は先頭に戻り、Elapsed 3.609秒、Offset 0。 |

O。原版の実機記録では、100 BPM・1/4のSSBirdに **Save lead-in measure** を使うと、SMFのtick 0に4/4、tick 3072に本編の1/4と100 BPM、tick 3071にProgram Change、tick 3456に最初のNote Onがあった。**Start at bar 1** では先頭Note Onはtick 384。原版の2回は異なるVariationを収録しており、元のSMFはこのcheckoutにない。D。同梱Helpの調査記録は「現在のTransport対象の拍子で空小節を1つ挿入」と説明する。このケースでは条件が明らかな1/4の実測を優先した。[原版2枚](../../local/evidence/ui-fidelity/UIF-04-44/originals.jpg) · [原版のSMF実測](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#midi-ファイルの照合) · [同梱Helpの調査](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#wavemidi-export-toolbar)

L。macOS 15.6.1のReleaseで、UIF-04-43と同じ100 BPM・1/4・6小節、PChannel 11の固定Sequenceを使用。変更前の収録では先頭に1/4の768 tickを置き、テンポもtick 0にあった。収録処理を変更し、Save lead-in measureの場合に4/4・3072 tickを先頭へ追加し、本編のテンポと拍子をtick 3072に置く。収録開始時の音色初期化はバンクとProgram Changeを含めて本編の1 tick前に置き、音符が本編の第1 tickにある場合も音色設定が先行する。Start at bar 1のSMFはUIF-04-43の出力とバイト一致した。[収録処理](../../apps/desktop/src/playback/MidiPerformanceCapture.cpp) · [回帰試験](../../tests/midi_file_tests.cpp)

Retina 2×の1280×828 ptで、Save lead-in measureを選択してOK、再表示で選択を確認した。保存した設定を別プロセスに引き継ぎ、900×828 ptでも選択が復元された。下段への変更をCancelで取り消し、Shift+F10で再表示してEnterで確定した。設定ダイアログは前ケースの共通ラジオとボタンを使用。Macの幅は312 ptで原版314 pxに近く、macOSのタイトルバー、文字、下側の余白に差がある。両幅とも待機中は出力ファイルが存在せず、3.600秒の自然終了で保存され、MIDI欄は空、アイコンは灰色、位置線は先頭に戻った。SMFの空小節は演奏時間を延ばさないことを48 kHzのCore Audioで確認した。[通常幅の選択](../../local/evidence/ui-fidelity/UIF-04-44/main-selected.jpg) · [画面の状態遷移](../../local/evidence/ui-fidelity/UIF-04-44/macos-states.jpg) · [選択と復元の記録](../../local/evidence/ui-fidelity/UIF-04-44/ax.json)

| 同一素材のSMF | 先頭の拍子 | 本編の拍子・テンポ | 先頭Note On | 終端 |
| --- | --- | --- | ---: | ---: |
| Start at bar 1 | 1/4、tick 0 | 1/4・100 BPM、tick 0 | 384 | 4608 |
| Save lead-in measure、修正前 | 1/4、tick 0 | 1/4・100 BPM、tick 0 | 1152 | 5376 |
| Save lead-in measure、修正後 | 4/4、tick 0 | 1/4・100 BPM、tick 3072 | 3456 | 7680 |

SMFを独立に読み取り、リードインあり／なしの全6音のNote On／Offが3072 tick差で一致することを確認した。修正後の両幅はバイト一致。GUIの合成素材にはBandのProgram Changeがなく、同じtickのNote On、バンクとProgram Changeの順序はオフライン回帰で確認した。ProjectとSegmentのハッシュは前回と一致し、Release CTest 145件成功。原版で他の拍子でも4/4を置くかは未観測で、現行Macは実測に合わせた4/4を共通に適用する。原版にあった本編の拍子メタの重複はMacでは1件。実音の録音・聴取は未実施。[独立検査の結果](../../local/evidence/ui-fidelity/UIF-04-44/verification.json) · [リードインありのSMF](../../local/evidence/ui-fidelity/UIF-04-44/outputs/main.mid) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-44/ctest-release.log)

UIF-04-44を修正して受入。次はWave収録先の保存パネルと、演奏の自然終了をまたぐ収録表示、手動停止後の出力欄を照合する。
