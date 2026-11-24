# UIF-06-48 第4小節での条件付きExitと無条件Exitの再生

## 原版と入力

O。SEG-14の図16〜20を個別に目視した。図16・17では、コード変更なしで条件付きExitを通過しても13の2が赤い。図18・19では無条件Exitの通過前が2、通過後が1。図20は第2周期の第9小節で1を示す。原版本文では、第4小節の下降は32件で値114→19、第5小節の3,456 tickにキー84、第2周期には上昇と下降がある。本文と5図のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致。原版の2本のSMFと監査JSONは手元と調査2コミットで未取得で、原版のMIDIは本文の集計を比較に使った。[図16](../../legacy/windows/docs/analysis/original-gui/figures/varplay-16-no-change-before.jpg) · [図17](../../legacy/windows/docs/analysis/original-gui/figures/varplay-17-no-change-after.jpg) · [図18](../../legacy/windows/docs/analysis/original-gui/figures/varplay-18-unconditional-before.jpg) · [図19](../../legacy/windows/docs/analysis/original-gui/figures/varplay-19-unconditional-after.jpg) · [図20](../../legacy/windows/docs/analysis/original-gui/figures/varplay-20-unconditional-second-cycle.jpg) · [原版の観測表](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-playback.md#コード変更の有無と再生結果) · [資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-48/reference.sha256)

D。UIF-06-47の各幅の条件付き版と無条件版を複製した。SSBirdは17小節、1/4、100 BPM、PatternとPartは8小節、13は両Variationを表示。Chord Trackは先頭の1CM7だけで、SGPの `crdb` は時刻0のM7が1件、4レベルともルート0だった。修正前の1280 pt無条件版では第4小節後も2が赤く、全収録がUIF-06-46の17小節版と全バイト一致した。[保存版の来歴](ui-fidelity-uif-06-47-2026-11-15.md) · [MacのChord Track](../../local/evidence/ui-fidelity/UIF-06-48/wide-chord.jpg) · [修正前の第4小節](../../local/evidence/ui-fidelity/UIF-06-48/baseline-after.jpg) · [修正前のSMF](../../local/evidence/ui-fidelity/UIF-06-48/baseline.mid)

## 再生への接続

D・I。内蔵PatternのロックなしのPartを再生準備するとき、同じ位置に現行VariationのExitと候補VariationのEnterがある場合に切替を計算する。Chord Change付きは、指定時刻の対象SubChordの変化を条件とした。切替は開始時刻に基づいて音符と曲線に適用し、再生中の赤い番号にも同じ切替時刻を渡す。すでに開始した音符の長さは保持し、切替後の選択を次のPattern周期に引き継ぐ。PartRefのロックに参加するPartの途中切替、候補が複数あるときの原版の優先規則、別位置のEnter／Exitの組合せ、共有Chordの演奏中の変更はこのケースでは未照合。[切替と音符の選択](../../apps/desktop/src/playback/StylePlayback.cpp#L246) · [曲線と画面表示への反映](../../apps/desktop/src/playback/SegmentPlayback.cpp#L469)

## macOS Releaseの照合

L。1280／900 ptで両条件をそれぞれ別起動した。Play From Startの初回で全て2から始まり、条件付きは第4・9・17小節でも2、無条件は第4小節で1になり、第9・17小節でも1だった。4試行とも10.200秒・13,056 tickで自然終了し、赤い番号とMIDI出力名が消えた。48 kHzのCore Audio callback、DLS発音フレーム、収録ドロップ0を確認した。[条件付き通過後](../../local/evidence/ui-fidelity/UIF-06-48/wide-conditional-after.jpg) · [無条件の通過前](../../local/evidence/ui-fidelity/UIF-06-48/wide-before.jpg) · [無条件の通過後](../../local/evidence/ui-fidelity/UIF-06-48/wide-after.jpg) · [900 ptの第2周期](../../local/evidence/ui-fidelity/UIF-06-48/narrow-cycle2.jpg) · [自然終了](../../local/evidence/ui-fidelity/UIF-06-48/narrow-ended.jpg)

D。収録は768 ticks/拍、600,000 µs/拍。同じ条件なら両幅のSMFは全バイト一致した。条件付きの全体は修正前とも一致。無条件のチャンネル13は切替前の6音が単独2と一致し、1,920 tickで始まったキー96も2,940 tickまで持続した。切替位置は2,304 tick。条件間でチャンネル13以外のイベントは全件一致した。[条件付きSMF](../../local/evidence/ui-fidelity/UIF-06-48/wide-conditional.mid) · [無条件SMF](../../local/evidence/ui-fidelity/UIF-06-48/wide.mid) · [単独試聴の来歴](ui-fidelity-uif-06-39-2026-11-15.md)

| チャンネル13 | 条件付きExit | 無条件Exit |
| --- | --- | --- |
| 第3小節のCC1（1,599〜2,176 tick） | 0件 | 0件 |
| 第4小節のCC1（2,438〜2,975 tick） | 0件 | 93件、2,438 tickの114から2,950 tickの19 |
| 第5小節の3,456 tick | Note Onなし | キー84、Velocity 96 |
| 第2周期の第11・12小節相当のCC1 | 0件／1件（既存の0送出） | 上昇82件、下降の時間窓94件 |

D。無条件の第2周期の8音と上昇は単独1から6,144 tickずれた列と一致。下降の時間窓は同様にずらした93件に、8,699 tickの値0が1件加わった。原版の32件とMacの93件の差はUIF-06-39でも確認しており、今回は既存の曲線補間を使った。原版の個別時刻と送出間隔は未取得で、密度の照合は保留。4つのProjectコピーはそれぞれ元の22ファイルと全バイト一致した。[SMF・画像・保存の独立照合](../../local/evidence/ui-fidelity/UIF-06-48/verification.json) · [照合スクリプト](../../local/evidence/ui-fidelity/UIF-06-48/verify.py)

D。既存の `embedded_pattern_track` テストで、同じコードの再入力や単独表示では切り替わらず、無条件およびコードのルートが変わる条件では表示・音符・曲線が切り替わって次周期に続くことを確認した。Release CTest 145件成功。実音の録音・聴取と物理MIDIは今回未実施。[回帰試験](../../tests/segment_ref_tests.cpp#L602) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-48/ctest-release.log)

## 判定

コード変更なしでの2→2と2→1、反復、自然終了、チャンネル13で現れる曲線とノートの選別を修正して受入。CC1の送出密度は引き続き保留。再生順資料は累計20／29図。次は図21・22のChord Trackで、第4小節への2C#Mの挿入と保存・別起動を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
