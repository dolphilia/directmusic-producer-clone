# UIF-04-81 同一プロセスでProjectを閉じて開き直した後のテンポ

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `wavetempo-20-close-project-after90.jpg` | 明示90 BPMのBGNightを再生後、Close Project。Treeと作業領域は空。PrimaryとCurrent Tempoも空で、x100%を表示。 |
| `wavetempo-21-reopen-no-tempo-target.jpg` | 同じProjectを開き直し、Segment1だけを表示。Current Tempoは空欄。TimeSig 4/4と3件のWave、Elapsed／Offsetはともに0。 |
| `wavetempo-22-reopen-after90-target-late.jpg` | 再生中もCurrent Tempoは空欄。第二小節に赤い位置線、第三小節の選択はWave 00:04.250。Elapsed 3.644秒、Offset 2.732秒。 |
| `wavetempo-22-reopen-after90-target-ended.jpg` | 自然終了は8.004秒。位置線は先頭、Offsetは0。Wave 00:04.250と選択は保持。 |

原版調査では3音の間隔は2.667秒で、開き直す前にBGNightを再生したときの90 BPMに相当した。原版の発音間隔は調査記録から採った。[原版調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-context.md#明示した-tempo-project-の再読込-数値編集) · [原版4枚](../../local/evidence/ui-fidelity/UIF-04-81/original.jpg) · [画像のSHA-256](../../local/evidence/ui-fidelity/UIF-04-81/original.sha256)

## 修正とMacでの照合

変更前はClose Project直後のTransportに `No primary` と灰色の `120` が出ていた。Projectを閉じている間はPrimaryとCurrent Tempoの欄を空にした。別起動時の初期表示と、Core AudioのPrimaryが最後に再生したテンポの保持は既存処理を使う。閉鎖後に新規文書や別のProjectを開くと通常の表示に戻る。[変更前](../../local/evidence/ui-fidelity/UIF-04-81/initial-main-closed.jpg) · [変更後](../../local/evidence/ui-fidelity/UIF-04-81/final-main-closed.jpg) · [表示処理](../../apps/desktop/src/Main.cpp)

L。macOS 15.6.1、Retina 2×、Releaseの同じプロセスで、1280×828 ptと900×828 ptを順に確認した。両幅ともx100%有効で、先頭に明示90 BPMを持つBGNightをPlay From Startで自然終了させた。FileのClose ProjectでTreeと子窓が消え、Open Projectで同じファイルを読み直すと、最初の文書であるTempo TrackなしのSegment1だけが開いた。第三小節のWaveを選択して、Play From Startの演奏ミックスを48 kHz・16-bit・ステレオWAVに収録した。素材はUIF-04-80と同じ4/4・3小節のSGPと440 Hzの合成Wave。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-81/fixture.cpp) · [再読込直後](../../local/evidence/ui-fidelity/UIF-04-81/final-narrow-reopened.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-81/ax.json)

| 幅 | BGNightの自然終了 | 再読込後のSegment1の発音間隔 | Segment1の自然終了 | Segment1再生中のElapsed／Offsetの例 |
| --- | ---: | ---: | ---: | ---: |
| 1280 pt | 8.000秒 | 128,000フレーム（2.667秒） | 8.000秒 | 3.531／2.648秒 |
| 900 pt | 8.000秒 | 128,000フレーム（2.667秒） | 8.000秒 | 3.520／2.640秒 |

Segment1のCurrent Tempoは空欄で、OffsetはElapsedの75％、選択はWave 00:04.250。赤い位置線が進み、終了すると先頭とOffset 0に戻った。Core Audio callbackで両幅の実効90 BPMと終端9,216 tickを確認。収録WAVは、第一音の検出点から第三音の0.500秒後までのステレオPCMが両幅と変更前でバイト一致した。同じReleaseを別プロセスで起動した対照では、起動直後の灰色の120を目視し、先行再生なしのSegment1が実効120 BPM・6.000秒で自然終了することを確認した。[1280 ptの再生](../../local/evidence/ui-fidelity/UIF-04-81/final-main-playing.jpg) · [900 ptの再生](../../local/evidence/ui-fidelity/UIF-04-81/final-narrow-playing.jpg) · [900 ptの終了](../../local/evidence/ui-fidelity/UIF-04-81/final-narrow-ended.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-04-81/restart-startup.jpg) · [WAVとcallbackの照合](../../local/evidence/ui-fidelity/UIF-04-81/verification.json)

閉鎖直後の2欄を修正して受入。閉鎖時、原版には緑の再生アイコンがあり、Macは再生対象がなく無効の灰色アイコンを表示する。原版PCMとの比較と音響録音・聴取は未実施。素材6ファイルは実行前後でSHA-256が一致し、Release CTest 145件とcore ASan／UBSan 144件が成功した。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-81/ctest-final.log) · [core ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-81/ctest-core-asan.log)
