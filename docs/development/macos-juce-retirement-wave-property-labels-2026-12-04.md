# Wave Propertiesのラベルとグループ枠

標準のWave配置とWave Track Propertiesで、ラベルと枠の文字を表示専用コンポーネントからReskiaのAppKit面へ渡す。文言、書体、色、インセットの変更から直接更新し、グループ枠のアクセシビリティを維持した。[実装](../../apps/desktop/src/editors/WavePropertyControls.cpp)

署名済みarm64展開候補は `87ecf33d741cc08c648de566499cdb3084cc7693fd4a38745d1e0b5e72ece066`、ZIPは `27110fc69988d93115f21764e6a1cf857c413dafe07c652493bfb630ab43aff5`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補と監査](../../local/juce-retirement-dec01/appkit-wave-property-labels-signed.LiQwIC/) · [外付け保管台帳](../../local/external-storage/juce-retirement-wave-property-labels-2026-12-04.tsv)

英語2×のWave文書を縮め、一覧のReturnでPerformance、マウスでVariationsを開いた。広幅へ戻した状態を含む7状態のAXが先行と一致した。同一領域の画素は5状態で1,478,640画素すべてが一致した。一覧の再表示中の2状態では最大チャンネル差が5と6だった。日本語1×のWave項目で初回描画失敗からの復旧と、一覧のEsc・選択を確認した。[画素・AX・一覧](../../local/juce-retirement-dec01/appkit-wave-property-labels-proof.zWsBjp/comparison.txt) · [英語のWave文書と日本語1×](../../local/juce-retirement-dec01/appkit-wave-property-labels-proof.zWsBjp/)

日本語のWave項目で音量を −6.15 dB、Wave TrackとWave Partでそれぞれ −26.34 dBに変更し、履歴と別起動を確認した。保存SGPは既存の同じ編集結果と全バイト一致した。SHA-256は `92467c6c4520de5d53d1e806adbfefad02da15039ec592824d4a3cb8d26d6794`。[保存と別起動](../../local/juce-retirement-dec01/appkit-wave-property-labels-proof.zWsBjp/gains/verified-wave-direct/)
