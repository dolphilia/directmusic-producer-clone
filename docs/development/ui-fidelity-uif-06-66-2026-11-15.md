# UIF-06-66 別起動後にEnableを入れ直したときのSeed 1

## 原版の資料と比較条件

O。図28は別起動後の試聴を終えてEnableを外した状態。Enableに点線枠が残り、Generate New SeedとEdit Seedは灰色。図29はEnableを入れ直した後のEdit Variation Seedで、1全体が選択されている。図30は再試聴の第4小節で、Tempo 240.00、録音ランプ、Elapsed／Offset 3.610秒が見える。原版本文では、Edit SeedをCancelで閉じてからの収録2回が再起動前のSeed 1と一致した。本文と3図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容とSHA-256が一致した。リンク先の生SMFとSGPは作業ツリーとGit履歴で見つからず、掲載画像と本文を使った。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-style-seed.md#別起動と同じプロセスでの-project-再読込) · [図28](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-28-reapply-off.jpg) · [図29](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-29-reapply-one.jpg) · [図30](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-30-reapply-play.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-66/reference.sha256)

L。UIF-06-65の合成Project2と起動設定を幅ごとに複製し、設定の作業パスを複製先に合わせた。macOS 15.6.1のReleaseを別プロセスで起動し、`last-project` からProject2を復元した。Treeを右矢印で開いてSegment2.sgpを選び、子窓を最大化した。Segment2は8小節、4/4、240 BPM、Repeat 0。通常幅1280 ptと狭幅900 pt（画像2560×1656／1800×1656 px）で、Wave/MIDI Export Toolbarを表示し、切替前に1回試聴して8.000秒で自然終了させた。[別起動直後の照合](ui-fidelity-uif-06-65-2026-11-15.md#別起動直後の演奏と保存) · [切替前の画面](../../local/evidence/ui-fidelity/UIF-06-66/wide-before-toggle.txt)

## Enableと保存前の状態

L。StylesヘッダーのF11からSeed Variationsを開き、1280 ptはクリック、900 ptはTabとSpaceでEnableを外した。両幅でEnableに点線枠が残り、2ボタンは灰色になった。無効な2ボタンの位置をクリックしても、同じPropertiesが残った。Enableをクリックしてオンへ戻すと両ボタンが有効になり、Edit Seedで1全体を選択した。両幅でCancelを押して閉じた。[1280 ptのオフ](../../local/evidence/ui-fidelity/UIF-06-66/wide-enable-off.jpg) · [無効ボタンへのクリック](../../local/evidence/ui-fidelity/UIF-06-66/narrow-disabled-clicks.txt) · [オンへ戻した直後](../../local/evidence/ui-fidelity/UIF-06-66/narrow-enable-on.jpg) · [1の全選択](../../local/evidence/ui-fidelity/UIF-06-66/narrow-seed-one.txt)

L。オフの間はTreeのProject2とSegment2.sgpに未保存マークが付いた。オンへ戻すとマークが消え、EditメニューにはUndo Style Track Seedが残った。Mac版は編集中と保存済みのバイト列で未保存状態を判定する。切替前・オフ・オン・終了前に採取した各5ファイルの内容と更新時刻は複製元と一致し、ディスク上の `psrd` はSeed 1／Enable 1、Style1.stpとProject参照も一致した。次の図31にあるProjectを閉じる際の保存確認はUIF-06-67で照合する。[未保存マークのあるTree](../../local/evidence/ui-fidelity/UIF-06-66/wide-off-project.txt) · [オンへ戻したTree](../../local/evidence/ui-fidelity/UIF-06-66/wide-on-project.txt) · [Undoメニュー](../../local/evidence/ui-fidelity/UIF-06-66/narrow-undo-menu.txt) · [ファイルの照合](../../local/evidence/ui-fidelity/UIF-06-66/verification.json)

## 収録と判定

L。オンへ戻してから各幅で2回収録し、4本はUIF-06-65の固定Seed出力と全バイト一致した。原版記録の8小節の音高列 `72, 84, 84, 60, 72, 60, 48, 84` とも一致した。SMFはPPQN 768、250,000 µs／拍、4/4、PChannel 1。第1・第3拍のNote Onは16件で各192 tick後にNote Off。第4小節の画像では赤いカーソルと収録ランプを確認し、Elapsed／Offsetは1280 ptで3.520秒、900 ptで3.509秒だった。48 kHzの監視で8.000秒・24,576 tickの自然終了と収録欠落0を確認した。両プロセスともFileから通常終了し、Release CTestは145件すべて成功した。[第4小節の収録](../../local/evidence/ui-fidelity/UIF-06-66/wide-reapply-1-midplay.jpg) · [SMFと監視の照合](../../local/evidence/ui-fidelity/UIF-06-66/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-66/ctest-release.log)

図28〜30を目視（累計30／36）。Enableのフォーカスと無効化、1の全選択、Cancel後の収録を既存の実装で確認し、受入。タイトルバー・収録行・Chord行の外観差、原版の生SGP・SMFとの直接比較、実音・物理MIDIは保留。次は図31〜33で変更の破棄、同じプロセスでの再読込と設定変更前の試聴を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース) · [資料台帳](../plans/macos-original-gui-source-register.md)
