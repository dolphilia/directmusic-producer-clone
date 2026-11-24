# UIF-05-07 Band0のInstrumentメニューからOrgan 1を適用する

## 原版の観測

O。DirectMusic Producer 5.3.0.900の2枚を目視した。Piano 1のボタンからOrganを開くと、先頭のGSの右にサブメニュー矢印があり、区切りの下にOrgan 1、Organ 2、Organ 3、Church Org.1、Reed Organ、Accordion Fr、Harmonica、Bandoneonが並ぶ。Organ 1を選ぶとInstrumentボタンの左に音色名、右に `GM (0, 0, 16)`。Vol 92とPan R29はチェック付きのまま残る。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#パン音量と-organ-1) · [Organの子メニュー](../../legacy/windows/docs/analysis/original-gui/figures/timed-69-organ-options.jpg) · [適用後](../../legacy/windows/docs/analysis/original-gui/figures/timed-70-organ-applied.jpg)

## macOS Release版の修正と照合

L。UIF-05-06で照合した同じBand StudyとSegment1を3組に複製した。macOS 15.6.1、Retina 2×、Band0を最大化。修正前も矢印キーでOrgan 1を適用すると `GM (0, 0, 16)` に変わり、Pan・Volと両チェックを保持した。Instrumentボタンの音色名は中央寄せで、楽器カテゴリのGSとGM音色の間には区切りがなかった。[修正前の適用](../../local/evidence/ui-fidelity/UIF-05-07/baseline-after-keys.jpg)

音色名を左寄せにし、楽器メニューと子メニューにProducer共通のメニュー描画を適用した。GSを持つカテゴリではGSとGM音色を区切る。Releaseでリンクしたメニュー生成コードを列挙し、OrganのGS、区切り、8音色の順序とGMパッチ16〜23を原版画像と照合した。Computer Useの画面採取は浮動メニューを含まなかったため、メニューの描画寸法と各行の見た目は画像で照合できていない。[メニュー生成](../../apps/desktop/src/editors/BandInstruments.cpp) · [順序の照合](../../local/evidence/ui-fidelity/UIF-05-07/menu.log)

1280／900 ptとも、Piano 1ボタンをクリックし、下矢印3回と右矢印でOrgan、下矢印とReturnでOrgan 1を選んだ。PropertiesとBand一覧でOrgan 1、Propertiesで `GM (0, 0, 16)`、Pan R29、Vol 92、両チェックを確認した。1280 ptではEscでPiano 1のままPropertiesへ戻ることと、Band一覧からのUndo・RedoでPiano 1／Organ 1に切り替わることも確認した。[適用直後](../../local/evidence/ui-fidelity/UIF-05-07/main-applied.jpg) · [1280 ptのBand一覧](../../local/evidence/ui-fidelity/UIF-05-07/main-saved.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-07/ax.json)

保存後は両幅とも別プロセスで開き直し、Organ 1、GMパッチ、PanとVol、両チェックを確認した。両幅のSGPは全バイト一致し、入力との差は `bins` のパッチ値0→16の1バイト。保存PChannel 0、Pan／Vol 92、フラグ `0x1163`、Bandイベントの論理2304・実2303 ticksと3組のPROを保持した。Release CTestは145件成功。[900 ptの再読込](../../local/evidence/ui-fidelity/UIF-05-07/narrow-reopened.jpg) · [独立照合](../../local/evidence/ui-fidelity/UIF-05-07/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-07/ctest-release.log)

Organの項目順、音色選択、保存と復元を修正して受入。MacではEscで楽器メニュー全体が閉じる。原版で階層ごとにEscで戻る記録はPianoの経路にあり、Organでの段階的な戻り方は未観測。再生、録音、聴取は今回の照合に含めていない。[原版のPianoメニュー操作](../../legacy/windows/docs/analysis/original-gui/seg-06-sequence-parts.md)
