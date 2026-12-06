# Propertiesの案内文

選択状態に応じて表示する共通の案内文を、既存のReskia Properties背景に描くよう変更した。表示中の本文の範囲でクリップし、ページ切替とスクロール時に更新する。本文は引き続きアクセシビリティに公開する。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名済みarm64実行ファイルのSHA-256は `414c947528177800f3b6593fab274f0ad296fc3a415ae587064ca22707c1579b`。ZIPは `d4acc191ab5b609463c5bae0ed010a9be896ff17afe19c0839b87db7c0fbe416`。標準160件と比較159件のCTestが通過した。保管先で展開アプリの署名とファイルを照合した。[保管台帳](../../local/external-storage/juce-retirement-property-notice-2026-12-03.tsv)

`Event Track Study.pro` の `Segment1.sgp` でMuteイベントを選ぶと、第2小節第2拍・PChannel 2の入力欄の上に操作案内を2行で表示した。英語2×、日本語1×と先行候補で、Infoタブに移ると案内が消え、Muteタブに戻ると再表示されることを確認した。日本語UIでも案内本文は既存の英語文言。全ケースでProject一式のハッシュを保持した。

実画面と専用PNGで2行を確認した。英語2×の指定範囲でRGBの最大値が140を下回った画素は、初回と再表示で1行目3,172、2行目1,704。先行は3,151と1,684、日本語1×は754と416だった。日本語1×では初回の面作成失敗を発生させ、案内の再描画とタブ操作を確認した。
