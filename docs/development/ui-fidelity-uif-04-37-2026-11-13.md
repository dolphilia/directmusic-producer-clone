# UIF-04-37 Secondary Auditionの取消しと枠別の確定

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-15-options-after-cancel.jpg` | 枠1でAlign to Barlineを取り消した後に再表示するとSegment’s Default。マーカー欄は有効でオフ、Align Optionsは灰色。 |
| O・`out-17-select-barline.jpg` | 枠1でBarlineを選び、OKを押す前。コンボの選択行は青く、Align Optionsは灰色。 |
| O・`out-19-slot2-default.jpg` | 枠1を確定した後の枠2はSegment’s Default。Quick ResponseとCut Off (Regenerate 2ndary Segs)が選択済み。 |

3枚とも448×240 px。本文には枠1が試聴後もBarlineを保持したとある。画像 `out-30-verify-slot1-option.jpg` は後続の開始・停止手順と合わせて照合する。比較用のFarmGame作業コピーに代えて、前回からの合成ProjectでCue A／Cue BをBGNight／SSBirdに対応させた。[原版の枠別設定](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#枠単位の試聴設定) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-37/original.sha256)

L。macOS 15.6.1のReleaseを1280 ptと900 ptの別プロセスで起動し、両枠にCue AとCue Bを割り当てた。枠1の開始ボタンを右クリックし、Align to Barlineを選んで取り消した。1280 ptではCancelをクリックし、900 ptでは候補の移動と選択に矢印とReturn、取消しにEscapeを使った。再表示すると枠1はSegment’s Defaultに戻り、Align Optionsの4択は無効、マーカー欄は有効でオフだった。枠1でBarlineを選びOKで確定すると、枠2はSegment’s Default、枠1は再表示でもBarlineだった。Macのダイアログは446×244 pt（Retina 2倍）。タイトルバー、角とフォントに差がある。[原版とMacの画面比較](../../local/evidence/ui-fidelity/UIF-04-37/comparison.png) · [900 ptの取消し後](../../local/evidence/ui-fidelity/UIF-04-37/narrow-after-cancel.jpg) · [900 ptの枠2](../../local/evidence/ui-fidelity/UIF-04-37/narrow-slot-two.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-37/ax.json)

両幅で60 BPM・12/4のHostを再生し、枠1のCue Aを開始した。Cue Aに保存された境界はBeat。枠1は試聴設定のBarlineで次の小節線まで待機し、48 kHzのCore Audio callbackで開始位置が576,000フレーム（12.000秒）と一致した。待機中はSecondaryの発音フレームが0。発音後に停止して開き直すと枠1はBarline、枠2はSegment’s Defaultを保持していた。原版の発音時刻との比較に必要な記録はなく、この時刻はMacの合成素材での結果。PROと参照ファイル計7点のSHA-256は一致し、Release CTestは145件成功した。実音の録音・聴取は未実施。[待機中の画面](../../local/evidence/ui-fidelity/UIF-04-37/main-waiting.jpg) · [試聴後の枠1](../../local/evidence/ui-fidelity/UIF-04-37/narrow-postplay.jpg) · [開始フレームの検査](../../local/evidence/ui-fidelity/UIF-04-37/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-37/ctest-release.log) · [検証したReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-37/release.sha256)

UIF-04-37を受入。製品コードの変更はない。次はPrimaryの再生中に枠1を開始し、待機から演奏中へ移るときのボタン、コンボ、再生位置を照合する。
