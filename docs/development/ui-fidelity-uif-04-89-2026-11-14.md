# UIF-04-89 Projectを閉じて終了した後の空の画面とx100%

## 原版の観測

O。DirectMusic Producer 5.3.0.900の撮影4枚を目視した。青い光と黒い矢印は操作ツールの表示。原版の作業コピー28ファイルでは `FarmGameProject.pro` だけハッシュが変わった。[操作と保存の原版記録](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-restart.md#project-を閉じてから終了)

| 撮影 | 観測 |
| --- | --- |
| [waverestart-50-alt-restored.jpg](../../legacy/windows/docs/analysis/original-gui/figures/waverestart-50-alt-restored.jpg) | Segment1の子窓と3件のSfxAlarmを表示したまま、Tempo Modifierはx100%。 |
| [waverestart-53-project-closed.jpg](../../legacy/windows/docs/analysis/original-gui/figures/waverestart-53-project-closed.jpg) | Close Project後に子窓が消え、Treeと灰色の作業領域が空。Current Tempoは空欄。Primary欄にはSfxCowが表示され、再生・録音のアイコンには色が残る。この時点でそれらを押した記録はない。 |
| [waverestart-55-clean-start.jpg](../../legacy/windows/docs/analysis/original-gui/figures/waverestart-55-clean-start.jpg) | 通常終了後の起動直後。Treeと作業領域は空。Primaryは空欄で再生・録音アイコンは灰色。Current Tempoは灰色の120で倍率はx100%。 |
| [waverestart-56-final-view.jpg](../../legacy/windows/docs/analysis/original-gui/figures/waverestart-56-final-view.jpg) | ViewのチェックはProject Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目。 |

## macOS Release版の照合

L。macOS 15.6.1、Retina 2×。合成したFarmGame Studyのコピーを試験専用設定で開き、1280×828 ptでSegment1を表示した。x150%有効のTempo Modifierを右クリックし、Alternate Tempoを100に変更してOKで確定。x100%有効を確認した後、FileのClose Project FarmGame Studyを実行した。Treeと作業領域は空になり、PrimaryとCurrent Tempoは空欄、再生・録音は無効になった。Viewのチェックは標準4項目。Command-Qで正常終了し、試験設定からProjectの再表示に使う `last-project` が消え、倍率1.0・有効が保存されたことを確認した。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-89/fixture.cpp) · [倍率確定後](../../local/evidence/ui-fidelity/UIF-04-89/main-alt-restored.jpg) · [Project閉鎖直後](../../local/evidence/ui-fidelity/UIF-04-89/main-closed.jpg) · [終了時の設定](../../local/evidence/ui-fidelity/UIF-04-89/after-close.settings)

同じ設定ファイルを別プロセスで読み込み、Projectを手動で開く前に1280 ptで撮影した。その後900 ptに縮め、両幅で空のTreeと作業領域、灰色の120、x100%有効、標準Viewの4項目を確認した。作業領域上端は84 pt。両プロセスは終了コード0。診断で閉鎖後のCurrent Tempoは空文字、再起動後は `120`、Primaryなし、再生と録音なしを確認した。[別起動直後](../../local/evidence/ui-fidelity/UIF-04-89/restart-empty.jpg) · [1280 ptのView](../../local/evidence/ui-fidelity/UIF-04-89/restart-view.jpg) · [900 ptの画面](../../local/evidence/ui-fidelity/UIF-04-89/restart-narrow.jpg) · [900 ptのView](../../local/evidence/ui-fidelity/UIF-04-89/restart-narrow-view.jpg) · [操作の記録](../../local/evidence/ui-fidelity/UIF-04-89/ax.json)

閉鎖後の空の作業領域、別起動での空の状態と倍率・標準Viewの復元を現行実装で受入。閉鎖直後に原版のPrimary欄に残るSfxCowとアイコンの状態は差として記録し、閉鎖後に再生・録音できたかは未確認。Macの起動直後のPrimary欄には灰色の `No primary` があり、Status Barには `No primary` とElapsed・Offsetの0を表示する。原版のStatus BarはHelp案内を表示する。Macの空の状態でもWindowメニュー、ViewのTransport項目、Transport行のBeat・Bar・Panicが表示される。再生、録音、実音の聴取はこのケースでは実施していない。

原版画像4枚、比較用の6ファイル、Release実行ファイルのSHA-256が各採取時の記録と一致。Release CTest 145件成功。今回でこの原版調査文書の掲載画像36枚すべてを目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-04-89/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-89/ctest-release.log) · [資料台帳](../plans/macos-original-gui-source-register.md)
