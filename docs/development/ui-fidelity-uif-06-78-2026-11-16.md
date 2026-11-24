# UIF-06-78 Chordmap Track PropertiesのGroupとFlags

## 原版と比較入力

O。図23はChordmapの見出しからF11で開いた391×200 pxのモデルレス。`Track Group Assignment` と `Flags` の2タブがあり、Groupは8列×4行で1〜32、1だけがオン。図24ではPlaybackの `Enable Control` にチェックと点線のフォーカスがあり、`Audition (Design) Only` はオンにできる外観で未選択。`Transition: Use settings from` も文字が黒く、配下の選択肢は灰色。本文と2枚を読み、SHA-256を調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#chordmap-の空行と参照セル) · [図23](../../legacy/windows/docs/analysis/original-gui/figures/harm-23-map-track-group.jpg) · [図24](../../legacy/windows/docs/analysis/original-gui/figures/harm-24-map-track-flags.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-78/reference.sha256)

L。UIF-06-77の参照未割当のProject2を複製し、macOS 15.6.1のRelease、1280／900 pt、子窓最大化、停止中のSegment1で比較した。変更前は幅410 ptのモデルレスで、Groupは数値欄、Flagsは `Enable Control` のYes／Noのみだった。[比較入力](ui-fidelity-uif-06-77-2026-11-16.md#保存値と判定) · [変更前のGroup](../../local/evidence/ui-fidelity/UIF-06-78/baseline-group.jpg) · [変更前のFlags](../../local/evidence/ui-fidelity/UIF-06-78/baseline-flags.jpg)

## タブと選択の切り替え

L。トラック用の既存パネルを使い、見出しとF11で391×200 ptのモデルレスを表示した。グループのチェック1〜32を8列×4行に並べ、両幅でGroup 1だけオンだった。FlagsではPlayback、Control、Compose、Transitionの枠を表示し、マウスで開くと `Enable Control` にフォーカスが移った。`Enable Control` はオン、`Enable Play` と `Send Notifications` は灰色でオフ、`Audition (Design) Only` もオフだった。900 ptではGroupのタブ見出しをフォーカスして左右キーで往復し、フォーカスがタブ見出しを追うことを確認した。[1280 ptのGroup](../../local/evidence/ui-fidelity/UIF-06-78/wide-group.jpg) · [900 ptのGroup](../../local/evidence/ui-fidelity/UIF-06-78/narrow-keyboard-group.jpg) · [900 ptのFlags](../../local/evidence/ui-fidelity/UIF-06-78/narrow-flags.jpg) · [パネルの実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L2260)

L。両幅で第1小節を選ぶと `Empty` のセルが黒くなり、F11で `Chordmap` タブ1枚と空白の参照欄を確認した。1280 ptではWindowメニューからSegmentを前面に出してセルを選んだ。選択後もViewのPropertiesはオンで、F11で閉じて再表示するとセル側の画面が出た。共通パネルのChord側に戻ると従来どおり3タブがあり、`Enable Control` と `Send Notifications` はオン、Keyは `Db` と1フラットだった。[1280 ptのヘッダー選択](../../local/evidence/ui-fidelity/UIF-06-78/wide-editor-in-front-detail.png) · [セル選択後のView](../../local/evidence/ui-fidelity/UIF-06-78/wide-view-menu.txt) · [900 ptのセル](../../local/evidence/ui-fidelity/UIF-06-78/narrow-cell-detail.png) · [900 ptの空欄](../../local/evidence/ui-fidelity/UIF-06-78/narrow-reference.jpg) · [Chord側のFlags](../../local/evidence/ui-fidelity/UIF-06-78/wide-chord-flags.jpg) · [Chord側のKey](../../local/evidence/ui-fidelity/UIF-06-78/wide-chord-key.jpg)

## 保存値と判定

L・I。閲覧用の両幅ではProject2.proと2本のSGPの全バイト・更新時刻が作業前と一致した。編集用の別コピーではGroup 2を加え、Flagsの `Enable Control` をSpaceでオフにし、保存と別プロセスでの復元を確認した。独立RIFF照合でSegment1.sgpの差は `trkh` のグループマスク1→3と `trkx` の `0x38`→`0x30` の各1バイトだった。対象外のビット、時刻0の空参照と他トラックは保存データに残った。Release CTestは145件すべて成功した。[保存したGroup](../../local/evidence/ui-fidelity/UIF-06-78/edit-restored-group.jpg) · [保存したFlags](../../local/evidence/ui-fidelity/UIF-06-78/edit-restored-flags.jpg) · [RIFF・画面・PIDの照合](../../local/evidence/ui-fidelity/UIF-06-78/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-78/ctest-release.log) · [SDKのTrack Extras](https://learn.microsoft.com/en-us/previous-versions/ms808211%28v%3Dmsdn.10%29)

図23・24を目視し、資料の累計7／31。見出しからの2タブ、Group欄、Flagsの初期値とフォーカス、空参照への復帰、閲覧時の保存値保持を修正して受入。原版で有効な `Audition (Design) Only` とTransitionの親チェックはMacでは灰色表示。設計用／実行用ファイルと遷移での意味の照合を含め、これらの編集、モデルレスとTimelineの同時前面表示、原版生SGPとの比較、文字や枠の細部は保留とした。[Flagsの同梱Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/flagstab.htm) · [資料台帳](../plans/macos-original-gui-source-register.md)
