# 段階6aの空のRelease構成とリンク監査

`RTL9210B-CG` 上の空の出力先で、`macos-release` と `PRODUCER_DESKTOP_RESKIA=ON` を明示して構成した。Reskiaのソースは `b7e15639ead362c657bc63224b20539c536ae0b5`。標準候補をarm64でコンパイルし、160件すべてのCTestが通過した。CMake設定、コンパイルコマンドと実際の依存を採取した。[クリーン構成と検証資料](../../local/juce-retirement-dec01/appkit-stage6-clean-proof.qg31aU/)

署名済み展開実行ファイルのSHA-256は `e6d7bb136fc349cbce0c0bad694122117a688b4451b74528a21843ba68e72e95`、ZIPは `6c91241841cfbf613cbc9ca718430addb326adf87caf646067e8c64c4d441013`。展開アプリと監査用の再リンクの `__TEXT,__text` は `289ac81df81af8579952de717332eeb501463e7f932dacb8686c41cb536ac9e3` で一致した。保管先の署名、パッケージ250件と監査資料19件を照合した。[保管台帳](../../local/external-storage/juce-retirement-stage6a-clean-audit-2026-12-03.tsv)

取得したリンクマップとCMakeのリンク入力には `juce_graphics` が18、`juce_gui_basics` が5、`juce_audio_processors_headless` が3オブジェクトあった。`juce_gui_extra` とGUI付き `juce_audio_processors` は0。展開済み候補の未stripシンボルには `juce::ComponentPeer` と `juce::Graphics` がある。`producer_sequence_raster` の31オブジェクトのコンパイル依存はJUCEヘッダー0件だった。[監査結果とリンクマップ](../../local/juce-retirement-dec01/appkit-stage6-clean-proof.qg31aU/linkage/)
