# 欠落参照とSoundFontを開くAppKitパネル

標準の欠落Segment、別Projectから貼り付けるScriptイベントの参照解決、PerformanceのSoundFont BrowseをAppKitへ接続した。パネルで確定したパスと取消しを既存の処理へ渡す。Performance Optionsのモーダル状態からも開けるよう、AppKitのパネルにモーダル中の入力を許可した。比較構成は従来のFileChooserを使う。[共用パネル](../../apps/desktop/src/appearance/AppKitFilePanel_mac.mm) · [SegmentとScriptの入口](../../apps/desktop/src/Main.cpp) · [SoundFontの入口](../../apps/desktop/src/appearance/TransportOptions.cpp)

展開した署名済み候補の実行ファイルは `7ba02c3b71f972e198788ddc76a91cba72cf316919bd675cc7bffaaf4f0f4d7b`、ZIPは `0add4e8d200bf9ace9b2ac43bb08b2a5a7afb9745730a2b03a7c589cd1af8745`。標準160件と比較159件のCTestが通過した。候補253ファイルと証拠113ファイルを外部保管先と照合し、展開アプリの署名を検証した。[保管台帳](../../local/external-storage/juce-retirement-appkit-open-references-2026-12-03.tsv)

- 英語2×で `RefMoveStudy.pro` の `A-Caller.sgp` を開き、欠落したSegmentで最初の場所を画面確認した。Esc後に入力Projectと子文書のハッシュが一致した。別の作業コピーで移動済み `B-Target.sgp` を選ぶと、Projectディレクトリに復旧したSGPは選択元と全バイト一致した。SHA-256は `b9e7b43c818b53b4b3ad8fe56cf9b67349af7a7fafee262db16f55ae34a567bc`。この試験はファイル復旧までを確認した。
- 英語2×で `Timed Event Proof.pro` のScriptイベントをコピーし、別Projectの `Paste Target.sgp` のScript Trackへ貼り付けた。取消しではScriptファイルが作成されなかった。別の作業コピーで `Cue Script` の参照元を選ぶと、Projectへ作成されたScriptのSHA-256は `0c392fe17b100ceb6f246268f71ea851ffd29ff9fb369b9c7f4ef3250bd11a04` となり、貼り付け先を操作後に保存できた。試験用SGPの作成ソースと操作スクリプトも保管した。
- 英語2×でMIDI/Performance OptionsのDefault SynthesizerからSoundFontを選び、BrowseのCancelで親に戻った。開き直して空白を含む名前 `Verified GeneralUser.sf2` を選び、親のOKを押した。設定XMLの `soundFontPath` に選択パスが入ったことを確認した。ファイルは同梱素材の作業コピーで、SHA-256は `9575028c7a1f589f5770fccc8cff2734566af40cd26ed836944e9a5152688cfe`。親ダイアログのAXの表示値は選択後も `SoundFont file…` だった。保存先の確認には設定XMLを使った。このケースでは選択したSoundFontの発音を計測していない。

同日のCore Graphics列挙では、オンラインの物理ディスプレイは論理1920×1080・実画素3840×2160の外部画面1台だった。倍率の異なる2台間の移動は最終候補の確認事項として引き継ぐ。
