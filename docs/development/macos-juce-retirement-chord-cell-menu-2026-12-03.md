# ChordセルのメニューとKeep Constant

横と縦のTimelineで共有するChordセルのメニューをReskia面へ移した。親とKeep Constantは同じ描画部品を使い、クリック判定、履歴、和声編集は既存のホストを使う。[実装](../../apps/desktop/src/editors/Timeline.cpp)

アドホック署名済みarm64展開実行ファイルのSHA-256は `0737e2a709bd11d9f8c8c64b0f1b9afea95b62fecd529b0dcdac10f304b7e81a`。ZIPは `944dc7aac13cf8202753468539d9abcf3dd23b521696b3bfcffb64f1734d941f`。標準160件と比較構成159件のCTestが通過し、保管先で署名とパッケージ253件・実行資料226件を照合した。[保管台帳](../../local/external-storage/juce-retirement-chord-cell-menu-2026-12-03.tsv)

- `S4 Integration.pro` の `Embedded.sgp` で先頭のChordを右クリックした。Keep Constantを展開し、MIDI Notes (M)のチェックを確認した。Escで子、もう一度Escで親が閉じた。Functionality (F)を選ぶと子を開き直した際にチェックが移り、Projectのファイルは変わらなかった。英語2×では親272 pt・子182 pt、22 pt行を先行候補で再採取して照合し、子の画面PNGも採取した。日本語1×では親・子の初回失敗から復旧し、同じ操作を続けられた。[英語](../../local/juce-retirement-dec01/appkit-chord-cell-menu-proof.qkxtmO/chord-en2-final/) · [日本語](../../local/juce-retirement-dec01/appkit-chord-cell-menu-proof.qkxtmO/chord-ja1-localized/) · [先行英語](../../local/juce-retirement-dec01/appkit-chord-cell-menu-proof.qkxtmO/chord-prior-en2/)
- Hide from Chord Rhythmを選び、Undoで元ファイルに戻り、Redo・保存・別起動でチェックを復元した。先行英語と新候補の日英のSGPは同じSHA-256 `0c7daa9031ffa7e0ec0b2db11f9839473c4ed6d1667060c23a1c9aade1637a04`。独立RIFF検査で `crrh` に0 tickが加わり、他のチャンク内容が同じことを確認した。専用の実機試験は横表示で行った。[RIFF検査](../../local/juce-retirement-dec01/appkit-chord-cell-menu-proof.qkxtmO/riff-verification.json)
