# UIF-06-70 空のChordセルと挿入直後のProperties

## 原版の資料と比較入力

O。図36ではChord行の第2小節第2拍を右クリックすると、その1拍が黒くなり、行の他の拍は淡黄色。メニューではInsertが有効で、DeleteとHide from Chord Rhythmが灰色。図37ではInsert直後に391×200 pxのモデルレスChord Propertiesが開き、Chord/ScaleとChord Inversionの2タブ、2C、名前M、選択済みのSharps、上から4・3・2・1のChord鍵盤とScale鍵盤が見える。本文と2図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容とSHA-256が一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md#追加と拍単位の挿入) · [図36](../../legacy/windows/docs/analysis/original-gui/figures/harm-36-chord-empty-menu.jpg) · [図37](../../legacy/windows/docs/analysis/original-gui/figures/harm-37-chord-insert.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-70/reference.sha256)

L・I。原版の凍結素材と生SGPが作業ツリーとGit履歴に見つからなかったため、UIF-06-69で和声3トラックを保存した合成Project2を幅ごとに複製した。macOS 15.6.1のReleaseで、1280／900 pt、子窓最大化、Sequence 3行を折り畳んだ停止中のSegment1を使った。第1小節の幅は1280 ptで150 pt、900 ptで76.8 pt。初期Propertiesの寸法は原版の96 DPIでの画素数をMacの論理ptに対応させた。修正前は空セルにInsertの項目が現れず、ダブルクリックで開いたChord Propertiesは6タブ、391×246 ptだった。[前ケースの入力と保存](ui-fidelity-uif-06-69-2026-11-15.md#保存と判定) · [修正前の右クリック](../../local/evidence/ui-fidelity/UIF-06-70/baseline-empty-menu.txt) · [修正前のProperties](../../local/evidence/ui-fidelity/UIF-06-70/baseline-properties.jpg)

## 空セルとProperties

L。通常のChord行の空セルに、拍先頭から次の拍までの黒い選択と淡黄色の行背景を描き、クリック位置に従来の共通描画を使ったChord専用メニューを表示した。両幅でInsert、Add Track(s)...、Propertiesが有効で、DeleteとHide from Chord Rhythmは灰色。Escで閉じると位置は2:2:0のままで、Treeに未保存マークは付かず、直後のSegment1.sgpは入力と全バイト一致した。同じ位置でもう一度メニューを開いてInsertを選ぶと1件が挿入され、Propertiesを閉じると拍先頭に白字の `2CM` が見えた。[空の拍セルのメニュー](../../local/evidence/ui-fidelity/UIF-06-70/wide-empty-menu-detail.jpg) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-06-70/narrow-empty-menu-detail.jpg) · [900 ptの挿入直後の拍セル](../../local/evidence/ui-fidelity/UIF-06-70/narrow-inserted-detail.jpg) · [メニューの実装](../../apps/desktop/src/editors/Timeline.cpp#L7592)

L。イベントを選んだときのPropertiesを2タブにし、4段のChord／Scale鍵盤、ルートスピン、名前、Sharps／Flatsを391×200 ptのモデルレスウィンドウ内に収めた。両幅でInsert直後にChord/Scaleが開き、2C、M、Sharpsオンと4段すべての鍵盤を確認した。Macの既存の詳細入力欄はChord/Scaleの下方からスクロールで開けるようにした。[1280 ptの挿入直後](../../local/evidence/ui-fidelity/UIF-06-70/wide-inserted-properties.jpg) · [900 ptの挿入直後](../../local/evidence/ui-fidelity/UIF-06-70/narrow-inserted-properties.jpg) · [タブの実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L3951)

## 保存・別起動と判定

L。独立したRIFF読取で、`cord/crdb` が1件、名前M、3840 tick、0起点で小節1・拍1、グループ1を確認した。Macの初期SubChordは全4段でroot 12・Chord Pattern `0x91`、レベルのマスクは1、2、4、8。Track Key、空のChordmap、Signpostを含む他の8トラックとトラック一覧以外のチャンクは入力と全バイト一致した。Segment2.sgpも全バイト一致し、Project2.proではSegment1の参照の時刻とサイズだけ更新された。両幅の最終Segment1.sgpは全バイト一致した。別プロセスで直前のProjectを復元し、同じ拍を選んでF11を押すと2C・M・Sharpsと4段の鍵盤が戻った。Release CTestは145件すべて成功。[独立した保存値とプロセスの照合](../../local/evidence/ui-fidelity/UIF-06-70/verification.json) · [別起動後のProperties](../../local/evidence/ui-fidelity/UIF-06-70/narrow-reopened-properties.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-70/ctest-release.log)

図36・37を個別に目視し、累計4／22。空セルの1拍選択と挿入操作、初期Propertiesの主要表示、保存と再読込は修正して受入。原版ではDelete Track(s)が有効で、Macでは灰色。緑の試聴ボタンと各段の補助ボタン、鍵盤の配色・細部、タイトルバー、詳細欄を収めるためのスクロールバー、行見出しのKey表示は外観・操作差として保留。原版生SGPでの挿入直後の全バイト比較も保留。[資料台帳](../plans/macos-original-gui-source-register.md)
