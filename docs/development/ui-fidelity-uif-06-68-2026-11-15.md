# UIF-06-68 Seed試聴の自然終了とProject閉鎖

## 原版の資料と比較条件

O。図34は自然終了後で、MIDIの名前欄が空になり、Transportが再生ボタンに戻る。カーソルは先頭、Elapsedは8.013秒、Offsetは0.000秒。図35はProjectを閉じた後のViewで、Project Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目がオン。図36は空のTreeと作業領域、空欄のPrimary、240.00とx100%が残った画面。本文はProducerが1件で、保存したSegment2はSeed 1の版と全バイト一致したと記す。本文と3図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容とSHA-256が一致した。原版の終了時のウィンドウ記録と生SGP・SMFは作業ツリーとGit履歴で見つからなかった。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-style-seed.md#終了時の状態) · [図34](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-34-natural-stop.jpg) · [図35](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-35-compact-view.jpg) · [図36](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-36-closed-project.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-68/reference.sha256)

L。UIF-06-67の合成Project2と起動設定を幅ごとに複製し、macOS 15.6.1のReleaseを別プロセスで起動した。1280／900 pt（画像2560×1656／1800×1656 px）でSegment2を最大化。8小節・4/4・240 BPM・Repeat 0、外部Style1、EnableオンとSeed 1を確認した。Edit Seedの確認はCancelで閉じた。[比較用の保存版](ui-fidelity-uif-06-67-2026-11-15.md#再読込と試聴) · [Seed 1の表示](../../local/evidence/ui-fidelity/UIF-06-68/wide-seed-one.txt)

## 自然終了、View、Project閉鎖

L。Wave/MIDI Export Toolbarで名前を指定し、待機させてPlay From Startを押した。両幅で自然終了後は名前欄が空、Arm MIDI Captureは無効、Play From StartとPlayが有効になった。ステータスは先頭の1:1:0、Elapsed 8.000秒、Offset 0.000秒。監視で48 kHz、24,576 tick、収録欠落0を確認した。SMF 2本はUIF-06-67の保存済みSeed 1の演奏と全バイト一致し、音高列 `72, 84, 84, 60, 72, 60, 48, 84` を確認した。PPQN 768、250,000 µs／拍、PChannel 1の第1・第3拍のNote On 16件と各192 tick後のNote Offも一致した。[自然終了直後](../../local/evidence/ui-fidelity/UIF-06-68/wide-natural-stop-ended.jpg) · [900 ptの状態](../../local/evidence/ui-fidelity/UIF-06-68/narrow-natural-stop-ended.txt) · [SMFと監視の照合](../../local/evidence/ui-fidelity/UIF-06-68/verification.json)

L。Viewで書き出し行を隠し、閉鎖の前後でProject Tree、Standard Toolbar、Status Bar、Transport Controlsだけがオンであることを確認した。File > Close Projectで子窓とTreeの項目が消え、Primaryは空欄になった。Transportには240.00とx100%が残り、Play From Start、Play、Record MIDIは無効。閉鎖前後のPIDとプロセス開始時刻が一致した。原版では閉鎖後もPlayとRecordのアイコンに色がある。Macの無効表示の灰色、View末尾のZoom項目とTransportサブメニュー、閉鎖画面のヘルプ文言とタイトルバーは外観差として記録した。[1280 ptの標準View](../../local/evidence/ui-fidelity/UIF-06-68/wide-view-compact-after-close.jpg) · [900 ptの閉鎖後](../../local/evidence/ui-fidelity/UIF-06-68/narrow-closed.jpg)

L。収録前、自然終了後、閉鎖後の各幅5ファイルを複製元と比較し、内容と更新時刻が一致した。Segment2の `psrd` はSeed 1／Enable 1で、Projectと外部Style1の内容も一致した。両プロセスの通常終了と、Release CTest 145件の成功を確認した。[保存物とPIDの照合](../../local/evidence/ui-fidelity/UIF-06-68/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-68/ctest-release.log)

## 判定と次のケース

図34〜36を目視し、Style TrackのSeed Variations資料36枚の確認を完了。収録の自然終了、標準View、Project閉鎖と保存物を受入。原版の生SGP・SMF、閉鎖後の外観差、前ケースまでの再読込直後の音高変動、原版の生成範囲・乱数源と未観測のPattern構成、実音・物理MIDIは保留。次はChordの拍セルと鍵盤の資料から、トラック追加と配置を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [Chordの追加と拍単位の挿入](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md#追加と拍単位の挿入)
