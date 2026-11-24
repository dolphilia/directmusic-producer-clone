# UIF-04-45 Wave収録先と自然終了後の手動停止

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-59-wave-browse.jpg`（501×306 px） | **Export to Wave: Set Filename**。名前欄は空で、ファイルの種類は **Wave Files (*.wav)**。 |
| O・`out-64-wave-source-ended.jpg`（1280×752 px） | SfxCowの演奏が自然終了し、Primaryは緑の開始表示。位置線は先頭、Elapsed 1.451秒、Offset 0。Waveは出力名と赤いアイコンを保持。 |
| O・`out-65-wave-stop.jpg`（1280×752 px） | Wave側のボタンを押した後、Wave欄は空でアイコンは灰色。演奏位置とElapsedはそのまま。 |

原版の調査本文では、SfxCowの埋め込みAudioPathを使ったこの試行でWAVが生成されず、警告も表示されなかった。FileOutputを追加して経路を変えた試行は後続にある。この3枚の範囲では、ファイルが生成されなかった理由は特定されていない。[原版実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#wave-の出力経路と警告) · [原版3枚](../../local/evidence/ui-fidelity/UIF-04-45/originals.jpg)

L。macOS 15.6.1のReleaseをRetina 2×の1280×828 ptと900×828 ptの別プロセスで操作した。SfxCowの代わりに、PChannel 12に44.1 kHz・16 bit・モノラルの短い合成Waveを置いた。素材は原版記録と同じ63,868フレームで、前後に無音を設け、発音部分に330 Hzの音を入れた。SegmentにはFileOutputを含まないステレオAudioPathを埋め込み、収録ソースは既定のAutomatic。Macはこの条件で出力ミックスを収録する。[素材の生成元](../../local/evidence/ui-fidelity/UIF-04-45/fixture.cpp) · [出力経路の実装](../../apps/desktop/src/Main.cpp)

変更前は保存パネルのタイトルが **WAV Capture Destination** で、初回から `Performance.wav` が入り、収録を手動で確定しても出力名と赤いアイコンが残った。タイトルと初回の空欄を原版に合わせ、WAVの保存成功時に名前・フルパス・開始ボタンの有効状態をリセットするよう変更した。macOS標準の保存パネルはファイル種別コンボを持たず、`*.wav` フィルターでテスト用の `.txt` は灰色に表示された。通常幅では入力してCancel、900 ptではEscで閉じ、どちらも出力欄が空で開始が無効のままと確認した。確定すると出力名が入り、開始ボタンが赤くなった。[保存パネルとフィルター](../../local/evidence/ui-fidelity/UIF-04-45/macos-panel.jpg) · [画面の状態記録](../../local/evidence/ui-fidelity/UIF-04-45/ax.json)

両幅で停止中にWave収録を開始し、Play From Startで約1.450秒の演奏を自然終了させた。その時点で名前と赤い収録アイコンを保持し、演奏位置は先頭へ戻った。Core Audioでは自然終了後にも収録フレームが増え、最終WAVは手動停止前には存在しなかった。Wave側の停止ボタンでWAVを確定すると、名前が消え、アイコンは灰色で無効に戻った。Macには収録中のCancel CaptureとStatus Barの収録時間・完了表示があり、外側の保存パネルも原版とは異なる。[変更前後と両幅の操作部](../../local/evidence/ui-fidelity/UIF-04-45/macos-toolbar.jpg) · [900 ptの自然終了](../../local/evidence/ui-fidelity/UIF-04-45/narrow-ended.jpg) · [900 ptの手動停止後](../../local/evidence/ui-fidelity/UIF-04-45/narrow-stopped.jpg)

出力WAVを独立に読み、48 kHz・16 bit・ステレオ、左右同一、前後の無音を確認した。通常幅で124,416フレーム、900 ptで130,048フレーム。開始・停止の操作間隔で全長は異なり、発音区間のPCMは変更前と変更後の両幅で一致した。44.1 kHzの元素材と位置・サンプルレートを合わせた相関は0.999999703。原版の試行ではWAVがなく、Macでは出力ミックスを保存できたため、ファイルの成否は原版との残差として記録する。Projectと素材はハッシュ一致。Release CTest 145件成功。実音の録音・聴取は未実施。[PCMとCore Audioの検査](../../local/evidence/ui-fidelity/UIF-04-45/verification.json) · [通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-45/outputs/main.wav) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-45/ctest-release.log)

UIF-04-45の操作と表示を修正して受入。次はAudioPath DesignerでのFileOutputの候補と挿入結果を照合する。
