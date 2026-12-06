# SequenceとPatternの音符Properties

音符名、オクターブ、Velocity、開始・終了・長さ、Sequenceの拍への所属をAppKit入力に接続した。本文の背景、ラベル、入力欄とスピンをReskiaで描く。Sequenceの下段に残る論理時刻・長さ・オフセット・PChannelも共用AppKit入力へ移した。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名済み展開アプリのarm64実行ファイルのSHA-256は `24c7071e0fa3c9a9de5d86601596f136bd770d5163756c4d39d07d09b6136047`。ZIPは `12b7262c74810616f5b5c523b5c7c6b958036ff60ca8e932f2d9116185994230`。標準160件と比較159件のCTestが通過し、保管先で展開アプリの署名とファイルを照合した。[保管台帳](../../local/external-storage/juce-retirement-note-properties-2026-12-03.tsv)

`Controller Proof.pro` の `Curve Proof.sgp` で最初のCを選択した。英語2×と日本語1×でVelocityの取消し、C♯のReturn確定、Velocity 96のTab確定とStart Time Barへの移動、Undo／Redo、別起動を確認した。英語2×で専用PNG、日本語1×で初回サーフェス作成失敗からの復旧を採取した。保存SGPは先行とSHA-256 `f452fb933391c8e8d0fea763f2c51ff5a8d34b52bbf28c9c702720e5c30cfa5a` で一致した。独立RIFF検査で `seqt` の音高72→73、Velocity 80→96のみが変わった。候補のログには、先行で観測したラベルとテキスト欄に関する旧描画は出なかった。

`CC Study.pro` の `Single.sgp` ではNote(s)とVariations/Flagsの往復、PBendのCurve(s)・Reset・Variationsの表示、開始値入力の取消しを確認した。音符の所属欄とCurveの端点欄は対応するタブでだけ表示した。Project一式の保存バイトを保持した。

Sequenceの保存を再読込し、0〜6144 tickの範囲WAV 192,000フレームを照合した。先行と新候補のSHA-256は `33f824f2513ce2176d3af588cf7ae8ae36949d33164de3b41cd1e346796270de`。48 kHzのCore Audio callbackで両方とも232,879非零フレームと自然終了を確認した。終了時ピーク、callback欠落、期限超過、ルーティング欠落は各0。音響録音と聴取は未実施。
