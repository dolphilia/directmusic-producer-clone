# UIF-06-50 コード変更時の先行試聴とExit削除の対照

## 原版と入力

O。SEG-14の図23〜26を個別に目視した。図23はVariation 2だけの先行試聴。図24・25は1を再表示した後の収録で、第3小節のOffset 1.273秒ですでに1が赤く、第4小節後も1。図26は第4小節のExitを削除した対照で、通過後も2が赤い。本文のMIDI集計ではExitありも第3小節の上昇は0件で、第4小節に32件の下降（114→19）と第5小節3,456 tickにキー97がある。削除版はこの下降と音が出ない。原版の正確な表示の切替時刻と開始時の選択条件は未確定。本文と4図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のSHA-256と一致した。原版の収録SMF・比較SGP・監査JSONは手元と調査2コミットで未取得。[図23](../../legacy/windows/docs/analysis/original-gui/figures/varplay-23-variation2-only.jpg) · [図24](../../legacy/windows/docs/analysis/original-gui/figures/varplay-24-chord-change-before.jpg) · [図25](../../legacy/windows/docs/analysis/original-gui/figures/varplay-25-chord-change-after.jpg) · [図26](../../legacy/windows/docs/analysis/original-gui/figures/varplay-26-chord-change-without-exit.jpg) · [原版の観測表](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-playback.md#コード変更の有無と再生結果) · [資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-50/reference.sha256)

D。UIF-06-49で保存した各幅の17小節版を条件ごとに複製した。SSBirdは1/4、100 BPM。第1小節に1CM7、第4小節に2C♯M（2,304 tick）。13の第4小節はVariation 1のEnterと、Chord Change付きの2のExit。比較は各幅・各条件で別起動後に行った。[コード追加済みの入力](ui-fidelity-uif-06-49-2026-11-15.md)

## 対照版の編集と再読込

L・D。1280／900 ptで13を2だけにし、F11でExitとChord Changeを確認した。同じ第4小節のマーカーを選択してDeleteを押した。1だけを表示したときのPropertiesにEnterがあり、両表示でSave Project、別起動後もEnterと両コードを確認した。SGPの差は `mrkr` のGrid index 12・mask `0x2`・flags 6の10バイトと、親チャンクのサイズ欄だけ。第4小節のEnter（mask `0x1`・flags 1）、第5小節の2レコード、両コード、Part GUID、ノートと曲線は全バイト一致した。PROの差はSSBirdの時刻とサイズだけで、他の20文書を保持した。Exitありの各22ファイルは入力と全バイト一致した。[削除直前](../../local/evidence/ui-fidelity/UIF-06-50/wide-no-exit-before-delete-props.jpg) · [900 ptの別起動で残ったEnter](../../local/evidence/ui-fidelity/UIF-06-50/narrow-no-exit-reopen-enter.jpg) · [別起動で復元したChord Track](../../local/evidence/ui-fidelity/UIF-06-50/wide-no-exit-reopen-chords.jpg) · [削除版Project](../../local/evidence/ui-fidelity/UIF-06-50/wide-no-exit/FarmGameProject.pro)

## 先行試聴とMIDI

L。各幅・各条件で2だけを表示してPlay From Startから自然終了まで先行収録し、停止後に1を再表示して2回目を収録した。先行4本は全バイト一致し、削除版の2回目とも一致した。2回目の開始は両条件とも2。第4小節後はExitありで1、削除版で2になり、第9・17小節も同じ番号を維持した。8試行で10.200秒・13,056 tickの自然終了、赤い番号と出力名の消去を確認。48 kHzのCore Audio callbackでDLS発音フレームがあり、MIDI収録ドロップは0件だった。[2だけの先行収録](../../local/evidence/ui-fidelity/UIF-06-50/wide-exit-prime-sample.jpg) · [通過後のExitあり](../../local/evidence/ui-fidelity/UIF-06-50/wide-exit-near-after.jpg) · [通過後の削除版](../../local/evidence/ui-fidelity/UIF-06-50/narrow-no-exit-near-after.jpg)

D。768 ticks/拍、600,000 µs/拍。Exitありの両幅は全バイト一致した。チャンネル13の最初の6音は先行試聴と一致し、1,920 tickで始まったキー96のNote Offは2,940 tickだった。第3小節の上昇は両条件で0件。Exitありだけ第4小節の2,438〜2,950 tickに93件（114→19）、第5小節の3,456 tickにキー97・Velocity 96が出た。第2周期では上昇と下降があり、第17小節はキー109・111の2音。削除版に第4小節の下降も第5小節の音もなかった。チャンネル13以外のMIDIイベントは両条件で一致した。CC1の値幅は原版と一致し、32件と93件の送出密度差はUIF-06-48から保留を継続する。[ExitありのSMF](../../local/evidence/ui-fidelity/UIF-06-50/wide-exit.mid) · [削除版のSMF](../../local/evidence/ui-fidelity/UIF-06-50/wide-no-exit.mid) · [全収録の独立照合](../../local/evidence/ui-fidelity/UIF-06-50/verification.json)

## 表示時刻の差と判定

L。Exitありの原版図24はOffset 1.273秒で赤い1。近いMacの画面は、1280 ptで1.291秒、900 ptで1.269秒に赤い2だった。アクセシビリティの採取点では、1280 ptで1.536秒に2、1.824秒に1。900 ptで1.557秒に2、1.845秒に1だった。現在のMacは2,304 tick（1.800秒）の切替をTimelineに渡す。最初の下降は2,438 tick（約1.905秒）で、画面の採取点とは別に計測した。原版の単一の写真から表示切替の規則を特定できないため、表示時刻の互換は保留した。[1280 ptの第3小節](../../local/evidence/ui-fidelity/UIF-06-50/wide-exit-sample.jpg) · [900 ptの第3小節](../../local/evidence/ui-fidelity/UIF-06-50/narrow-exit-sample.jpg) · [切替後の900 pt](../../local/evidence/ui-fidelity/UIF-06-50/narrow-exit-edge.jpg) · [既存の表示処理](../../apps/desktop/src/editors/Timeline.cpp#L1109)

先行試聴をそろえた対照で、Exitだけの削除と保存・復元、コード変更時に出るノートと曲線の選別、通過後の赤い番号を既存実装で受け入れた。赤い番号の切替時刻とCC1密度は保留。SEG-14再生順資料は累計26／29図。Release CTestは145件成功。次は削除版のProjectを使い、図27〜29の自然終了からツールバーを隠してProjectを閉じる手順を照合する。[照合スクリプト](../../local/evidence/ui-fidelity/UIF-06-50/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-50/ctest-release.log) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
