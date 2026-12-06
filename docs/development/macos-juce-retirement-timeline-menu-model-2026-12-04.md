# Timelineと音色メニューの項目モデル

横・縦TimelineとBandの音色一覧で、項目ID、チェック、無効状態、子階層と選択時の処理を `MenuModel` に格納する。標準では共用のReskia／AppKitメニューがこのモデルを読み、比較構成では既存のJUCEメニューを使う。BookmarkとSecondaryの単項目メニューも標準のAppKit経路に揃え、旧主窓メニュー行の描画は比較構成で持つ。[項目モデル](../../apps/desktop/src/appearance/MenuModel.h) · [Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [音色一覧](../../apps/desktop/src/editors/BandInstruments.cpp)

署名済み展開候補のarm64実行ファイルは `a4029e918f1808ce4ce4e81876609283a22f5e0efd7242ed6115f7a773689cbb`、ZIPは `70bedf21e7b37fde938f0a698d2d790628284989d756cc8caefd89644590a639`。標準Releaseの160件と比較構成159件のCTestが通過した。[候補とCTest](../../local/juce-retirement-dec01/appkit-timeline-menu-model-signed.lTTaLi/)

- 英語2×で `S4 Integration.pro` のChordを右クリックし、Keep ConstantのMIDI NotesとFunctionality、子と親のEsc、Hide from Chord RhythmのUndo／Redo、保存と別起動を照合した。保存SGPは先行と同じ `0c7daa9031ffa7e0ec0b2db11f9839473c4ed6d1667060c23a1c9aade1637a04`。子メニューの3状態で合計96,096画素が先行と一致した。診断は364×96 pxだった。[先行](../../local/juce-retirement-dec01/appkit-timeline-menu-model-proof.hTjN4v/chord-en2-before/) · [操作と診断](../../local/juce-retirement-dec01/appkit-timeline-menu-model-proof.hTjN4v/chord-en2-final/)
- 日本語1×の `Layer Study.pro` で縦WaveのVariationの非表示、全表示、履歴と別起動を確認した。Timelineとメニューの初回描画失敗から復旧した。保存SGPは先行と一致し、非表示は `73b0793a7f75f509754dc4eb9948745241c4d97270d5f012b2e1ed18b0f05a12`、全表示は `055d29b78baadb94f23ac618b53eb2a3ef6dccd7da62e9a4d0fe50615f1585b7`。縦CC見出しは英語2×で無効項目、Properties、Add New CC Trackの入力と取消しを確認し、SGPを保持した。[縦Wave](../../local/juce-retirement-dec01/appkit-timeline-menu-model-proof.hTjN4v/wave-ja1/) · [別起動](../../local/juce-retirement-dec01/appkit-timeline-menu-model-proof.hTjN4v/wave-reopened-ja1/) · [縦CC](../../local/juce-retirement-dec01/appkit-timeline-menu-model-proof.hTjN4v/controller-en2/)
- 英語2×の縦BandでOrganの子メニューからOrgan 2を、PChannel 10のPropertiesではドラムのJazzを選んだ。両方で取消し、Undo／Redo、保存と別起動を確認した。埋め込みBandの保存値から独立にPatch `0x11` と `0x80000020` を読んだ。[縦Band](../../local/juce-retirement-dec01/appkit-timeline-menu-model-proof.hTjN4v/vertical-band-en2-final/) · [PChannel 10](../../local/juce-retirement-dec01/appkit-timeline-menu-model-proof.hTjN4v/drums-band-en2/)

標準の `Timeline.cpp` と `BandInstruments.cpp` で `juce::PopupMenu` の直接参照は0件。`ProducerLook.cpp` から標準の `PopupMenu::showMenuAsync` の直接呼び出しを外した。標準製品でメニュー関連シンボルを直接参照するオブジェクトは12→10。描画専用56オブジェクトにJUCEヘッダーは0件で、製品には `juce_graphics` 18・`juce_gui_basics` 5の静的リンクがある。[メニュー参照とリンクマップ](../../local/juce-retirement-dec01/appkit-timeline-menu-model-signed.lTTaLi/linkage/)

候補265件と検証資料257件をCT2000X8へ保管し、全件のファイルハッシュと展開バンドルの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-timeline-menu-model-2026-12-04.tsv)
