# Transport OptionsのAppKit入力と浮動窓

2026-12-04。JUCE描画退役の段階6b。標準構成のTransport Optionsを、`NativeTransportOptionsControls` と `NativeToolbarChoice` に移した。AudioPathの一覧と4個のボタンをAppKitで操作し、同じ表示と入力をドックおよび独立したAppKit浮動窓で使う。浮動窓の埋め込みJUCE peerを外した。AudioPathを確定したときは一覧の表示値も直ちに更新し、既存のプロジェクト設定と演奏経路へ選択を渡す。[Transport Optionsの実装](../../apps/desktop/src/appearance/NativeTransportOptionsControls_mac.mm) · [共用の選択欄](../../apps/desktop/src/appearance/NativeToolbarChoice_mac.mm)

## 署名済み候補

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `e9cd310cafc705a81cb5e96ea4694370940e40ea8d15257e777da70d50e14d17` |
| アドホック署名済みZIP | `9d679c321ddb2f71bf75058db0f9ce7deba39f9df29a2ea4bf8d6e9659a026b0` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

標準ReleaseのCTestは160件、比較構成は159件が通過した。展開したアプリを `codesign --verify --deep --strict` で確認した。リンク監査では描画専用79オブジェクトのJUCEヘッダー参照が0件、標準の製品オブジェクトからのJUCE Graphicsメソッド・Viewport・ScrollBarの直接参照も0翻訳単位だった。リンク入力には `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトが残る。[候補、CTest、リンク監査](../../local/juce-retirement-dec01/appkit-native-transport-options-selection-signed.fXB9in/)

## 操作と再生

`Meter Study.pro` のDLS入り作業コピーを英語2×・日本語1×で開いた。AudioPath一覧でEscを押して既定のStandard Stereo & Reverbを維持し、矢印キーとReturnでStandard Monoを選んだ。表示と診断値の両方に選択が反映された。Play Cursor、MIDI、Metronomeを切り替え、浮動化した後にMetronome OptionsとMIDI／Performance Optionsを開いてEscで取り消した。別プロセスで浮動位置と大きさ (391, 854, 267, 55) pt、Standard Mono、Play CursorとMetronomeの状態を復元し、表題のダブルクリックで再ドックした。試験前後で作業コピーのファイルは全バイト一致した。[日英の操作、AX、別起動](../../local/juce-retirement-dec01/appkit-native-transport-options-audio-proof.q7qCrS/)

同じ操作列で実機の48 kHz Core AudioにDLSを発音させた。計測時までに英語では32,256フレーム、日本語では32,768フレームを出力した。ピークは両方で約0.01594、停止後は0だった。外部コールバック欠落と期限超過は双方0件。最初の試行で使用した拍子用の素材ではDLSフレームが0だったため、音声試験にDLS入り素材を使用した。音響録音と聴取は統合候補で確認する。[発音と停止の診断](../../local/juce-retirement-dec01/appkit-native-transport-options-audio-proof.q7qCrS/)

同じ候補でMetronomeの数値操作とDLS Conditionsの浮動・別起動を日英で再確認した。展開候補、操作と再生、関連する回帰証拠をCT2000X8へ複製し、各ファイルのハッシュと署名を検証した。[回帰資料](../../local/juce-retirement-dec01/appkit-native-transport-options-selection-proof.0QvpYT/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-transport-options-2026-12-04.tsv)
