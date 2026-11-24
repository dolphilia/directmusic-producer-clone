# UIF-04-82 Tempo Propertiesの未再生編集と再生後の引継ぎ

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `wavetempo-23-restore120-tempo-properties.jpg` | BGDawnの先頭Tempoを選択。Tempo Propertiesは90.00、Measure 1、Beat 1、Tick 0。 |
| `wavetempo-24-tempo-restored120-unsaved.jpg` | 120.00を入力してTabで確定。Measureの1が選択され、Tempo行とCurrent Tempoも120.00。 |
| `wavetempo-25-edited120-before-play-target-ended.jpg` | 編集したBGDawnの再生前。Segment1の自然終了は8.007秒、選択はWave 00:04.250、Offsetは0。 |
| `wavetempo-26-after120-100-prime-playing.jpg` | 編集済みの無音BGDawnを再生中。Tempo行とCurrent Tempoは120.00、Elapsed／Offsetは1.304／1.303秒。 |
| `wavetempo-26-after120-100-target-ended.jpg` | BGDawnの再生後。Segment1の自然終了は6.007秒、選択はWave 00:04.250、Offsetは0。 |
| `wavetempo-27-close-restore-tempo-prompt.jpg` | Close Projectで未保存のBGDawn.sgpを確認。Yes、Yes All、No、No All、Cancelの順。本文ではNo Allで編集を破棄。 |

原版の録音解析では、Segment1の発音間隔はBGDawnの編集後に2.667秒、編集済みBGDawnの再生後に2.000秒。原版の測定値は調査記録から採った。[原版調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-context.md#明示した-tempo-project-の再読込-数値編集) · [原版6枚](../../local/evidence/ui-fidelity/UIF-04-82/original.jpg)

## Macでの照合

L。macOS 15.6.1、Retina 2×、同じReleaseプロセスの1280×828 ptと900×828 pt。x100%有効のまま、試行ごとにBGNightを先頭から90 BPMで再生し、8.000秒の自然終了を確認した。通常幅はTempoセルのダブルクリック、狭幅は選択後のF11で無音BGDawnのTempo Propertiesを開いた。120.00を入力してTabを押すと、両幅でMeasureの1が選択された。Tempo行とCurrent Tempoは120.00、Project TreeではBGDawn.sgpが未保存になった。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-82/fixture.cpp) · [確定時のパネル比較](../../local/evidence/ui-fidelity/UIF-04-82/properties-comparison.png) · [確定後のTempo行とCurrent Tempo](../../local/evidence/ui-fidelity/UIF-04-82/main-edited-detail.png)

| 両幅でのSegment1の再生条件 | 実効BPM | 収録WAVの発音間隔 | 自然終了 | 再生中のOffset／Elapsed |
| --- | ---: | ---: | ---: | ---: |
| BGDawnを120.00に編集してから、BGDawnの再生前 | 90 | 128,000フレーム（2.667秒） | 8.000秒 | 75％ |
| 編集済みBGDawnが120 BPMで自然終了した後 | 120 | 96,000フレーム（2.000秒） | 6.000秒 | 100％ |

Core Audio callbackで、編集済みBGDawnはWaveもDLSも発音せず、120 BPMで2.000秒で自然終了した。Segment1は両条件でCurrent Tempoが空欄、第三小節の選択はWave 00:04.250、自然終了時のOffsetは0。48 kHz・16-bitステレオの演奏WAV4本で3音ずつを検出し、合成Waveの音高はすべて約440 Hzだった。同じ条件の両幅では第一音の検出点から第三音の0.500秒後までのPCMが一致した。[120 BPMのBGDawn再生](../../local/evidence/ui-fidelity/UIF-04-82/main-edited-playing.jpg) · [未再生時の終了](../../local/evidence/ui-fidelity/UIF-04-82/main-unplayed-ended.jpg) · [再生後の終了](../../local/evidence/ui-fidelity/UIF-04-82/main-played-ended.jpg) · [WAVとcallbackの独立検査](../../local/evidence/ui-fidelity/UIF-04-82/verification.json)

Close Projectの確認はBGDawn.sgpを名指しし、原版と同じ5ボタンを表示した。狭幅ではEscで確認を取り消し、未保存の120.00を保持することも確認。両幅でNo Allを選び、同じProjectを開き直すとBGDawnのTempo行とCurrent Tempoは90.00に戻った。RIFFの `tetr` も0 tickの90.00で、Projectと素材6ファイルのSHA-256は実行前後で一致した。[保存確認](../../local/evidence/ui-fidelity/UIF-04-82/main-save-prompt.jpg) · [取消し後](../../local/evidence/ui-fidelity/UIF-04-82/narrow-cancel-retained.jpg) · [再読込後の90.00](../../local/evidence/ui-fidelity/UIF-04-82/narrow-restored-detail.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-82/ax.json)

編集の確定、実際の再生によるテンポ引継ぎ、保存確認での破棄を現行実装で受入。Tempo Propertiesは原版が約391×200 px、今回のMacは410×410 ptで、共通の浮動ウィンドウの下側余白とタイトルバーに差が残る。原版PCMとの比較と音響録音・聴取は未実施。Release CTest 145件成功。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-82/ctest-release.log)
