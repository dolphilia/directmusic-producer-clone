# UIF-04-74 Tempo ModifierとAlternate Tempoの通常操作

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `opt-141-bird-normal-ended.jpg` | x100%で自然終了。Elapsed 3.610秒、Offset 0、位置線は先頭。 |
| `opt-149-tempo-modifier-dialog.jpg` | 右クリックでAlternate Tempoを開く。328×96 px。左からラベル、100の入力欄、上下スピン、%を並べ、右にOKとCancelを縦に配置。 |
| `opt-150-alternate-tempo-50.jpg` | 確定前の数値欄は50。 |
| `opt-153-tempo-after-ok-check.jpg` | 有効なx50%で再生。Current TempoとTempo行は100.00。Elapsed 4.045秒、Offset 2.021秒。 |
| `opt-154-tempo-after-ok-end.jpg` | x50%有効で自然終了。Elapsed 7.206秒、Offset 0。 |
| `opt-157-unmodified-end.jpg` | 左クリックで無効にした後もx50%を表示。Elapsed 3.607秒、Offset 0。 |

[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#tempo-modifier-と試聴速度) · [原版6枚](../../local/evidence/ui-fidelity/UIF-04-74/original.jpg)

変更前のMac版は編集可能な倍率コンボで、x50%相当の再生中はCurrent Tempoが50.00だった。変更後は倍率を表示するボタンに右クリックの設定、左クリックの有効切替、フォーカス中のShift+F10とSpaceを接続した。Current Tempoには再生プランの倍率適用前のBPMを表示し、callbackの診断は実効BPMを保持する。倍率変更でプランの構築に失敗した場合は従来の倍率と再生を維持する。[変更前の50％再生](../../local/evidence/ui-fidelity/UIF-04-74/before-50-playing.jpg) · [Transportの実装](../../apps/desktop/src/Main.cpp) · [ダイアログの実装](../../apps/desktop/src/appearance/TransportOptions.cpp)

## Macでの照合

L。macOS 15.6.1、Retina 2×、Releaseの1280×828 ptと900×828 pt。素材は前ケースで生成したSSBird Study。1/4・100 BPM・6小節で、PChannel 11のDLSと埋め込みステレオAudioPathを使う。原版のPCMとChord行を含まない比較用素材。[素材の生成元](../../local/evidence/ui-fidelity/UIF-04-73/fixture.cpp)

| 操作 | 確認結果 |
| --- | --- |
| 右クリック、数値、スピン、確定 | 両幅で100が選択された状態で開く。1280 ptで49から上スピンを押し、50をOKで確定。900 ptで50を入力し、Enterで確定。 |
| Cancel／Escと再有効化 | 80への変更をCancel、75への変更をEscで破棄。無効中のShift+F10で50を表示し、51から下スピンで50へ戻せた。Escで閉じ、Spaceでx50%を再有効化。 |
| x100% → x50%有効 → x50%無効 | 両幅で自然終了まで3.600秒 → 7.200秒 → 3.600秒。自然終了で開始ボタン、位置線、Offsetは先頭に復帰した。48 kHz callbackのDLS発音は各回102,930 → 204,180 → 102,930フレームで、PChannel 11のレベルを確認。 |
| x50%で再生中 | 1280 ptの画面でElapsed 4.181秒、Offset 2.091秒。900 ptで4.107秒と2.053秒。Current TempoとTempo行は両幅で100.00、callbackの実効値は50 BPM。 |
| 既存のCurrent Tempo入力 | 900 ptで200を入力してEnter。x200%が有効となり、Current Tempoの表示は100.00に戻った。callbackは200 BPMで自然終了1.800秒。 |

[1280 ptの50％再生](../../local/evidence/ui-fidelity/UIF-04-74/main-50-playing.jpg) · [900 ptの50％再生](../../local/evidence/ui-fidelity/UIF-04-74/narrow-50-playing.jpg) · [無効時の自然終了](../../local/evidence/ui-fidelity/UIF-04-74/main-off-ended.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-74/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-74/verification.json)

通常操作を修正して受入。最終版のダイアログは326×99 pt（652×198 px）で、Mac標準のタイトルバーを使う。最終版でダイアログ全体と取消しを再確認した。既存のCurrent Tempo入力で作成した倍率も再編集できるよう、MacのAlternate Tempoは小数を受け付ける。素材5ファイルのSHA-256は一致。Release CTest 145件とcore ASan／UBSan 144件成功。音響録音・聴取と原版PCMの照合は未実施。倍率の入力範囲はこのケースでは25〜400％。0％／10001％の丸めと100％・有効への復元をUIF-04-75へ、別起動とTempo Trackのない素材を後続へ引き継ぐ。[最終版のAlternate Tempo](../../local/evidence/ui-fidelity/UIF-04-74/compact-dialog-50.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-74/ctest-release.log) · [core ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-74/ctest-asan.log)
