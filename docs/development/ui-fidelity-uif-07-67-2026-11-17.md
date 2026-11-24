# UIF-07-67 Parameter Control Track PropertiesのFlagsタブ

## 原版と比較入力

O・D。図48（391×200 px）を目視した。モデルレスの `Flags` に点線のフォーカス枠がある。左列にPlaybackとCompose、右列にControlとTransitionが並び、Transitionの最下行は窓の下端で一部切れている。Enable Playはオン、Use ClocktimeとAudition (Design) Onlyはオフで有効。Enable Control、Send Notifications、Compose、Control、Transitionは灰色。原版Helpの項目表でもParameter Controlの有効な3項目を確認した。原版のキー移動はこの図から確認できない。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図48](../../legacy/windows/docs/analysis/original-gui/figures/param-48-track-flags.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#展開曲線の入力properties) · [原版HelpのFlags Tab](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/flagstab.htm) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-67/original.sha256)

L・D。UIF-07-66の幅別Projectを複製し、macOS 15.6.1のRetina 2×、個別設定のReleaseでFile > Open Projectから開いた。停止中のSfxAlarmを最大化し、Group 1の `Echo1 / PChannel 11 / WetDryMix` を展開してトラック側を選び、F11からFlagsへ移った。修正前はEnable PlayのYes／Noドロップダウンだけが表示された。値の変更には別コピーを使った。[比較入力の来歴](ui-fidelity-uif-07-66-2026-11-17.md#保存値と判定) · [修正前のFlags](../../local/evidence/ui-fidelity/UIF-07-67/before-flags.jpg)

## 配置と操作

I・L。既存のトラックPropertiesのチェックボックスとラジオボタンを使い、Parameter Controlの有効状態を設定した。両幅の391×200 ptで確認した枠の上辺は上段y=67 pt、下段y=154 pt。左右列の左端はx=13、154 ptで、右枠の右端だけ原版より1論理単位内側。無効な最下行は原版と同様に一部が見える。文字と無効欄の色、Macネイティブのタイトルバーに差がある。[1280 ptのFlags](../../local/evidence/ui-fidelity/UIF-07-67/wide-flags.jpg) · [900 ptのFlags](../../local/evidence/ui-fidelity/UIF-07-67/narrow-flags.jpg) · [実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L2548) · [実測](../../local/evidence/ui-fidelity/UIF-07-67/verification.json)

L。クリックしたFlags見出しにフォーカスがあり、TabでEnable Play、Use Clocktimeの順に移った。両幅で無効なEnable Controlをクリックしても値とフォーカスを保持した。1280 ptは閉じるボタン、900 ptはF11で閉じ、Option＋右でTimelineのカーソルが `1:1:0` から `1:1:1` へ進んだ。Audition (Design) Onlyの保存先と実行用Segmentからの除外は資料で照合できず、Macでは無効表示として個別に保留した。[TabでUse Clocktimeへ](../../local/evidence/ui-fidelity/UIF-07-67/narrow-tab-clock.txt) · [Timelineへの復帰](../../local/evidence/ui-fidelity/UIF-07-67/narrow-focus.txt) · [既存の形式調査](ui-fidelity-uif-06-10-2026-11-15.md)

## 保存・別起動と判定

L・D。別コピーでSpaceによりEnable Playをオフにし、Use Clocktimeをオンにした。エフェクト行で拍線から00、01の秒目盛りに変わることを確認した。秒境界はSegmentのテンポから求め、曲線の時刻と値は保存形式のまま保持する。Save Project後に別起動し、両チェックと秒表示を復元。RIFFの差はParameter Control Trackの `trkx` 先頭の構成値 `0x38 → 0x68` の1バイトだった。マウスで元のチェックに戻して保存し、別起動で拍線と初期値を確認した。復帰後のSGPは入力とバイト一致。時刻欄のClocktime編集は後続。[変更後のFlags](../../local/evidence/ui-fidelity/UIF-07-67/flags-check-clock-on.jpg) · [別起動の秒目盛り](../../local/evidence/ui-fidelity/UIF-07-67/flags-reopen-clock-detail.png) · [復帰後の拍線](../../local/evidence/ui-fidelity/UIF-07-67/flags-restored-music-detail.png) · [Clocktimeの原版観測](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control-followup.md#use-clocktime-と複数曲線の移動) · [描画](../../apps/desktop/src/editors/Timeline.cpp#L3902)

L。変更後と復帰後の別起動でPlay From Startを実行した。両方とも48 kHzのCore Audio callbackでWaveを70,235フレーム生成し、約1.463秒で自然終了した。Enable Playを戻したときは音声準備でParameter Control対象の未対応通知が出た。Echoの発音と実音収録は未照合。[変更後のcallback](../../local/evidence/ui-fidelity/UIF-07-67/flags-reopen-monitor.json) · [復帰後のcallback](../../local/evidence/ui-fidelity/UIF-07-67/flags-restored-monitor.json) · [復帰時の通知](../../local/evidence/ui-fidelity/UIF-07-67/flags-restored-play.txt)

Flagsの配置、Enable PlayとUse Clocktime、保存と復帰を修正して受入。幅別Projectで21ファイルの内容と更新時刻、Group 1、Sine 1件、WaveとAudioPathを保持した。Audition (Design) Onlyは保留。Parameter Control資料は19/33図を目視した。ReleaseビルドとCTest 145件に成功。次は図49の曲線選択時のPropertiesを照合する。[保存と実行の検証](../../local/evidence/ui-fidelity/UIF-07-67/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-67/build-release.log) · [最終候補のビルド](../../local/evidence/ui-fidelity/UIF-07-67/build-verified.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-67/ctest-release.log)
