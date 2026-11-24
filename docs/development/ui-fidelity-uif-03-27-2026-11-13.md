# UIF-03-27 TimeSigの6/8・3分割

## 原版の根拠と照合条件

- O。分母 `Beat` の一覧は1、2、4、8、16、32の順。8を選ぶと `Divide Beat into` は音符や数字付きの連符記号で表示される。図41には選択中の3から9までが見える。拍数6、分母8、3分割をOKで確定する。[分母一覧](../../legacy/windows/docs/analysis/original-gui/figures/timed-37-beat-denominators.jpg) · [分割一覧](../../legacy/windows/docs/analysis/original-gui/figures/timed-41-grid-three-choice.jpg) · [確定前](../../legacy/windows/docs/analysis/original-gui/figures/timed-42-six-eight-preview.jpg)
- O。第4小節の開始線はx=725 pxに留まり、第5小節との間隔は150→約112.5 pxになる。ルーラー・TimeSig・Sequence・CCに新しい拍線が出て、SequenceとCCは各拍の中も3分割になる。原版の保存値は9216 clocksの6/8・3分割。拍子の確定後と同じ文書を別起動して照合する。[確定後のTimeline](../../legacy/windows/docs/analysis/original-gui/figures/timed-44-timesig-grid-result.jpg) · [原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md#time-sig-とグリッド)

## 実装と照合

変更前のReleaseでも、分母8と数値の3を選び、6/8・3分割を保存できた。分母の標準候補を原版の6項目に揃え、保存済みの分母が64または128の場合は現在値を一覧に含める。分割には既存のスクロールできる一覧を使い、54×24 ptの欄と7行の一覧で音符と連符を描いた。分母8では3〜9を数字付きの連符として表示する。値は数値のままなので、読み上げと既存の数値入力に使える。9より大きい分割値は数値で表示する。[変更前後のダイアログ](../../local/evidence/ui-fidelity/UIF-03-27/dialog-comparison.png) · [分割一覧の比較](../../local/evidence/ui-fidelity/UIF-03-27/grid-list-comparison.png) · [ダイアログ実装](../../apps/desktop/src/editors/SegmentCreation.cpp) · [コンボと一覧](../../apps/desktop/src/appearance/ProducerLook.cpp)

UIF-03-26の第4小節に4/4があるSegmentを使用。macOS 15.6.1、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、停止中、150 pt／4/4小節、左端4902 ticks。両幅で第4小節のTimeSigを選び、F11と音符ボタンでダイアログを開いた。分母を4→8に変更し、分割一覧で4→3を選び、拍数6を入力した。通常幅はOK、狭幅はReturnで確定した。別起動でも6／8／3が戻り、分割一覧の先頭に選択中の3、その下に4〜9の記号が見えた。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-27/prepare.py) · [通常幅の確定前](../../local/evidence/ui-fidelity/UIF-03-27/main-six-eight.jpg) · [狭幅の確定前](../../local/evidence/ui-fidelity/UIF-03-27/narrow-six-eight.jpg) · [別起動の3分割](../../local/evidence/ui-fidelity/UIF-03-27/reopen-three-list.jpg)

両幅の第4小節の開始線はx=836 pxに留まり、第4〜6小節の線から算出した小節幅は150→112.5 ptになった。ルーラー、Sequence、PBend、Expressionの4箇所で小節線と拍線を画素で測り、Sequenceと両CCレーンで128 ticks間隔の3分割を確認した。カーソルの9623 ticksとOffset 6.313秒を保ち、拍子の変更に伴い表示は4:1:407→4:2:23になった。Undoで4/4の目盛りと元のSGP、Redoで6/8が戻った。[Timeline比較](../../local/evidence/ui-fidelity/UIF-03-27/timeline-comparison.png) · [通常幅の確定後](../../local/evidence/ui-fidelity/UIF-03-27/main-6-8.jpg) · [狭幅の確定後](../../local/evidence/ui-fidelity/UIF-03-27/narrow-6-8.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-03-27/reopen-6-8.jpg)

両幅のSGPは変更前のReleaseで6/8を確定したファイルと全バイト一致した。元のSGPとの差は `tims` の9216 ticksにある拍数、分母、分割の3バイト。0 ticksの4/4、3件のTempo、音符・CCは一致した。別起動のSMFは9216 ticksの拍子メタイベントだけが4/4→6/8に変わった。0〜12288 ticksの48 kHz WAVは前ケースと同じ386,283フレームで全バイト一致。Releaseビルド、CTest 144件、候補ZIPの解凍検査と実行ファイルの一致を確認した。[保存SGP](../../local/evidence/ui-fidelity/UIF-03-27/main-saved.sgp) · [SMF](../../local/evidence/ui-fidelity/UIF-03-27/main/Segment1.mid) · [WAV](../../local/evidence/ui-fidelity/UIF-03-27/after-meter.wav) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-27/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-27/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-27/release-archive.sha256)

## 受入と残差

標準の分母一覧、分割欄の記号、6/8・3分割への変更と目盛り、Undo／Redo・保存・別起動を受入。分母の全項目は実装で照合し、GUIで確認した分母の遷移は4→8。分割記号は原版画像から描いた近似で、スクロールバーの形と選択フォーカスの色に差がある。1・2の記号の全分母、10以上の候補、保存済み64／128と直接数値入力のGUI回帰は未照合。Core Audio callbackと実音の録音・聴取は今回未検証。[アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-27/accessibility.json)
