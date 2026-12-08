# HALion音色参照の点検と再リンク

2026-12-08。macOS 15.8.3 arm64、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。**表示 → HALion 音色参照…** でProjectの音色参照を文書、Band、PChannel別に点検できる。工場音色はMediaBayのURIと名前・ライブラリを再生準備と同じ規則で照合する。SonicのGM音色は番号、保存名、Projectの登録状態を表示する。[利用ガイド](../guides/halion/save-export.md#欠落した音色を探して再リンクする) · [参照点検と再リンクの実装](../../apps/desktop/src/editors/HalionReferenceAudit.cpp)

フォルダ検索は別スレッドでサブフォルダをたどり、元のファイル名と互換性が合う単体Programを候補に表示する。改名したファイルも個別に指定できる。複数行を選び、適用した時点で文書の版と候補ファイルを再確認してから全編集を反映する。Undoは文書単位。[画面実装](../../apps/desktop/src/editors/HalionReferenceWindow_mac.mm)

## 通常Releaseの照合

既存の検証用Projectを複製し、旧パスの単体Programを使えない状態にした。互換の同名ファイルを **Recovery/A** と **Recovery/B** に置き、別製品の同名ファイルも対照として置いた。参照一覧には同じ欠落を持つ別Bandと、存在しない工場ライブラリを参照するBandを加えた。

- **HALion 7。** 画面で単体Programと工場ライブラリの欠落を確認した。検索で互換のAとBが並び、Bの選択を取り消すとProject、Segment、2件のBandはすべて元とバイト一致した。再度Bを選んで適用し、Segmentの参照が `Recovery/B/HALion Solo Analog.vstpreset` であることを保存ファイルから確認した。対象外の2件のBandはバイト一致した。
- **HALion Sonic 7。** 最初の自動操作ではウインドウの取得がタイムアウトしたため、同じ参照点検と再リンクの処理を検証用プログラムから実行した。後続の試験では参照点検画面とmacOSのフォルダ選択を使い、GM 001の登録、GM 129のドラム、2件の互換候補、取消し、候補Bの選択・保存を確認した。候補Bのファイルだけを持つ複製先から、通常Releaseの別起動で演奏した。[Sonic 7の画面操作と再演奏](halion-expansion-project-switch-relink-2026-12-08.md#sonic-7の参照点検から再リンクする)

両製品で保存後に別起動し、48 kHzのCore Audio callbackで発音した。ピークはHALion 7が0.363、Sonic 7が0.391。Releaseの全CTest 163件が通過した。回帰試験には同名候補、互換性、工場名の曖昧さ、GM登録、変更対象の限定、不正な候補を含む一括適用の失敗と変更前の文書の保持、保存後の再読込を含めた。[測定結果と保存ファイルの照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-relink.u2X659/verified.json) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-relink.u2X659/ctest-release.log)
