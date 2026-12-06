# 横TimelineのTrigger・Mute・Wave Layer・CCメニュー

Segment Trigger、Muteのセルと見出し、Wave Layer、横Sequence CCのメニューを共用Reskia面へ移した。メニュー項目の有効条件、配置先の選択、既存コマンドと履歴を引き継ぐ。[実装](../../apps/desktop/src/editors/Timeline.cpp)

署名済みarm64展開実行ファイルのSHA-256は `e20a39d4c12dec39dadd8a9ccc1669dd8f0af7df12dadcc92d9091c80c4114d7`。ZIPは `6bc6d4a90b1d893e21d3b40acb6bf289a1b9edbe5f353d3d5ce0de8022d0ecfa`。標準160件・比較159件のCTestと、保管先の署名、パッケージ253件と実行資料213件を照合した。[保管台帳](../../local/external-storage/juce-retirement-timeline-cell-menus-2026-12-03.tsv)

- `Controller Proof.pro` のPBendを右クリックし、Esc後に同じセルを開き直してPropertiesのStart Value 0・Linearを確認した。英語2×の専用PNGを採取した。`Timed Event Proof.pro` ではTrigger Scoreのセルから同様にSegment Trigger Propertiesを開いた。両Projectのファイルは全件が入力と一致した。[CC](../../local/juce-retirement-dec01/appkit-timeline-remaining-cell-menus-proof.c5KxYA/cc-en2/) · [Segment Trigger](../../local/juce-retirement-dec01/appkit-timeline-remaining-cell-menus-proof.c5KxYA/trigger-en2/)
- `Event Track Study.pro` でPChannel 2のMuteセルを右クリックし、Remap PChannelの入力警告、取消し、宛先6の確定・履歴・別起動を日英で照合した。日本語1×ではセルメニューの初回失敗から復旧した。保存SGPは先行と全バイト一致し、SHA-256は `7d6ccdb616e5105dfc8af7b21208e936d06840ea8e2e66e5593b71edd6f7d9c5`。Mute見出しの専用操作は今後の広域回帰に引き継ぐ。[英語](../../local/juce-retirement-dec01/appkit-timeline-remaining-cell-menus-proof.c5KxYA/mute-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-timeline-remaining-cell-menus-proof.c5KxYA/mute-ja1/) · [先行のRIFFと音声](macos-juce-retirement-mute-remap-parent-2026-12-02.md)
- `Layer Study.pro` のLayer HostでWave Part 1を展開し、Empty Layer aの初回失敗から復旧したメニューで、EscとInsert Layerを照合した。UndoでProject一式が入力に戻り、RedoのSGPは追加直後と同じSHA-256 `f3bf49f72d7e547265997af3f7d6aab2b92312fe5da4f71dcf518bd09d6f22cf` だった。[Wave Layer](../../local/juce-retirement-dec01/appkit-timeline-remaining-cell-menus-proof.c5KxYA/wave-layer-en2/)
