# BandのPChannel Properties

Band DesignerのPChannelタブで、PChannel、音量、パン、移調をAppKit入力に接続した。Reskiaがラベル、グループ枠と読取り値の縁を描く。楽器ボタンの左寄せを共用Reskiaボタンに加えた。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名済み展開アプリのarm64実行ファイルのSHA-256は `cd6e967b27b5edfe8af6825efb8bd08827466f269829fb8f9919e7fc0410cf58`、ZIPは `61e73f42d96a802b862d79e17f6d81bb2df8f16d25c4d592dd35796be8c0acc6`。標準160件と比較159件のCTestが通過した。保管先で展開アプリの署名とファイルを照合した。[保管台帳](../../local/external-storage/juce-retirement-band-pchannel-properties-2026-12-03.tsv)

`Band Study.pro` の `Segment1.sgp` のBandを開いてPChannel 1を選んだ。英語2×と日本語1×で楽器メニューのEsc、Volume入力のEsc、Pan「L12」のReturn、Volume 92→93のスピンを確認した。移調欄は音源の設定に従って無効だった。日本語1×で面作成の初回失敗から復旧し、英語2×で診断PNGを取得した。独立RIFF検査で `bins` のPan 92→51とVolume 92→93だけが変わった。Undo／Redoと別起動後の保存は先行と全バイト一致し、SHA-256は `53319ec591c90c41d6cf532983b533fb68074128e280890f9358932ef5d41b32`。

両候補の0〜6144 tickの範囲WAVは192,000フレーム、SHA-256 `82a22aa44b0d3059733e4f3baaca52e4e24280e78eeda77244de12e4119e5ec3` で一致した。48 kHzのCore Audioでは両候補で128,207非零フレームと自然終了を確認した。終了時ピーク、callback欠落、期限超過、ルーティング欠落は各0。音響録音と聴取は未実施。

通常操作ログでは、先行にあったラベル・入力欄の背景・枠の旧描画を除去できたことを確認した。楽器一覧を開いたときにポップアップの背景と項目のJUCE描画が残り、次の候補でPropertiesとTimelineの2つの入口を照合する。
