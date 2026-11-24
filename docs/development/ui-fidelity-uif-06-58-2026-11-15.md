# UIF-06-58 Variation Choicesの変更を破棄してProjectを閉じる

## 原版と比較用入力

O。SEG-14の図33〜35を個別に目視した。図33は、MIDI収録の自然終了後にWave/MIDI Export Toolbarを隠し、File > Close Projectで開いた確認。タイトルはDirectMusic Producerで、SSBird.sgpの保存を尋ね、Yesが既定。ボタンはYes、Yes All、No、No All、Cancelの順で、背後に最大化Segmentと赤いC 6が見える。本文には、Noで閉じた後のSSBirdがResetオフの最終保存版と全バイト一致したとある。図34でチェックされたViewはProject Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目。図35では灰色の作業領域と白いTreeに項目がなく、Primaryも空欄で、Transportにテンポ100.00とx100%が見える。本文と3図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致した。本文から参照される原版の開始・終了JSON、原版の生SGPとSMFは手元の資料に含まれていなかった。[本文](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-order.md#終了時の状態) · [図33](../../legacy/windows/docs/analysis/original-gui/figures/varorder-33-close-confirmation.jpg) · [図34](../../legacy/windows/docs/analysis/original-gui/figures/varorder-34-compact-view.jpg) · [図35](../../legacy/windows/docs/analysis/original-gui/figures/varorder-35-closed-project.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-58/reference.sha256)

D。UIF-06-57の保存版を幅ごとに複製した。SSBirdは7小節、1/4、100 BPM、PChannel 13、Repeat 2、Music Time 0〜768 tick、Resetオフ、Variation 1・2を表示。各試行で両Variationを表示したままMIDI収録を待機し、Play From Startから自然終了まで収録した。修正前1280 ptと修正後1280／900 ptの3本のSMFはUIF-06-55の別起動時の収録と全バイト一致。PPQN 768、PChannel 13のキー72が9音、各192 tick、テンポイベントは0・768・1,536 tick。48 kHzのcallback監視で5.400秒、折返し2回、収録の欠落0を記録した。今回の試行ではDLS出力フレームは0で、実音と物理MIDIは未検証。[複製元](ui-fidelity-uif-06-57-2026-11-15.md#segmentに戻った状態と保存) · [収録とファイルの照合](../../local/evidence/ui-fidelity/UIF-06-58/verification.json)

## 取消し、破棄、再読込

L。両幅で収録の自然終了後に書き出しツールバーを隠し、第1小節のC 6を選択してVariation Choicesの2行目の `I` を外した。子窓の×から最大化Segmentに戻り、File > Close Projectで文言、5ボタンと既定のYesを確認した。1280 ptはCancelボタン、900 ptはEscで取り消した。両方で最大化SegmentとProjectが残り、Variation Choicesを開き直して `I` が外れた状態を確認した。再度Close Projectを選び、Noで閉じると、子窓とTreeの項目、Primary、収録の完了表示が消えた。チェックされていたViewは閉じる前後とも標準4項目。閉鎖後はPlay From Start、Play、Record MIDIが無効だった。[保存確認](../../local/evidence/ui-fidelity/UIF-06-58/wide-first-confirmation.jpg) · [Esc後に残った未保存条件](../../local/evidence/ui-fidelity/UIF-06-58/narrow-cancelled-grid.jpg) · [閉鎖後のView](../../local/evidence/ui-fidelity/UIF-06-58/wide-closed-view.jpg)

D・L。修正前のMacでは、Noで閉じた後に図35で見える100.00が空欄になった。Projectを閉じる直前の再生対象とカーソルから表示値を更新し、閉鎖後は無効化した欄にその値を残すようにした。原版の別資料には、Waveを選んで閉じた場合に欄が空の例もある。直前の表示を保持する規則は、この2例に基づく近似。両幅で100.00の文字が閉鎖後も残ることを画面と監視値で確認した。原版の緑・赤の再生・録音アイコンに対し、Macでは無効を示す灰色で、Viewの末尾にTransportサブメニューがある。この外観と項目差は保留とした。[更新処理](../../apps/desktop/src/Main.cpp#L3005) · [閉鎖直前の更新](../../apps/desktop/src/Main.cpp#L3216) · [原版のWave閉鎖例](../../legacy/windows/docs/analysis/original-gui/figures/waverestart-53-project-closed.jpg) · [修正前後のテンポ欄](../../local/evidence/ui-fidelity/UIF-06-58/tempo-comparison.jpg) · [900 ptの閉鎖後](../../local/evidence/ui-fidelity/UIF-06-58/narrow-closed-final.jpg)

L。両幅で同じプロセスのFileの履歴からFarmGameProjectを開き直し、SSBirdの2行目の `I` がオン、Repeat 2、Music Timeの第1小節から第2小節先頭、Resetオフ、両Variation表示であることを確認した。100.00の欄は再び編集可能になり、変更せずに閉じると確認なしで終了した。作業コピーの各22ファイルを複製元と比較し、SSBird.sgpとFarmGameProject.proを含む全ファイルの内容と更新時刻が一致した。Release CTestは145件成功。[復元後の条件](../../local/evidence/ui-fidelity/UIF-06-58/wide-reopened-grid.jpg) · [Repeat 2](../../local/evidence/ui-fidelity/UIF-06-58/narrow-reopened-loop.jpg) · [Resetオフ](../../local/evidence/ui-fidelity/UIF-06-58/narrow-reopened-reset.jpg) · [独立照合](../../local/evidence/ui-fidelity/UIF-06-58/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-58/ctest-release.log)

## 判定

単独試聴資料は累計35／35図を目視した。保存確認の取消し、Noでの破棄、閉鎖後のコンパクト表示、保存版の同一プロセスでの再読込を受入とし、閉鎖後のテンポ表示は修正して受入とした。保留した外観差、過去の未照合項目と原版の生ファイルとの比較は台帳に引き継ぐ。次はUIF-06-59でStyle TrackのSeed比較に使うSegmentと外部Styleを照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース) · [資料台帳](../plans/macos-original-gui-source-register.md)
