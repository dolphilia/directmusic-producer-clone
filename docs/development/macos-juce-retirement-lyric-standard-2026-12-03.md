# Lyric Propertiesの標準AppKit入力

Lyric Propertiesの歌詞欄を標準でAppKitのフィールドエディターに接続し、見出しとTimingの枠をReskiaへ移した。編集中のEscは歌詞を保存値へ戻し、Returnとフォーカス移動は既存の歌詞変更と履歴に渡す。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [入力の先行試作](macos-juce-retirement-lyric-input-2026-11-30.md)

先行は `8ed5617e…`。署名展開候補の実行ファイルは `1116b667162caed228a013ea9e2e8dbae968c9e009f0a5b8f3759755d11c5d13`、ZIPは `442a2146699f12a7a4dab46b3575c769e659962cae9b1b60b80cd1f5828b5cf7`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料289ファイルのハッシュおよび展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-lyric-standard-2026-12-03.tsv)

- 英語2×で `Event Track Study.pro` の同じ拍にある2件を順に選んだ。1件目の編集・全選択・Esc、2件目の空値とTab、`Lyric B Revised` の確定・Undo／Redo・保存と別起動を確認した。先行と候補の保存SGPは全バイト一致した。RIFFを独立に検査し、2件のタイミングを保って2件目の歌詞が置き換わったことを確認した。
- 日本語1×では初回サーフェス作成失敗から復旧し、実IMEで変換中の取消し、`日本語` の確定、Tabで `Start Time Bar` へ移動、Undo／Redoと別起動を確認した。終了後は元の入力ソースと2×に戻した。
- 別起動の48 kHzのCore Audioで3,841 tickの `Lyric B Revised` 通知と自然終了、DLSの360,000フレーム、終了時のピーク0、外部コールバック欠落・描画期限超過・ルーティング欠落が各0件であることを先行と候補で確認した。両候補の編集前後を0〜11,520 tickで書き出した4本のWAVは全バイト一致した。ステレオ16-bit・48 kHz・360,000フレームで、SHA-256は `01ccd743427bf7e2bf9cafe719ace6b4da13c8ee98889d132abd32839b152fb9`。
