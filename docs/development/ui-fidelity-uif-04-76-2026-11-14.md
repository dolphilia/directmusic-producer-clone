# UIF-04-76 Alternate Tempoの通常終了・別起動での復元

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `waverestart-20-alt-dialog.jpg` | Segment1を開いた状態で右クリックし、Alternate Tempoに100を表示。第三小節のWaveを選択中。 |
| `waverestart-22-alt-value.jpg` | 数値欄は150。確定前のツールバーはx100%。 |
| `waverestart-23-alt-150.jpg` | OKで閉じ、x150%。Current Tempoは空欄。 |
| `waverestart-35-second-start.jpg` | 通常終了後の別プロセス。Project Treeには折りたたまれたルート、中央に子窓なし、Current Tempoは灰色の120、倍率はx150%。 |
| `waverestart-38-second-selected.jpg` | Segment1を開き直し、第三小節のWaveを選択。Current Tempoは空欄、x150%とWave 00:04.250を表示。 |

原版本文では、再起動後に倍率を操作せず90 BPMのBGDawnを再生すると1.789秒で自然終了した。補正を無効にした状態での再起動は未観測。[原版の再起動記録](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-restart.md#x150の設定と初回再生) · [原版5枚](../../local/evidence/ui-fidelity/UIF-04-76/original.jpg)

変更前はx150%を確定してタイトルバーの閉じるボタンで終了しても、次のプロセスでx100%に戻った。アプリ設定に確定済み倍率と有効状態をまとめて保存し、Projectを読み込む前に適用する。既存の設定に倍率がない場合と範囲外の場合は100％・有効から開始する。Current TempoはPrimaryがないときに灰色の120、Tempo TrackのないSegmentを開いた停止時は空欄。Waveを1件選択した場合は、Status Barに譜面上の開始時刻を表示する。[変更前の再起動](../../local/evidence/ui-fidelity/UIF-04-76/before-reopened.jpg) · [設定の実装](../../apps/desktop/src/appearance/TransportOptions.cpp) · [Transportの実装](../../apps/desktop/src/Main.cpp)

## Macでの照合

L。macOS 15.6.1、Retina 2×、Releaseの1280×828 ptと900×828 pt。代替ProjectはTempo Trackのない4/4・3小節のSegment1と、Tempo Trackの先頭に90 BPMを置いた4/4・1小節の無音BGDawnを含む。Segment1には物理開始384／3456／6528 tickのWaveを配置した。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-76/fixture.cpp)

| 条件 | 確認結果 |
| --- | --- |
| 1280 ptで確定・取消しと終了 | 右クリックで100を読み、150をOKで確定。再度入力した175はCancelで破棄。Projectを開いたままタイトルバーから終了し、終了コード0と保存値factor 1.5・enabled 1を確認。 |
| 900 ptでEnter確定と終了 | 150をEnterで確定し、Projectを開いたまま終了。保存ファイルを同じ設定で使う別プロセスでx150%・有効を確認。 |
| 両幅での起動とWave選択 | 折りたたまれたProjectを復元し、子窓を開く前のCurrent Tempoは灰色の120。Segment1の第三小節のWaveを選ぶと、Current Tempoは空欄、x150%とWave 00:04.250を表示。Macの選択では編集カーソルは先頭に留まり、画面のOffsetは0だった。 |
| 両幅でBGDawnを再生 | 再起動後は倍率を触らず再生。Current TempoとTempo行は90.00、48 kHz callbackの実効テンポは135 BPM。位置線が進み、自然終了は85,333フレーム・1.778秒。画面のOffsetは終了後0。 |
| Macで無効状態の保持と範囲外設定 | x150%・無効で終了すると、次のプロセスもx150%・無効で、BGDawnは実効90 BPM、128,000フレーム・2.667秒で自然終了。範囲外の保存倍率を含む設定では100％・有効に戻り、Projectを復元できた。 |

再起動での倍率表示とTempo Trackのある文書への適用を修正して受入。無効状態の保持はMacでの設定動作として採用し、原版との照合は保留。Projectと素材4ファイルのSHA-256は一致。Release CTest 145件成功。BGDawnは無音で、callbackで再生時間とテンポを照合した。Tempo Trackのない文書の初回再生、先行再生からのテンポの引継ぎ、原版録音との比較は後続で扱う。[別起動のTransport](../../local/evidence/ui-fidelity/UIF-04-76/reopened-transport.png) · [900 ptのWave選択](../../local/evidence/ui-fidelity/UIF-04-76/final-narrow-wave-selected.jpg) · [再生中の90.00とx150%](../../local/evidence/ui-fidelity/UIF-04-76/playing-transport.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-76/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-76/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-76/ctest-release.log)
