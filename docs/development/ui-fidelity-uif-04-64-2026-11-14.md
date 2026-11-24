# UIF-04-64 Transport Optionsの配置・浮動・再ドッキング

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `opt-05-options-shown.jpg` | Transport Controlsの直下に約30 pxの段。Standard Stereo & Reverbの右にメトロノーム、Play Cursor、Toggle MIDI、MIDI/Performance Optionsが横並び。 |
| `opt-145-transport-options-floated.jpg` | 右端ボタン外側の余白から浮動。256×60 pxの枠にタイトル、閉じるボタン、同じ5つの操作部。 |
| `opt-146-transport-options-redock.jpg` | タイトルのダブルクリックで元の段へ戻る。SSBirdは停止中でElapsed 3.610秒、Offset 0。 |

[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#transport-options-の配置と移動) · [原版の初期配置](../../legacy/windows/docs/analysis/original-gui/figures/opt-05-options-shown.jpg) · [原版の浮動枠](../../legacy/windows/docs/analysis/original-gui/figures/opt-145-transport-options-floated.jpg) · [原版の再ドッキング](../../legacy/windows/docs/analysis/original-gui/figures/opt-146-transport-options-redock.jpg)

L。macOS 15.6.1、Retina 2×、Releaseの1280×828 ptと900×828 ptを使用。UIF-04-63の合成Projectを複製し、100 BPM・1/4・6小節のBirdで照合した。変更前のTransport Optionsは幅696 ptの段にテキスト付きの操作部が並び、右端をドラッグしても浮動しなかった。左に148 ptのAudioPath、右に4つのアイコンを置き、256×30 ptの段に収めた。Wave VariationはView → Transport → Wave Variationへ移し、Autoと1〜32を既存の選択処理につないだ。旧Windows再構築の実装を製品コードへ取り込まず、アイコンは原版画像を参照して既存の描画に追加した。[合成素材の生成元](../../local/evidence/ui-fidelity/UIF-04-60/fixture.cpp) · [変更前のドラッグ後](../../local/evidence/ui-fidelity/UIF-04-64/before-drag.jpg) · [原版とMacの比較](../../local/evidence/ui-fidelity/UIF-04-64/comparison.png)

両幅で、標準4項目からViewで表示すると既定のStandard Stereo & Reverbを確認できた。右端の余白から同じ操作部を256×60 pt（512×120 px）の共通浮動枠に移し、タイトルのダブルクリックで元の段へ戻した。表示・浮動・再ドッキングで作業領域の上端は84→114→84→114 pt。全操作を通してBirdの停止tick 4608、Elapsed 3.600秒、表示上のOffset 0を保持した。900 ptでは、閉じるボタンとViewでの同じ位置への再表示、およびEscapeでの復帰も確認した。[通常幅の浮動枠](../../local/evidence/ui-fidelity/UIF-04-64/main-floated.jpg) · [900 ptの再ドッキング](../../local/evidence/ui-fidelity/UIF-04-64/narrow-redocked.jpg)

1280 ptでは浮動中にStandard Monoを選んでから、Tabでメトロノーム、Play Cursor、MIDI/Performance Optionsへ順に移動した。Spaceでメトロノームをオン、Play Cursorをオフにし、EnterでMIDI/Performance Optionsを開いた。右クリックで開くMetronome Optionsと合わせ、Cancel後も設定を保持し、同じ値で再ドッキングした。Wave Variationの3とAutoを選び、チェックの移動を確認した。別プロセスでドッキング表示とStandard Mono、メトロノーム、Play Cursorの設定が戻り、Birdを48 kHzのCore Audio callbackで再演奏した。自然終了は3.600秒で、DLS出力は53,280 frames。[浮動中の変更値](../../local/evidence/ui-fidelity/UIF-04-64/main-floated-changed.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-64/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-64/verification.txt)

I。Escapeは共通浮動枠の再ドッキング操作とし、浮動位置は同じ起動中に保持する。原版のToggle MIDIに対応するMac版MIDI Monitorは、入力未接続時に無効表示となる。アイコンの色と枠、文字の太さとフォーカス表示に差が残る。PRO、SGP 2本、DLPは照合前後で全バイト一致。Release CTest 145件成功。実音の録音・聴取と物理MIDIは今回未検証。配置、浮動、操作と状態保持、再ドッキングを修正して受入。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-64/ctest-release.log)
