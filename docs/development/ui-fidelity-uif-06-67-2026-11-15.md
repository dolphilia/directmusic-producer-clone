# UIF-06-67 変更の破棄と同じプロセスでのProject再読込

## 原版の資料と比較条件

O。図31はProject2を閉じる前の保存確認。Segment2.sgpを指定した文とYes、Yes All、No、No All、Cancelが並び、既定のYesに枠がある。原版ではNoを選択した。図32は同じプロセスで同じパスを開き、EnableオンのEdit Variation Seedで1全体が選択された状態。図33は設定変更前の試聴の第4小節で、Elapsed 3.635秒とMIDI収録中の表示が見える。本文は再読込直後の2回で音高列が異なったと記録している。本文と3図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容とSHA-256が一致した。リンク先の生SMF、SGP、再読込時のパス記録は作業ツリーとGit履歴で見つからなかった。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-style-seed.md#別起動と同じプロセスでの-project-再読込) · [図31](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-31-reload-prompt.jpg) · [図32](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-32-reload-one.jpg) · [図33](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-33-reload-play.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-67/reference.sha256)

L。UIF-06-66のSeed 1／Enable 1の合成Project2と起動設定を幅ごとに複製した。macOS 15.6.1のReleaseを使用し、1280／900 pt（画像2560×1656／1800×1656 px）でSegment2を最大化。8小節・4/4・240 BPM・Repeat 0と外部Style1を使用した。Mac版のEnableオフ／オンは保存済みの内容に戻るため、このケースの破棄確認用にSeed 777を確定して未保存にした。[比較用の保存版](ui-fidelity-uif-06-66-2026-11-15.md#enableと保存前の状態) · [未保存のSeed 777](../../local/evidence/ui-fidelity/UIF-06-67/wide-unsaved-seed-777.txt)

## 保存確認の取消しと破棄

L。未保存のSeed 777で各幅1回収録し、UIF-06-63のSeed 777のSMFと全バイト一致した。File > Close Projectで文書名、5ボタンの順序、Yesの既定フォーカスを両幅で照合した。1280 ptはCancelボタン、900 ptはEscで閉じる操作を取り消し、Project2とSegment2の未保存マーク、再表示した777全体の選択を確認した。再度Close Projectを選び、Noで破棄するとProject2と子窓が閉じ、再生は無効になった。図31の保存確認は原版写真で約461×117 px、Macの採取は918×256 pxで論理寸法は459×128 pt。ボタン順とラベルの一致を確認し、タイトルバーの色と高さは外観差として記録した。[保存確認](../../local/evidence/ui-fidelity/UIF-06-67/wide-save-confirmation-no.jpg) · [900 ptの取消し後](../../local/evidence/ui-fidelity/UIF-06-67/narrow-cancelled-close.txt) · [取消し後の777](../../local/evidence/ui-fidelity/UIF-06-67/narrow-seed-after-cancel.txt) · [Noで破棄した画面](../../local/evidence/ui-fidelity/UIF-06-67/wide-discarded.txt)

## 再読込と試聴

L。File > Open Projectで作業コピーのProject2.proを選択した。ファイル選択の絶対パスと、閉じる前と開き直した後のPID・開始時刻の一致を確認した。同じプロセスでSegment2を開くと、EnableオンでSeed 1全体を選択できた。Edit SeedをCancelで閉じ、設定を変更せず各幅2回収録した。計4本はUIF-06-66のSeed 1と全バイト一致し、8小節の音高は `72, 84, 84, 60, 72, 60, 48, 84`。第4小節で240.00、赤いカーソル、収録ランプを目視した。未保存の試聴も含む計6本でPPQN 768、4/4、250,000 µs／拍、PChannel 1の第1・第3拍のNote On 16件と各192 tick後のNote Offを確認。48 kHzの監視で8.000秒・24,576 tickの自然終了と収録欠落0を確認した。[選択したProjectファイル](../../local/evidence/ui-fidelity/UIF-06-67/wide-open-project-selected.txt) · [再読込後のSeed 1](../../local/evidence/ui-fidelity/UIF-06-67/narrow-reopened-seed-one.txt) · [第4小節の収録](../../local/evidence/ui-fidelity/UIF-06-67/wide-reopened-1-midplay.jpg) · [PIDとSMFの照合](../../local/evidence/ui-fidelity/UIF-06-67/verification.json)

L・I。原版記録の再読込直後の2列は `60, 60, 84, 84, 60, 72, 72, 84` と `72, 72, 84, 48, 48, 48, 72, 84`。Macでは保存済みの同じ設定から同じ演奏が得られることを優先し、UIF-06-65と同じく非ゼロの有効Seedを読込直後から使う。原版の音高変動は保留した。複製元・編集途中・破棄後・再読込後・終了前で、各幅5ファイルの内容と更新時刻が一致。ディスク上の `psrd` はSeed 1／Enable 1で、Projectと外部Style1も一致した。Release CTestは145件すべて成功した。[既存の再生判断](ui-fidelity-uif-06-65-2026-11-15.md#別起動直後の演奏と保存) · [保存物の照合](../../local/evidence/ui-fidelity/UIF-06-67/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-67/ctest-release.log)

## 判定と次のケース

図31〜33を目視（累計33／36）。保存確認の取消しとNoでの破棄、同じプロセス・同じパスからの復元、Seed 1の設定と試聴を受入。原版の再読込直後の音高変動、生SGP・SMFとの直接比較、タイトルバー・収録行・Chord行の外観差、実音・物理MIDIは保留。次は図34〜36で自然終了後のMIDI欄と標準View、Projectの閉鎖状態を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース) · [資料台帳](../plans/macos-original-gui-source-register.md)
