# Bandの楽器メニュー

Band PropertiesとTimelineのPartから開く共用の楽器メニューをReskia経路に接続した。General MIDIとGSの親子一覧、打楽器一覧、Other DLSのアクションは既存の組み立てを使う。[共用メニュー](../../apps/desktop/src/editors/BandInstruments.cpp)

署名済み展開アプリのarm64実行ファイルのSHA-256は `ac2551983fdb355fc6e363fca69bf33dd6ee5c19600913b9dddf4f7c46a45242`。ZIPは `0385b737431a6ae16dcaa5d70168eb16a92a5fcb3e3b8a26dee3d5c78fa92853`。標準160件、比較159件のCTestが通過した。保管先の署名とファイルを照合した。[保管台帳](../../local/external-storage/juce-retirement-band-instrument-menu-2026-12-03.tsv)

`Band Study.pro` の `Segment1.sgp` でPChannel 1のOrganを対象とした。PropertiesとTimelineから親とOrganサブメニューを開き、EscのあとOrgan 2を選んで履歴と別起動を照合した。英語2×で専用PNG、日本語1×で親・子メニューの初回復旧を確認した。通常操作ログに先行のポップアップ背景・項目のJUCE描画は出なかった。独立RIFF検査で `bins` のpatch 16→17のみが変わった。先行と日英の保存SGPはSHA-256 `c092fd97956401843cb3b10648522762fcdfe229470543c9c8c7d6595c974e67` で一致した。この試験の楽器確定はOrgan 2で行った。

先行と新候補の範囲WAVは0〜6144 tick、192,000フレーム、SHA-256 `50d53ee60065b0fa5e430edcc644489a26a7726bbb042427b41d064539a4f730` で一致した。48 kHzのCore Audioで130,779非零フレームと自然終了を確認し、終了時ピーク、callback欠落、期限超過、ルーティング欠落は各0。音響録音と聴取は未実施。
