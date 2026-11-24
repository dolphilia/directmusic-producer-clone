# UIF-02-01 Project Treeのファイル行と文書行

2026-11-12（日本時間）。Segmentのファイル行と、その直下の文書行を対象に、行の描画とProperties・Transportの選択先を照合した。行の寸法と選択対象をReleaseで受け入れた。アイコンの細部とファイルPropertiesのレイアウトには近似が残る。

## 原版資料と合格条件

SEG-15の本文と掲載36枚を本文順に確認した。全体の目視には3枚の一覧画像を使い、今回の対象である `multi-15`、`multi-16`、`multi-17` は個別に拡大して照合した。本文の外部 `work/` ログと保存物は今回のcheckoutで検証していない。掲載画像ごとの状態と後続ケースへの割当は末尾に記す。[SEG-15](../../legacy/windows/docs/analysis/original-gui/seg-15-multiple-documents.md) · [一覧1](../../local/evidence/ui-fidelity/UIF-02-01/original-contact-1.jpg) · [一覧2](../../local/evidence/ui-fidelity/UIF-02-01/original-contact-2.jpg) · [一覧3](../../local/evidence/ui-fidelity/UIF-02-01/original-contact-3.jpg) · [本文と36画像のSHA-256](../../local/evidence/ui-fidelity/UIF-02-01/original-figures.sha256)

原版ではSSBird.sgpのファイル行にDesign／Runtimeの2タブを持つSegment File Propertiesが対応する。DesignにはFile、Created、Modified、Sizeがある。直下のSSBirdを単一選択すると、PropertiesとTransportはSSBirdになり、編集中のBGDawnはそのまま残る。再生ボタンの状態変化も記録されているが、原版の出力音は採取されていない。以上は原版の操作記録（O）。Runtimeページの内側はこの3枚では未観測。[ファイル行のProperties](../../legacy/windows/docs/analysis/original-gui/figures/multi-15-expand-ssbird.jpg) · [文書行とTransport](../../legacy/windows/docs/analysis/original-gui/figures/multi-16-ssbird-transport.jpg) · [編集窓を保った再生](../../legacy/windows/docs/analysis/original-gui/figures/multi-17-play-ssbird.jpg)

Treeの原版画像から、行の間隔は約16 px、階層ごとの字下げは約19 px、展開枠は約9×9 pxと読める。接続線は点線で、Segmentのファイル行と文書行には同系統の色付きアイコンがある。選択背景はラベル付近に収まり、Tree全幅には延びない。JPEGの境界には1 px程度の判読幅がある（O）。MacはRetinaの2 pxを1 ptに換算し、これらの寸法を±2論理単位の目安で比べる。

今回の合格条件は、ファイル行と文書行を識別できる描画、F11でそれぞれに対応するPropertiesが開くこと、文書行の単一選択でTransportが切り替わること、編集中のSegment1を保持すること。展開・折り畳み、下矢印による文書行への移動、900 ptでの到達も確認する。

## 変更前と実装

UIF-01-02のReleaseでは行高20 pt、字下げ24 pt。アイコンはなく、接続線は実線で、選択背景は行の残り幅を埋めた。Segment2.sgpのファイル行を選んでF11を押すと、Segment1 Segment Propertiesが開いた。文書行の単一選択によるTransportの変更は既に成立していた（L）。[変更前のファイル行](../../local/evidence/ui-fidelity/UIF-02-01/before-file-selected.jpg) · [変更前のF11](../../local/evidence/ui-fidelity/UIF-02-01/before-file-f11.jpg) · [変更前の文書行](../../local/evidence/ui-fidelity/UIF-02-01/before-logical.jpg) · [変更前のRelease](../../local/evidence/ui-fidelity/UIF-02-01/before-release.sha256)

既存のJUCE TreeViewの入力とアクセシビリティを利用し、ProjectItemの行高16 pt、字下げ19 pt、9×9 ptの展開枠、点線の分岐、ラベル幅の選択背景を描画した。ProjectとSegmentのアイコンを描き起こした（I）。Treeにフォーカスがある選択は青地と白文字、フォーカス外は灰色と黒文字にする。フォーカス変化でも再描画する。共通の行寸法はProject Tree全体に適用される。他の文書種別のアイコンと操作の照合は各専用ケースで進める。[Treeと行描画](../../apps/desktop/src/Main.cpp)

Segmentのファイル行に専用Propertiesの対象を持たせ、F11と既存の右クリックPropertiesの経路へ接続した。Designのパス・作成日時・更新日時・サイズはホストのファイル情報から表示する。Runtimeの表示パスはProjectに保存されたrdir／rnamから組み立て、既存の参照解決で実在を確認できた場合にメタデータを表示する。欠落時は日時とサイズを `<Unknown>` とする（I）。この欠落表示はContainer資料の表示も参考にしたが、Segment Runtimeページの原版照合は保留する。[Propertiesの実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [Containerの資料](../../legacy/windows/docs/analysis/original-gui/ui-11-container-editing.md)

## 比較条件とReleaseの結果

macOS 15.6.1、Apple Silicon、Retina 2×。UIF-01-01から引き継いだ合成Projectを今回の入力フォルダーへコピーし、2本のSegmentは4/4・20小節、Segment1のPChannel 10を展開した。原版のFarm素材とは文書名・文書数が異なるため、ファイル行→文書行と、編集対象／Properties／Transportの関係を対応させた（I）。通常幅は1280 pt、狭い幅は900 pt。主画面の画像は2560×1656 px／1800×1656 px。ファイルProperties単独の画像は820×820 pxで、410 pt幅の既存浮動窓を用いる。[初期設定](../../local/evidence/ui-fidelity/UIF-02-01/initial.settings) · [実行後の設定](../../local/evidence/ui-fidelity/UIF-02-01/verified.settings) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-02-01/input.sha256)

同一識別子を持つ比較用アプリが複数残っていたため、最終確認ではReleaseをコピーし、検証用のアプリ名とBundle Identifierを設定してad-hoc署名した。製品ソースのBundle Identifierは変更していない。両実行ファイルの署名を一時コピーから除去して比較すると、差は `__LINKEDIT` の仮想サイズにある1バイトだけで、そのヘッダー欄を正規化した比較は一致した。以下の最終画像と操作はこの検証用コピーから採取した。[両実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-02-01/after-release.sha256) · [署名に伴う差の検証](../../local/evidence/ui-fidelity/UIF-02-01/signature-check.json) · [変更ソースのSHA-256](../../local/evidence/ui-fidelity/UIF-02-01/after-sources.sha256)

| 照合項目 | 変更前 | 変更後の結果（L） |
| --- | --- | --- |
| 行高・字下げ | 20 pt・24 pt | 16 pt・19 pt。2×画像でも隣接行の間隔32 px、階層の差38 px。 |
| 展開枠・接続線 | 約10 ptの枠・実線 | 9 ptの枠と＋／−、点線。左右キーで同じファイル行を選んだまま子行を開閉した。 |
| 選択範囲 | 行の右端まで青色 | ラベル幅の青地・白文字と点線枠。展開記号・アイコンは白背景に残る。 |
| Segment2.sgpを選択→F11 | Segment1 Segment Properties | Segment2.sgp Segment File Properties。DesignにSegment2.sgpのパスと354 bytes、日時を表示。[Design](../../local/evidence/ui-fidelity/UIF-02-01/after-design.jpg) |
| Runtimeタブ | 専用ページなし | `../RuntimeFiles/Segment2.sgt` と、欠落したファイルの日時・サイズの `<Unknown>` を表示。これはMac側の設計として確認。[Runtime](../../local/evidence/ui-fidelity/UIF-02-01/after-runtime.jpg) |
| ファイル行→下矢印で文書行 | Transportの変更は既存動作 | TransportがSegment1からSegment2になり、親タイトルはSegment1を保持。Segment2の子窓は開かない。[文書行](../../local/evidence/ui-fidelity/UIF-02-01/after-logical.jpg) |
| 文書行→F11 | Segmentのページ | Segment2 Segment PropertiesのSegment／Loop／Info／Boundaryを表示。[文書のProperties](../../local/evidence/ui-fidelity/UIF-02-01/after-logical-f11.jpg) |
| 900 ptでの操作 | 今回の変更前は1280 ptで採取 | ファイル行と文書行を選べ、F11でファイルPropertiesを開閉した。ラベルが表示範囲に収まる。[ファイル行](../../local/evidence/ui-fidelity/UIF-02-01/900-file-selected.jpg) · [文書行](../../local/evidence/ui-fidelity/UIF-02-01/900-logical.jpg) |

1280 ptへ戻した状態でもファイル行のラベル幅の選択とPropertiesを確認した。ファイル行を再選択しても直前のTransportのSegment2を保持した。初回のファイル行選択ではTransportはSegment1を保持している。浮動Propertiesの閉鎖後にファイル行と文書行を選び直して照合した。開いたシートのまま両行を往復する追従は未検証。[同じ幅の変更後](../../local/evidence/ui-fidelity/UIF-02-01/after-file-maximised.jpg) · [画面状態と開閉の記録](../../local/evidence/ui-fidelity/UIF-02-01/accessibility.json)

Releaseのコンパイルは成功し、CTestは144件成功した。通常終了後、入力のProjectと2本のSegmentは採取前のSHA-256と一致した。今回の選択操作では文書を書き換えていない。GUI上の再生開始、callback、WAV／SMF、別起動での演奏はこのケースの未検証項目として記録する。[CTest](../../local/evidence/ui-fidelity/UIF-02-01/ctest-release.log) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-02-01/input.sha256)

## 判定と次のケース

**UIF-02-01は、行の寸法・選択とProperties／Transportの対象を受入。** アイコンの色・細部、青色と文字のラスタライズ、浮動窓の余白、Designの細かな配置・日付書式は根拠付き近似とする。Runtime内側の原版一致、シートを開いたままの追従、右クリックからの実操作、ダブルクリック・ドラッグ、他の文書種別、長いラベルとTreeスクロールは後続の照合へ残す。

次は **UIF-02-02 Timeline横スクロールバー**。SEG-02・03の先頭→途中→右端→右端で縮小を同じ条件で再現し、矢印・溝・つまみの形と入力、ヘッダー・鍵盤の固定、終端を照合する。[次の原版資料](../../legacy/windows/docs/analysis/original-gui/seg-02-03-viewport.md)

## SEG-15の画像確認

以下はすべて原版操作の掲載画像（O）。今回の受入はTreeの3枚に対応する。残りは状態の読取りと後続ケースへの割当までで、Macの受入件数へ加えない。

| 画像ID | 読み取った状態 | 照合先 |
| --- | --- | --- |
| multi-09-tiled.jpg | Tile Horizontally 後。上段が BGPredawn、下段が BGDawn | UIF-07の複数文書とProperties |
| multi-11-script-properties.jpg | 上段の Script 項目と Script Routine Properties | UIF-07の複数文書とProperties |
| multi-12-trigger-properties.jpg | 下段へ切替直後。Segment Trigger Track Properties とグループ1 | UIF-07の複数文書とProperties |
| multi-13-trigger-item.jpg | 下段の同じ項目を再選択。SSBird の参照と時刻 | UIF-07の複数文書とProperties |
| multi-15-expand-ssbird.jpg | SSBird.sgp のファイル側の Properties | UIF-02-01 |
| multi-16-ssbird-transport.jpg | SSBird の文書ノード選択。アクティブな BGDawn と Transport の SSBird が同時に見える | UIF-02-01 |
| multi-17-play-ssbird.jpg | SSBird の再生中。編集面は上下の背景 Segment | UIF-02-01の再生対象の補足、演奏は後続 |
| multi-22-script-clipboard-menu.jpg | Trigger をコピーした状態の Script 行。Paste は灰色 | UIF-03／07の文書別ClipboardとUndo |
| multi-25-source-tempo-insert.jpg | 下段の Tempo に挿入。120.00 BPM と3:1:0 | UIF-03／07の文書別ClipboardとUndo |
| multi-29-target-tempo-paste-menu.jpg | 上段の Tempo にフォーカスを移すと Paste が有効 | UIF-03／07の文書別ClipboardとUndo |
| multi-30-tempo-paste-submenu.jpg | Paste の Merge と Overwrite | UIF-03／07の文書別ClipboardとUndo |
| multi-31-tempo-merge.jpg | Merge 後。上段の第4小節と下段の第3小節に120.00 | UIF-03／07の文書別ClipboardとUndo |
| multi-33-source-undo-menu.jpg | 下段がアクティブなときの Edit メニュー | UIF-03／07の文書別ClipboardとUndo |
| multi-34-undo-source.jpg | 下段で Undo。上段には貼り付け結果が残る | UIF-03／07の文書別ClipboardとUndo |
| multi-36-undo-target.jpg | 上段でも Undo。両方の試験項目が消える | UIF-03／07の文書別ClipboardとUndo |
| multi-38-redo-source.jpg | 下段で Redo。第3小節だけに120.00 | UIF-03／07の文書別ClipboardとUndo |
| multi-40-redo-target.jpg | 上段でも Redo。各文書の項目が復元される | UIF-03／07の文書別ClipboardとUndo |
| multi-43-restore-dawn-tempo.jpg | 上段を保存したあと、下段を試験前の状態へ戻す | UIF-03／07の文書別ClipboardとUndo |
| multi-45-rename-inline.jpg | SSBird 文書ノードで F2 を押したときの編集枠 | UIF-03／06／07の改名と編集窓 |
| multi-48-ssbird-name-properties.jpg | 変更前の SSBird Segment Properties | UIF-03／06／07の改名と編集窓 |
| multi-54-name-commit.jpg | Name 確定直後。Tree、Transport、Timeline に SSBirdCheck | UIF-03／06／07の改名と編集窓 |
| multi-55-renamed-trigger-reference.jpg | 同じトリガーの参照欄と時刻 | UIF-03／06／07の改名と編集窓 |
| multi-58-script-designer.jpg | FarmMusic の Script Designer を開く。Transport は BGDawn | UIF-03／06／07の改名と編集窓 |
| multi-59-return-after-script.jpg | Script Designer を閉じたあと。下段の BGDawn がアクティブ | UIF-03／06／07の改名と編集窓 |
| multi-61-style-designer.jpg | FarmGame Style Designer が別の子ウィンドウとして開く | UIF-03／06／07の改名と編集窓 |
| multi-64-style-properties.jpg | 変更前の FarmGame Style Properties | UIF-03／06／07の改名と編集窓 |
| multi-67-shared-style-renamed.jpg | 共有 Style の Name 確定後。上下の Styles 行に新しい名前 | UIF-03／06／07の改名と編集窓 |
| multi-70-close-project-prompt.jpg | 最初の保存確認。FarmGame.stp | UIF-01／09の保存・終了・別起動 |
| multi-71-discard-style.jpg | FarmGame.stp を No で閉じた次の確認。BGPredawn.sgp | UIF-01／09の保存・終了・別起動 |
| multi-72-discard-predawn-after-save.jpg | BGPredawn.sgp を No で閉じた次の確認。BGDawn.sgp | UIF-01／09の保存・終了・別起動 |
| multi-73-discard-dawn.jpg | BGDawn.sgp を No で閉じた次の確認。SSBird.sgp | UIF-01／09の保存・終了・別起動 |
| multi-75-restarted.jpg | Project を閉じた状態から再起動。空の作業領域 | UIF-01／09の保存・終了・別起動 |
| multi-76-reopen-mru-menu.jpg | 再起動後の File メニューに FarmGameProject.pro | UIF-01／09の保存・終了・別起動 |
| multi-79-dawn-after.jpg | 再読込した BGDawn。SSBird、FarmGame、第3小節の Tempo は空 | UIF-01／09の保存・終了・別起動 |
| multi-80-predawn-after.jpg | 再読込した BGPredawn。第4小節の120.00と FarmGame | UIF-01／09の保存・終了・別起動 |
| multi-85-ready-audiopath.jpg | 試験前の BGPredawn に戻した作業用 Project。次に開く APFarm.aup がツリー先頭に見える | UIF-07のAudioPathへの引継ぎ |
