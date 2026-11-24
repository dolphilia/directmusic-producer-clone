# UIF-06-63 Style TrackのSeed 777と入力の取消し

## 原版の資料と比較条件

O。図17はSeed 777を指定してPlay From Startで試聴し、MIDIを収録している第4小節。240.00、StylesのStyle1、8小節と、約3.57秒のElapsed／Offsetが見える。本文の初回と再生し直しは同じ8小節の音高列を記録している。図18はEdit Variation Seedに12345を入力した直後で、図19はCancel後に開き直して777全体が選択された状態。原版の保存記録は `psrd` が777／1で他のRIFF内容とStyle1が一致したと記す。本文と3図を調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。リンク先の生SGP・SMFは作業ツリーとGit履歴で見つからず、掲載画像と本文を比較に用いた。[原版の記録](../../legacy/windows/docs/analysis/original-gui/seg-14-style-seed.md#手入力と自動生成) · [図17](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-17-playing-777.jpg) · [図18](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-18-cancelled-value.jpg) · [図19](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-19-after-cancel.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-63/reference.sha256)

L。UIF-06-62のSeed 1／Enable 1の合成Project2を幅ごとに複製した。入力はSegment2の8小節・4/4・240 BPM・Repeat 0と、外部Style1の1 Pattern・PChannel 1・4 Variation。MacはmacOS 15.6.1のReleaseを使用し、子窓を最大化した。1280／900 ptのキャプチャはそれぞれ2560×1656／1800×1656 px。原版図は1280×752 px。900 ptでは1段縮小し、両幅で8小節を表示した。[合成Project2の来歴](ui-fidelity-uif-06-59-2026-11-15.md#原版と比較用入力) · [Seed 1の保存版](ui-fidelity-uif-06-62-2026-11-15.md#収録保存と判定)

## 再生、確定と取消し

L。StylesヘッダーからF11、Seed Variations、Edit Seedを開き、777を入力して1280 ptはReturn、900 ptはOKで確定した。再表示で777全体の選択を確認した。Viewから収録行を表示し、MIDIの保存名を指定して待機、Play From Startで各2回収録した。第4小節のスクリーンショットでは、赤いカーソル、240.00、収録ランプを照合した。1280 ptの第1小節は原版・Macとも左端から約272論理単位で、1小節は約96。Macの採取時点は1280 ptでElapsed／Offset 3.541秒、900 ptで3.520秒だった。[1280 ptの再生](../../local/evidence/ui-fidelity/UIF-06-63/wide-seed-777-1-midplay.jpg) · [900 ptの再生](../../local/evidence/ui-fidelity/UIF-06-63/narrow-seed-777-1-midplay.jpg)

L。再生後に12345を入力した状態を撮影し、1280 ptではCancel、900 ptではEscを押した。いずれもEnableオンのSeed Variationsへ戻り、再表示では777全体が選択された。各幅で取消し後にもう一度演奏した。計6本のSMFは全バイト一致し、音高列は原版本文の `48, 72, 48, 72, 84, 48, 84, 84` と一致した。独立したSMF読取でPPQN 768、250,000 µs／拍、4/4、PChannel 1の第1・第3拍のNote On 16件、各192 tickでのNote Offを確認した。48 kHzの監視では8.000秒・24,576 tickで自然終了し、収録欠落は0。収録終了後はファイル名欄が空になり、Play From Startが戻った。[12345入力中](../../local/evidence/ui-fidelity/UIF-06-63/wide-pending-12345.txt) · [取消し後の全選択](../../local/evidence/ui-fidelity/UIF-06-63/wide-after-cancel.jpg) · [900 ptの終了](../../local/evidence/ui-fidelity/UIF-06-63/narrow-after-cancel-ended.txt) · [SMFと監視の照合](../../local/evidence/ui-fidelity/UIF-06-63/verification.json)

## タブの修正と保存

L。修正前のSeed Variationsは両幅で「Seed…」と表示されていた。原版の約94 pxに合わせ、このタブの論理幅を48から94 ptにした。修正後のReleaseを1280／900 ptで起動し、Track Group Assignment、Flags、Seed Variationsの表示と、左矢印でFlags、右矢印でSeed Variationsへ戻ることを照合した。両幅で12345を取り消して777の選択を再確認し、再収録の2本は修正前の6本と全バイト一致した。Releaseを再ビルドし、CTest 145件すべて成功した。[タブ幅の実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L206) · [修正前](../../local/evidence/ui-fidelity/UIF-06-63/wide-before-cancel-properties.jpg) · [修正後の1280 pt](../../local/evidence/ui-fidelity/UIF-06-63/tab-wide-properties.jpg) · [修正後の900 pt](../../local/evidence/ui-fidelity/UIF-06-63/tab-narrow-properties.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-63/ctest-release.log)

L。各幅でSegmentとProjectを保存した。SGPはSeed 1の複製元から `psrd` のSeed値だけが777へ変わり、Enable 1を保持した。取消し前後のSGPは全バイト一致し、PROの差はSegment2の `filh` にある更新時刻のみ。Style1.stp、Chordmap1.cdp、Segment1.sgpは複製元と全バイト一致した。タブ修正の追試では、保存版を別プロセスで開いて両幅の取消し後に演奏し、各5ファイルが元の複製と全バイト一致した。[保存と再試験の照合](../../local/evidence/ui-fidelity/UIF-06-63/verification.json)

## 判定と次のケース

図17〜19を目視（累計19／36）。両幅で777の反復再生、12345の取消し、777の全選択と保存値、Seed Variationsの全ラベル表示を修正して受入。タイトルバーの高さと色、収録中のDiscard MIDI Take、Chord行の灰色には原版との外観差が残る。原版の生SGP・SMF、異なるPattern構成の選択順、再読込直後の設定操作を挟まない再生、実音・物理MIDIは保留。次は図20〜24で自動生成・試聴・Enableを入れ直した場合の値の保持を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース) · [資料台帳](../plans/macos-original-gui-source-register.md)
